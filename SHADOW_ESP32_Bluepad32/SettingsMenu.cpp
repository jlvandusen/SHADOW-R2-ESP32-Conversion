#include "SettingsMenu.h"
#include "Settings.h"
#include "Config.h"
#include "DriveController.h"
#include "MarcDuinoController.h"

extern DriveController driveController;
extern MarcDuinoController domeMarcDuino;
extern MarcDuinoController bodyMarcDuino;

// ---------------------------------------------------------------- non-blocking output
// Replies are queued and written as the UART has room, so a long "show" or "export" never stalls the drive loop
// (the motors update every 25 ms and the ZLAC watchdog trips after zlacWatchdogMs).
class QueuedOut : public Print {
public:
  size_t write(uint8_t c) override {
    if (_q.length() >= kOutQueueMax) { _overflow = true; return 0; }
    _q += (char)c;
    return 1;
  }
  size_t write(const uint8_t* buf, size_t n) override {
    if (_q.length() + n > kOutQueueMax) { _overflow = true; n = _q.length() < kOutQueueMax ? kOutQueueMax - _q.length() : 0; }
    _q.concat((const char*)buf, n);
    return n;
  }
  void pump() {
    if (!_q.length()) return;
    int room = Serial.availableForWrite();
    if (room <= 0) return;
    size_t n = min((size_t)room, (size_t)_q.length());
    Serial.write((const uint8_t*)_q.c_str(), n);
    _q.remove(0, n);
    if (!_q.length() && _overflow) { _overflow = false; _q = "\n(output truncated)\n"; }
  }
  bool empty() const { return _q.length() == 0; }
private:
  static const size_t kOutQueueMax = 12288;
  String _q;
  bool _overflow = false;
};

static QueuedOut out;
static const size_t kLineMax = 6144;          // fits an "import" line with a full button map
static char line[kLineMax];
static size_t lineLen = 0;
static bool lineOverflow = false;
static bool dirty = false;                     // changes not saved to NVS
static bool rebootPending = false;
static const unsigned long kMotorHoldMs = 1000;

// ---------------------------------------------------------------- helpers
static char* nextToken(char*& p) {
  while (*p == ' ' || *p == '\t') p++;
  if (!*p) return nullptr;
  char* start = p;
  while (*p && *p != ' ' && *p != '\t') p++;
  if (*p) *p++ = 0;
  return start;
}

static char* rest(char* p) {
  while (*p == ' ' || *p == '\t') p++;
  return p;
}

static void printSetting(const SettingDef* d, bool withHelp) {
  Settings def;
  configDefaults(def);
  String v = settingValueText(settings, d);
  bool changed = settingGet(settings, d) != settingGet(def, d);
  out.printf("  %-26s %-11s", d->name, v.c_str());
  if (d->type == ST_BOOL) out.print(F("  [true|false]"));
  else if (d->type == ST_FOOT) out.print(F("  [sabertooth|zlac|hoverboard|none]"));
  else if (d->type == ST_DOME) out.print(F("  [syren|none]"));
  else out.printf("  [%ld..%ld%s%s]", (long)d->minV, (long)d->maxV, d->unit[0] ? " " : "", d->unit);
  if (changed) out.printf("  default %s", settingValueText(def, d).c_str());
  if (d->flags & SF_REBOOT) out.print(F("  (reboot)"));
  out.println();
  if (withHelp) out.printf("    %s\n", d->help);
}

static void showStatus() {
  out.printf("Running: foot %s, dome %s. Settings %s.\n", driveController.footDriveName(),
             driveController.domeDriveName(), dirty ? "CHANGED, not saved (type save)" : "match NVS / defaults");
  if (settings.footDrive != driveController.footType() || settings.domeDrive != driveController.domeType())
    out.printf("After reboot: foot %s, dome %s.\n", footDriveText(settings.footDrive), domeDriveText(settings.domeDrive));
}

static void showAll() {
  showStatus();
  for (size_t i = 0; i < kSettingDefCount; i++) printSetting(&kSettingDefs[i], false);
  out.printf("Button map: %u rows (map list).\n", buttonMap.count);
}

static void help() {
  out.println(F(
    "SHADOW settings menu (115200, one command per line):\n"
    "  help                      this list\n"
    "  show [name]               all settings, or one with its description\n"
    "  set <name> <value>        change a setting now (motors stop for 1 s if it affects them)\n"
    "  save | load | defaults    write to NVS | reload from NVS | Config.cpp defaults (then save)\n"
    "  reboot [force]            restart (refuses with unsaved changes unless force)\n"
    "  drive sabertooth|zlac|hoverboard|none   set + save the foot drive, used after reboot\n"
    "  dome syren|none           set + save the dome drive, used after reboot\n"
    "  invert left|right|speed|steer|turn [on|off]   ZLAC wheel / hoverboard / turn direction (toggles)\n"
    "  maxrpm [n]                ZLAC rpm at full stick\n"
    "  map list                  button -> MarcDuino rows\n"
    "  map set <i> k=v ...       edit row i: trig= held= not= act= tgt= val= cmd=(rest of line)\n"
    "  map add k=v ... | map del <i> | map test <i> | map defaults\n"
    "  export                    settings + map as one JSON line\n"
    "  import <json>             replace settings + map from an export line (then save)"));
}

static void changed(const SettingDef* d, const String& before) {
  String after = settingValueText(settings, d);
  if (before == after) {
    out.printf("%s unchanged (%s)\n", d->name, after.c_str());
    return;
  }
  dirty = true;
  out.printf("%s: %s -> %s", d->name, before.c_str(), after.c_str());
  if (d->flags & SF_REBOOT) out.print(F("  (used after save + reboot)"));
  out.println();
}

static bool setOne(const char* name, const char* value) {
  const SettingDef* d = settingFind(name);
  if (!d) { out.printf("unknown setting '%s' (show lists them)\n", name); return false; }
  Settings tmp = settings;
  String err;
  if (!settingParse(tmp, d, value, err)) { out.printf("%s: %s\n", d->name, err.c_str()); return false; }
  String before = settingValueText(settings, d);
  if (d->flags & SF_MOTOR) driveController.holdStopped(kMotorHoldMs);
  settings = tmp;
  if (d->flags & SF_MOTOR) driveController.applySettings();
  changed(d, before);
  return true;
}

static void doSave() {
  driveController.holdStopped(kMotorHoldMs);   // NVS writes can block for tens of ms
  if (settingsSave()) { dirty = false; out.println(F("saved to NVS")); }
  else out.println(F("save FAILED"));
}

// ---------------------------------------------------------------- button map editing
static bool mapField(ButtonMapEntry& e, const char* k, const char* v, String& err) {
  if (!strcasecmp(k, "trig")) { if (!padButtonParse(v, e.trigger)) { err = "trig: UP DOWN LEFT RIGHT CROSS CIRCLE L1 L2 PS"; return false; } }
  else if (!strcasecmp(k, "held")) { if (!comboParse(v, e.held)) { err = "held: buttons joined with +, or -"; return false; } }
  else if (!strcasecmp(k, "not")) { if (!comboParse(v, e.notHeld)) { err = "not: buttons joined with +, or -"; return false; } }
  else if (!strcasecmp(k, "act")) { if (!mapActionParse(v, e.action)) { err = "act: none md mp3 raw panels"; return false; } }
  else if (!strcasecmp(k, "tgt")) { if (!mapTargetParse(v, e.target)) { err = "tgt: dome body both"; return false; } }
  else if (!strcasecmp(k, "val")) {
    char* end;
    long n = strtol(v, &end, 10);
    if (!*v || *end || n < -32768 || n > 32767) { err = "val: a whole number"; return false; }
    e.value = (int16_t)n;
  } else if (!strcasecmp(k, "cmd")) {
    if (strlen(v) >= MAP_CMD_LEN) { err = String("cmd: at most ") + (MAP_CMD_LEN - 1) + " characters"; return false; }
    memset(e.cmd, 0, MAP_CMD_LEN);
    strlcpy(e.cmd, v, MAP_CMD_LEN);
  } else { err = String("unknown field '") + k + "' (trig held not act tgt val cmd)"; return false; }
  return true;
}

// "k=v k=v ... cmd=rest of line"
static bool mapFields(ButtonMapEntry& e, char* args) {
  String err;
  char* cmd = nullptr;
  for (char* p = args; (p = strstr(p, "cmd=")) != nullptr; p++) {
    if (p == args || p[-1] == ' ' || p[-1] == '\t') { cmd = p + 4; p[0] = 0; break; }
  }
  char* p = args;
  for (char* tok; (tok = nextToken(p)) != nullptr;) {
    char* eq = strchr(tok, '=');
    if (!eq) { out.printf("expected key=value, got '%s'\n", tok); return false; }
    *eq = 0;
    if (!mapField(e, tok, eq + 1, err)) { out.println(err); return false; }
  }
  if (cmd && !mapField(e, "cmd", cmd, err)) { out.println(err); return false; }
  if (!buttonMapValidateEntry(e, err)) { out.printf("row not valid: %s\n", err.c_str()); return false; }
  return true;
}

static void mapList() {
  out.printf("Button map, %u rows (run in order; every matching row fires):\n", buttonMap.count);
  for (uint8_t i = 0; i < buttonMap.count; i++) out.printf("  %2u  %s\n", i, mapEntryText(buttonMap.e[i]).c_str());
}

static bool parseIndex(const char* s, uint8_t limit, uint8_t& idx) {
  if (!s) { out.println(F("index missing")); return false; }
  char* end;
  long n = strtol(s, &end, 10);
  if (!*s || *end || n < 0 || n >= limit) { out.printf("index 0..%d\n", (int)limit - 1); return false; }
  idx = (uint8_t)n;
  return true;
}

static void cmdMap(char* p) {
  char* sub = nextToken(p);
  if (!sub || !strcasecmp(sub, "list")) { mapList(); return; }
  if (!strcasecmp(sub, "defaults")) {
    buttonMapDefaults(buttonMap);
    dirty = true;
    out.printf("map: Config.cpp defaults, %u rows (save to keep)\n", buttonMap.count);
    return;
  }
  if (!strcasecmp(sub, "add")) {
    if (buttonMap.count >= MAP_MAX_ENTRIES) { out.printf("map full (%d rows)\n", MAP_MAX_ENTRIES); return; }
    ButtonMapEntry e;
    memset(&e, 0, sizeof(e));
    if (!mapFields(e, rest(p))) return;
    buttonMap.e[buttonMap.count++] = e;
    dirty = true;
    out.printf("added %u: %s\n", buttonMap.count - 1, mapEntryText(e).c_str());
    return;
  }
  uint8_t idx;
  if (!parseIndex(nextToken(p), buttonMap.count, idx)) return;
  if (!strcasecmp(sub, "set")) {
    ButtonMapEntry e = buttonMap.e[idx];
    if (!mapFields(e, rest(p))) return;
    out.printf("%u was: %s\n", idx, mapEntryText(buttonMap.e[idx]).c_str());
    buttonMap.e[idx] = e;
    dirty = true;
    out.printf("%u now: %s\n", idx, mapEntryText(e).c_str());
  } else if (!strcasecmp(sub, "del")) {
    out.printf("deleted %u: %s\n", idx, mapEntryText(buttonMap.e[idx]).c_str());
    memmove(&buttonMap.e[idx], &buttonMap.e[idx + 1], (buttonMap.count - idx - 1) * sizeof(ButtonMapEntry));
    buttonMap.count--;
    dirty = true;
  } else if (!strcasecmp(sub, "test")) {
    // run the row's action as if its buttons were pressed
    const ButtonMapEntry& e = buttonMap.e[idx];
    out.printf("running %u: %s\n", idx, mapEntryText(e).c_str());
    buttonMapDispatchRow(idx);
  } else {
    out.println(F("map list | set <i> ... | add ... | del <i> | test <i> | defaults"));
  }
}

// ---------------------------------------------------------------- JSON export / import
static void jsonString(const char* s) {
  out.print('"');
  for (; *s; s++) {
    if (*s == '"' || *s == '\\') { out.print('\\'); out.print(*s); }
    else if ((uint8_t)*s < 0x20) out.printf("\\u%04x", (uint8_t)*s);
    else out.print(*s);
  }
  out.print('"');
}

static void doExport() {
  out.print(F("{\"shadow\":1,\"settings\":{"));
  for (size_t i = 0; i < kSettingDefCount; i++) {
    const SettingDef* d = &kSettingDefs[i];
    if (i) out.print(',');
    jsonString(d->name);
    out.print(':');
    if (d->type == ST_FOOT || d->type == ST_DOME) jsonString(settingValueText(settings, d).c_str());
    else out.print(settingValueText(settings, d));
  }
  out.print(F("},\"map\":["));
  for (uint8_t i = 0; i < buttonMap.count; i++) {
    const ButtonMapEntry& e = buttonMap.e[i];
    if (i) out.print(',');
    out.printf("{\"trig\":\"%s\",\"held\":\"%s\",\"not\":\"%s\",\"act\":\"%s\",\"tgt\":\"%s\",\"val\":%d,\"cmd\":",
               padButtonText(e.trigger), comboText(e.held).c_str(), comboText(e.notHeld).c_str(),
               mapActionText(e.action), mapTargetText(e.target), e.value);
    jsonString(e.cmd);
    out.print('}');
  }
  out.println(F("]}"));
}

// Small JSON reader for the export format: objects, arrays, strings, numbers, true/false/null.
struct JsonIn {
  const char* p;
  const char* start;
  String err;
};

static void jWs(JsonIn& j) { while (*j.p == ' ' || *j.p == '\t' || *j.p == '\r' || *j.p == '\n') j.p++; }
static bool jLit(JsonIn& j, char c) {
  jWs(j);
  if (*j.p != c) return false;
  j.p++;
  return true;
}
static bool jString(JsonIn& j, char* outBuf, size_t n) {
  jWs(j);
  if (*j.p != '"') return false;
  j.p++;
  size_t k = 0;
  while (*j.p && *j.p != '"') {
    char c = *j.p++;
    if (c == '\\') {
      c = *j.p++;
      switch (c) {
        case 'n': c = '\n'; break;
        case 't': c = '\t'; break;
        case 'r': c = '\r'; break;
        case 'b': c = '\b'; break;
        case 'f': c = '\f'; break;
        case '"': case '\\': case '/': break;
        case 'u': {
          unsigned v = 0;
          for (int i = 0; i < 4; i++) {
            char h = *j.p;
            if (!isxdigit((unsigned char)h)) return false;
            v = v * 16 + (isdigit((unsigned char)h) ? h - '0' : (tolower(h) - 'a' + 10));
            j.p++;
          }
          c = v < 0x80 ? (char)v : '?';
          break;
        }
        default: return false;
      }
    }
    if (k + 1 >= n) return false;
    outBuf[k++] = c;
  }
  if (*j.p != '"') return false;
  j.p++;
  outBuf[k] = 0;
  return true;
}
// a string, or a bare literal (number, true, false, null)
static bool jScalar(JsonIn& j, char* outBuf, size_t n) {
  jWs(j);
  if (*j.p == '"') return jString(j, outBuf, n);
  size_t k = 0;
  while (*j.p && (isalnum((unsigned char)*j.p) || *j.p == '-' || *j.p == '+' || *j.p == '.')) {
    if (k + 1 >= n) return false;
    outBuf[k++] = *j.p++;
  }
  outBuf[k] = 0;
  return k > 0;
}
static bool jSkip(JsonIn& j, int depth = 0) {
  jWs(j);
  if (depth > 8) return false;
  if (*j.p == '{' || *j.p == '[') {
    char close = *j.p == '{' ? '}' : ']';
    j.p++;
    if (jLit(j, close)) return true;
    do {
      if (close == '}') {
        char k[64];
        if (!jString(j, k, sizeof(k)) || !jLit(j, ':')) return false;
      }
      if (!jSkip(j, depth + 1)) return false;
    } while (jLit(j, ','));
    return jLit(j, close);
  }
  char tmp[128];
  return jScalar(j, tmp, sizeof(tmp));
}

static bool jFail(JsonIn& j, const char* what) {
  if (!j.err.length()) j.err = String(what) + " at character " + (int)(j.p - j.start);
  return false;
}

static bool importParse(JsonIn& j, Settings& s, ButtonMap& m, uint8_t& unknown) {
  configDefaults(s);
  buttonMapDefaults(m);
  unknown = 0;
  if (!jLit(j, '{')) return jFail(j, "expected {");
  if (jLit(j, '}')) return true;
  do {
    char key[40];
    if (!jString(j, key, sizeof(key)) || !jLit(j, ':')) return jFail(j, "expected \"key\":");
    if (!strcmp(key, "settings")) {
      if (!jLit(j, '{')) return jFail(j, "settings: expected {");
      if (!jLit(j, '}')) {
        do {
          char k[40], v[40];
          if (!jString(j, k, sizeof(k)) || !jLit(j, ':') || !jScalar(j, v, sizeof(v)))
            return jFail(j, "settings: expected \"name\":value");
          const SettingDef* d = settingFind(k);
          if (!d) { out.printf("import: unknown setting '%s' ignored\n", k); unknown++; continue; }
          String err;
          if (!settingParse(s, d, v, err)) { j.err = String(k) + ": " + err; return false; }
        } while (jLit(j, ','));
        if (!jLit(j, '}')) return jFail(j, "settings: expected }");
      }
    } else if (!strcmp(key, "map")) {
      if (!jLit(j, '[')) return jFail(j, "map: expected [");
      m.count = 0;
      if (!jLit(j, ']')) {
        do {
          if (m.count >= MAP_MAX_ENTRIES) return jFail(j, "map: too many rows");
          ButtonMapEntry e;
          memset(&e, 0, sizeof(e));
          if (!jLit(j, '{')) return jFail(j, "map row: expected {");
          if (!jLit(j, '}')) {
            do {
              char k[16], v[MAP_CMD_LEN + 16];
              if (!jString(j, k, sizeof(k)) || !jLit(j, ':') || !jScalar(j, v, sizeof(v)))
                return jFail(j, "map row: expected \"field\":value");
              String err;
              if (!mapField(e, k, v, err)) { j.err = String("map row ") + m.count + ": " + err; return false; }
            } while (jLit(j, ','));
            if (!jLit(j, '}')) return jFail(j, "map row: expected }");
          }
          String err;
          if (!buttonMapValidateEntry(e, err)) { j.err = String("map row ") + m.count + ": " + err; return false; }
          m.e[m.count++] = e;
        } while (jLit(j, ','));
        if (!jLit(j, ']')) return jFail(j, "map: expected ]");
      }
    } else if (!jSkip(j)) {
      return jFail(j, "bad value");
    }
  } while (jLit(j, ','));
  if (!jLit(j, '}')) return jFail(j, "expected }");
  jWs(j);
  if (*j.p) return jFail(j, "text after the closing }");
  return true;
}

static bool importJson(const char* text, Settings& s, ButtonMap& m, uint8_t& unknown, String& error) {
  JsonIn j{text, text, ""};
  bool ok = importParse(j, s, m, unknown);
  error = j.err;
  return ok;
}

static void doImport(const char* text) {
  static Settings s;     // static: keep big temporaries off the loop task stack
  static ButtonMap m;
  uint8_t unknown = 0;
  if (!*text) { out.println(F("import <json from export>")); return; }
  // parse into temporaries; nothing changes unless the whole line is good
  String err;
  if (!importJson(text, s, m, unknown, err)) {
    out.printf("import failed, nothing changed: %s\n", err.c_str());
    return;
  }
  driveController.holdStopped(kMotorHoldMs);
  int nChanged = 0;
  for (size_t i = 0; i < kSettingDefCount; i++) {
    const SettingDef* d = &kSettingDefs[i];
    if (settingGet(settings, d) != settingGet(s, d)) {
      out.printf("%s: %s -> %s\n", d->name, settingValueText(settings, d).c_str(), settingValueText(s, d).c_str());
      nChanged++;
    }
  }
  bool mapSame = m.count == buttonMap.count &&
                 memcmp(m.e, buttonMap.e, m.count * sizeof(ButtonMapEntry)) == 0;
  settings = s;
  buttonMap = m;
  driveController.applySettings();
  if (nChanged || !mapSame) dirty = true;
  out.printf("import: %d settings changed, map %s (%u rows)%s. Type save to keep.\n", nChanged,
             mapSame ? "unchanged" : "replaced", m.count, unknown ? ", unknown keys ignored" : "");
}

// ---------------------------------------------------------------- commands
static void cmdInvert(char* p) {
  char* which = nextToken(p);
  char* val = nextToken(p);
  const char* name = nullptr;
  if (which && !strcasecmp(which, "left")) name = "zlacInvertLeft";
  else if (which && !strcasecmp(which, "right")) name = "zlacInvertRight";
  else if (which && !strcasecmp(which, "speed")) name = "hoverInvertSpeed";
  else if (which && !strcasecmp(which, "steer")) name = "hoverInvertSteer";
  else if (which && !strcasecmp(which, "turn")) name = "invertTurnDirection";
  if (!name) { out.println(F("invert left|right (ZLAC wheels), speed|steer (hoverboard), turn  [on|off]")); return; }
  const SettingDef* d = settingFind(name);
  String v;
  if (d->type == ST_BOOL) v = val ? String(val) : String(settingGet(settings, d) ? "false" : "true");
  else if (val) v = (!strcasecmp(val, "on") || !strcasecmp(val, "true")) ? "1" : "-1";
  else v = String(-settingGet(settings, d));
  if (setOne(name, v.c_str()) && (!strcmp(name, "zlacInvertLeft") || !strcmp(name, "zlacInvertRight")) &&
      driveController.footType() != FOOT_ZLAC8015D)
    out.println(F("(the running foot drive is not the ZLAC8015D: no effect until it is)"));
}

static void cmdDrive(bool foot, char* p) {
  char* v = nextToken(p);
  const char* name = foot ? "footDrive" : "domeDrive";
  if (!v) { printSetting(settingFind(name), true); return; }
  if (!setOne(name, v)) return;
  doSave();
  uint8_t want = foot ? settings.footDrive : settings.domeDrive;
  uint8_t have = foot ? driveController.footType() : driveController.domeType();
  if (want != have) out.println(F("Saved. The new drive is used after a restart: type reboot to restart now."));
}

static void handleLine(char* p) {
  char* cmd = nextToken(p);
  if (!cmd) return;
  if (!strcasecmp(cmd, "help") || !strcmp(cmd, "?")) help();
  else if (!strcasecmp(cmd, "show")) {
    char* name = nextToken(p);
    if (!name) showAll();
    else if (const SettingDef* d = settingFind(name)) printSetting(d, true);
    else out.printf("unknown setting '%s'\n", name);
  } else if (!strcasecmp(cmd, "set")) {
    char* name = nextToken(p);
    char* v = nextToken(p);
    if (!name || !v) out.println(F("set <name> <value>"));
    else setOne(name, v);
  } else if (!strcasecmp(cmd, "save")) doSave();
  else if (!strcasecmp(cmd, "load")) {
    driveController.holdStopped(kMotorHoldMs);
    settingsFactoryReset();
    settingsLoad(&out);
    driveController.applySettings();
    dirty = false;
    out.println(F("loaded (defaults where nothing is saved)"));
  } else if (!strcasecmp(cmd, "defaults")) {
    driveController.holdStopped(kMotorHoldMs);
    settingsFactoryReset();
    driveController.applySettings();
    dirty = true;
    out.println(F("Config.cpp defaults loaded (not saved: type save to keep them, load to undo)"));
  } else if (!strcasecmp(cmd, "reboot") || !strcasecmp(cmd, "restart")) {
    char* f = nextToken(p);
    if (dirty && !(f && !strcasecmp(f, "force"))) {
      out.println(F("unsaved changes: save first, or reboot force"));
    } else {
      out.println(F("rebooting..."));
      rebootPending = true;
    }
  } else if (!strcasecmp(cmd, "drive")) cmdDrive(true, p);
  else if (!strcasecmp(cmd, "dome")) cmdDrive(false, p);
  else if (!strcasecmp(cmd, "invert")) cmdInvert(p);
  else if (!strcasecmp(cmd, "maxrpm")) {
    char* v = nextToken(p);
    if (!v) printSetting(settingFind("zlacMaxRpm"), true);
    else setOne("zlacMaxRpm", v);
  } else if (!strcasecmp(cmd, "map")) cmdMap(p);
  else if (!strcasecmp(cmd, "export")) doExport();
  else if (!strcasecmp(cmd, "import")) doImport(rest(p));
  else out.printf("unknown command '%s' (help)\n", cmd);
}

void settingsMenuBegin() {
  out.println(F("Settings menu on this port: type help"));
}

void settingsMenuTask() {
  while (Serial.available()) {
    int c = Serial.read();
    if (c < 0) break;
    if (c == '\r' || c == '\n') {
      if (lineOverflow) {
        out.printf("line too long (max %u characters), ignored\n", (unsigned)(kLineMax - 1));
      } else if (lineLen) {
        line[lineLen] = 0;
        if (lineLen > 72) out.printf("> %.60s... (%u characters)\n", line, (unsigned)lineLen);
        else out.printf("> %s\n", line);
        handleLine(line);
      }
      lineLen = 0;
      lineOverflow = false;
      break;   // one command per loop pass keeps each pass short
    }
    if (lineLen < kLineMax - 1) line[lineLen++] = (char)c;
    else lineOverflow = true;
  }
  out.pump();
  if (rebootPending && out.empty()) {
    driveController.stopAll();
    Serial.flush();
    delay(50);
    ESP.restart();
  }
}
