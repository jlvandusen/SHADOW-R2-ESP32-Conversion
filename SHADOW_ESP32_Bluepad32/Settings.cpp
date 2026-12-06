#include "Settings.h"
#include "Config.h"
#include "MarcDuinoController.h"

#include <Preferences.h>
#include <stddef.h>

// NVS layout: namespace "shadow", key "cfg" = Settings blob, key "map" = ButtonMap header + count rows.
static const char* NVS_NS = "shadow";

ButtonMap buttonMap;

// ---------------------------------------------------------------- setting table
#define S_OFF(f) (uint16_t)offsetof(Settings, f)
const SettingDef kSettingDefs[] = {
  // name                       type     offset                              min   max    flags                unit    help
  {"footDrive",                 ST_FOOT, S_OFF(footDrive),                   0, FOOT_TYPE_COUNT - 1, SF_REBOOT, "",
   "foot drive: sabertooth, zlac, hoverboard or none"},
  {"domeDrive",                 ST_DOME, S_OFF(domeDrive),                   0, DOME_TYPE_COUNT - 1, SF_REBOOT, "",
   "dome drive: syren or none"},
  {"drivespeed1",               ST_U8,   S_OFF(drivespeed1),                 0, 127,   SF_MOTOR,  "of 127", "foot speed at full stick"},
  {"drivespeed2",               ST_U8,   S_OFF(drivespeed2),                 0, 127,   SF_MOTOR,  "of 127", "foot speed at full stick with L2 held"},
  {"turnspeed",                 ST_U8,   S_OFF(turnspeed),                   0, 127,   SF_MOTOR,  "of 127", "turn rate at full stick"},
  {"domespeed",                 ST_U8,   S_OFF(domespeed),                   0, 127,   SF_MOTOR,  "of 127", "dome speed at full stick"},
  {"ramping",                   ST_U8,   S_OFF(ramping),                     1, 127,   SF_MOTOR,  "/25 ms", "speed change per motor update"},
  {"joystickFootDeadZoneRange", ST_U8,   S_OFF(joystickFootDeadZoneRange),   0, 127,   SF_MOTOR,  "of 128", "foot stick dead zone"},
  {"joystickDomeDeadZoneRange", ST_U8,   S_OFF(joystickDomeDeadZoneRange),   0, 127,   SF_MOTOR,  "of 128", "dome stick dead zone"},
  {"driveDeadBandRange",        ST_U8,   S_OFF(driveDeadBandRange),          0, 127,   SF_MOTOR,  "of 127", "below this mix the feet are stopped"},
  {"invertTurnDirection",       ST_I8,   S_OFF(invertTurnDirection),         -1, 1,    SF_MOTOR,  "",       "1 or -1: flips turning"},
  {"domeAutoSpeed",             ST_U8,   S_OFF(domeAutoSpeed),               0, 127,   0,         "of 127", "dome automation speed (reserved)"},
  {"time360DomeTurn",           ST_U16,  S_OFF(time360DomeTurn),             0, 10000, 0,         "ms",     "time for one dome turn (reserved)"},
  {"sabertoothAddr",            ST_U8,   S_OFF(sabertoothAddr),              128, 135, SF_REBOOT, "",       "Sabertooth packetized-serial address"},
  {"syrenAddr",                 ST_U8,   S_OFF(syrenAddr),                   128, 135, SF_REBOOT, "",       "SyRen packetized-serial address"},
  {"zlacNodeId",                ST_U8,   S_OFF(zlacNodeId),                  1, 127,   SF_REBOOT, "",       "ZLAC8015D Modbus node"},
  {"zlacMaxRpm",                ST_I16,  S_OFF(zlacMaxRpm),                  1, 300,   SF_MOTOR,  "rpm",    "ZLAC rpm at full stick (motor rated 270)"},
  {"zlacAccelMs",               ST_U16,  S_OFF(zlacAccelMs),                 0, 10000, SF_MOTOR,  "ms",     "ZLAC driver acceleration ramp"},
  {"zlacDecelMs",               ST_U16,  S_OFF(zlacDecelMs),                 0, 10000, SF_MOTOR,  "ms",     "ZLAC driver deceleration ramp"},
  {"zlacWatchdogMs",            ST_U16,  S_OFF(zlacWatchdogMs),              100, 2000, SF_MOTOR, "ms",     "ZLAC stops if the ESP32 is quiet this long"},
  {"zlacInvertLeft",            ST_BOOL, S_OFF(zlacInvertLeft),              0, 1,     SF_MOTOR,  "",       "reverse the left ZLAC wheel"},
  {"zlacInvertRight",           ST_BOOL, S_OFF(zlacInvertRight),             0, 1,     SF_MOTOR,  "",       "reverse the right ZLAC wheel"},
  {"hoverMaxCmd",               ST_I16,  S_OFF(hoverMaxCmd),                 0, 1000,  SF_MOTOR,  "of 1000", "hoverboard command at full stick"},
  {"hoverInvertSpeed",          ST_BOOL, S_OFF(hoverInvertSpeed),            0, 1,     SF_MOTOR,  "",       "reverse hoverboard speed"},
  {"hoverInvertSteer",          ST_BOOL, S_OFF(hoverInvertSteer),            0, 1,     SF_MOTOR,  "",       "reverse hoverboard steering"},
  {"mdBodyConnected",           ST_BOOL, S_OFF(mdBodyConnected),             0, 1,     SF_REBOOT, "",       "body MarcDuino fitted (GPIO27)"},
  {"padUsesShadowMap",          ST_BOOL, S_OFF(padUsesShadowMap),            0, 1,     0,         "",
   "Bluepad32 only: buttons run the MarcDuino map"},
};
const size_t kSettingDefCount = sizeof(kSettingDefs) / sizeof(kSettingDefs[0]);
#undef S_OFF

static const char* kFootNames[FOOT_TYPE_COUNT] = {"sabertooth", "zlac", "hoverboard", "none"};
static const char* kDomeNames[DOME_TYPE_COUNT] = {"syren", "none"};

const char* footDriveText(uint8_t t) { return t < FOOT_TYPE_COUNT ? kFootNames[t] : "?"; }
const char* domeDriveText(uint8_t t) { return t < DOME_TYPE_COUNT ? kDomeNames[t] : "?"; }

const SettingDef* settingFind(const char* name) {
  for (size_t i = 0; i < kSettingDefCount; i++)
    if (strcasecmp(kSettingDefs[i].name, name) == 0) return &kSettingDefs[i];
  return nullptr;
}

int32_t settingGet(const Settings& s, const SettingDef* d) {
  const uint8_t* p = (const uint8_t*)&s + d->offset;
  switch (d->type) {
    case ST_U8: case ST_FOOT: case ST_DOME: return *(const uint8_t*)p;
    case ST_I8:   return *(const int8_t*)p;
    case ST_U16:  return *(const uint16_t*)p;
    case ST_I16:  return *(const int16_t*)p;
    case ST_BOOL: return *(const bool*)p ? 1 : 0;
  }
  return 0;
}

static void settingPut(Settings& s, const SettingDef* d, int32_t v) {
  uint8_t* p = (uint8_t*)&s + d->offset;
  switch (d->type) {
    case ST_U8: case ST_FOOT: case ST_DOME: *(uint8_t*)p = (uint8_t)v; break;
    case ST_I8:   *(int8_t*)p = (int8_t)v; break;
    case ST_U16:  *(uint16_t*)p = (uint16_t)v; break;
    case ST_I16:  *(int16_t*)p = (int16_t)v; break;
    case ST_BOOL: *(bool*)p = v != 0; break;
  }
}

static bool rangeOk(const SettingDef* d, int32_t v) {
  if (v < d->minV || v > d->maxV) return false;
  if (strcmp(d->name, "invertTurnDirection") == 0 && v == 0) return false;   // 1 or -1 only
  return true;
}

String settingValueText(const Settings& s, const SettingDef* d) {
  int32_t v = settingGet(s, d);
  switch (d->type) {
    case ST_BOOL: return v ? "true" : "false";
    case ST_FOOT: return footDriveText(v);
    case ST_DOME: return domeDriveText(v);
    default: return String(v);
  }
}

static bool parseInt(const char* v, int32_t& out) {
  if (!v || !*v) return false;
  char* end = nullptr;
  long n = strtol(v, &end, 0);
  if (*end) return false;
  out = (int32_t)n;
  return true;
}

bool settingParse(Settings& s, const SettingDef* d, const char* v, String& err) {
  int32_t n = 0;
  bool ok = false;
  if (d->type == ST_BOOL) {
    if (!strcasecmp(v, "true") || !strcasecmp(v, "on") || !strcasecmp(v, "yes") || !strcmp(v, "1")) { n = 1; ok = true; }
    else if (!strcasecmp(v, "false") || !strcasecmp(v, "off") || !strcasecmp(v, "no") || !strcmp(v, "0")) { n = 0; ok = true; }
    if (!ok) { err = "expected true/false"; return false; }
  } else if (d->type == ST_FOOT || d->type == ST_DOME) {
    uint8_t cnt = d->type == ST_FOOT ? FOOT_TYPE_COUNT : DOME_TYPE_COUNT;
    for (uint8_t i = 0; i < cnt && !ok; i++) {
      const char* nm = d->type == ST_FOOT ? kFootNames[i] : kDomeNames[i];
      if (!strcasecmp(v, nm)) { n = i; ok = true; }
    }
    if (!ok && d->type == ST_FOOT && !strcasecmp(v, "zlac8015d")) { n = FOOT_ZLAC8015D; ok = true; }
    if (!ok) { err = d->type == ST_FOOT ? "expected sabertooth|zlac|hoverboard|none" : "expected syren|none"; return false; }
  } else {
    if (!parseInt(v, n)) { err = "expected a whole number"; return false; }
    if (!rangeOk(d, n)) {
      err = String("out of range ") + d->minV + ".." + d->maxV;
      if (strcmp(d->name, "invertTurnDirection") == 0) err = "expected 1 or -1";
      return false;
    }
  }
  settingPut(s, d, n);
  return true;
}

bool settingsValidate(Settings& s, Print* report) {
  Settings def;
  configDefaults(def);
  bool allOk = true;
  for (size_t i = 0; i < kSettingDefCount; i++) {
    const SettingDef* d = &kSettingDefs[i];
    int32_t v = settingGet(s, d);
    bool ok = d->type == ST_BOOL ? (v == 0 || v == 1) : rangeOk(d, v);
    if (!ok) {
      settingPut(s, d, settingGet(def, d));
      allOk = false;
      if (report) report->printf("settings: %s = %ld is invalid, using default %s\n", d->name, (long)v,
                                 settingValueText(def, d).c_str());
    }
  }
  return allOk;
}

// ---------------------------------------------------------------- button map helpers
static const char* kButtonNames[PB_COUNT] = {"UP", "DOWN", "LEFT", "RIGHT", "CROSS", "CIRCLE", "L1", "L2", "PS"};
static const char* kActionNames[MA_COUNT] = {"none", "md", "mp3", "raw", "panels"};
static const char* kTargetNames[MT_COUNT] = {"dome", "body", "both"};

const char* padButtonText(uint8_t b) { return b < PB_COUNT ? kButtonNames[b] : "?"; }
const char* mapActionText(uint8_t a) { return a < MA_COUNT ? kActionNames[a] : "?"; }
const char* mapTargetText(uint8_t t) { return t < MT_COUNT ? kTargetNames[t] : "?"; }

static bool nameParse(const char* s, const char* const* names, uint8_t count, uint8_t& out) {
  for (uint8_t i = 0; i < count; i++)
    if (!strcasecmp(s, names[i])) { out = i; return true; }
  return false;
}
bool padButtonParse(const char* s, uint8_t& b) { return nameParse(s, kButtonNames, PB_COUNT, b); }
bool mapActionParse(const char* s, uint8_t& a) { return nameParse(s, kActionNames, MA_COUNT, a); }
bool mapTargetParse(const char* s, uint8_t& t) { return nameParse(s, kTargetNames, MT_COUNT, t); }

String comboText(uint16_t mask) {
  if (!mask) return "-";
  String out;
  for (uint8_t b = 0; b < PB_COUNT; b++) {
    if (!(mask & PBIT(b))) continue;
    if (out.length()) out += '+';
    out += kButtonNames[b];
  }
  return out;
}

bool comboParse(const char* s, uint16_t& mask) {
  mask = 0;
  if (!s || !*s || !strcmp(s, "-")) return true;
  char buf[48];
  strlcpy(buf, s, sizeof(buf));
  for (char* tok = strtok(buf, "+"); tok; tok = strtok(nullptr, "+")) {
    uint8_t b;
    if (!padButtonParse(tok, b)) return false;
    mask |= PBIT(b);
  }
  return true;
}

String mapEntryText(const ButtonMapEntry& e) {
  String s = String("trig=") + padButtonText(e.trigger) + " held=" + comboText(e.held) + " not=" + comboText(e.notHeld) +
             " act=" + mapActionText(e.action) + " tgt=" + mapTargetText(e.target) + " val=" + e.value + " cmd=" + e.cmd;
  return s;
}

// Panel sequence: "panel:delay_s:open_s" items separated by commas, panel 1..10, times 0..600 s.
static bool panelSpecValid(const char* spec) {
  if (!*spec) return false;
  char buf[MAP_CMD_LEN];
  strlcpy(buf, spec, sizeof(buf));
  for (char* tok = strtok(buf, ","); tok; tok = strtok(nullptr, ",")) {
    int p, d, t;
    char extra;
    if (sscanf(tok, "%d:%d:%d%c", &p, &d, &t, &extra) != 3) return false;
    if (p < 1 || p > 10 || d < 0 || d > 600 || t < 0 || t > 600) return false;
  }
  return true;
}

bool buttonMapValidateEntry(const ButtonMapEntry& e, String& err) {
  const uint16_t all = PBIT(PB_COUNT) - 1;
  if (e.trigger >= PB_COUNT) { err = "bad trigger"; return false; }
  if (e.action >= MA_COUNT) { err = "bad action"; return false; }
  if (e.target >= MT_COUNT) { err = "bad target"; return false; }
  if ((e.held | e.notHeld) & ~all) { err = "bad button mask"; return false; }
  if (e.held & e.notHeld) { err = "a button is both held and not held"; return false; }
  if (memchr(e.cmd, 0, MAP_CMD_LEN) == nullptr) { err = "cmd not terminated"; return false; }
  switch (e.action) {
    case MA_MD:
      if (e.value < 0 || e.value > 99) { err = "md needs val 0..99"; return false; }
      break;
    case MA_MP3:
      if (e.value < 0 || e.value > 999) { err = "mp3 needs val 0..999"; return false; }
      break;
    case MA_RAW:
      if (!e.cmd[0]) { err = "raw needs cmd"; return false; }
      break;
    case MA_PANELS:
      if (e.value < 0 || e.value > 999) { err = "panels needs val 0..999 (sound, 0 = none)"; return false; }
      if (!panelSpecValid(e.cmd)) { err = "panels needs cmd like 1:0:5,3:2:4 (panel 1-10 : delay s : open s)"; return false; }
      break;
  }
  return true;
}

void buttonMapDefaults(ButtonMap& m) {
  memset(&m, 0, sizeof(m));
  m.magic = MAP_MAGIC;
  m.version = MAP_VERSION;
  m.count = kDefaultButtonMapCount;
  memcpy(m.e, kDefaultButtonMap, sizeof(ButtonMapEntry) * kDefaultButtonMapCount);
}

extern MarcDuinoController domeMarcDuino;
extern MarcDuinoController bodyMarcDuino;

static void runAction(MarcDuinoController& md, const ButtonMapEntry& e) {
  switch (e.action) {
    case MA_MD:     md.sendFunction(e.value); break;
    case MA_MP3:    md.sendSoundFile(e.value); break;
    case MA_RAW:    md.sendRaw(e.cmd); break;
    case MA_PANELS: md.sendSoundFile(e.value); md.startPanelSequence(e.cmd); break;
    default: break;
  }
}

void buttonMapDispatch(uint16_t clicked, uint16_t held) {
  if (!clicked) return;
  for (uint8_t i = 0; i < buttonMap.count; i++) {
    const ButtonMapEntry& e = buttonMap.e[i];
    if (!(clicked & PBIT(e.trigger))) continue;
    if ((held & e.held) != e.held) continue;
    if (held & e.notHeld) continue;
#ifdef SHADOW_VERBOSE
    Serial.printf("map %u: %s\n", i, mapEntryText(e).c_str());
#endif
    buttonMapDispatchRow(i);
  }
}

void buttonMapDispatchRow(uint8_t i) {
  if (i >= buttonMap.count) return;
  const ButtonMapEntry& e = buttonMap.e[i];
  if (e.target == MT_DOME || e.target == MT_BOTH) runAction(domeMarcDuino, e);
  if (e.target == MT_BODY || e.target == MT_BOTH) runAction(bodyMarcDuino, e);
}

// ---------------------------------------------------------------- store
static const size_t MAP_HEADER = offsetof(ButtonMap, e);

void settingsFactoryReset() {
  configDefaults(settings);
  buttonMapDefaults(buttonMap);
}

bool settingsLoad(Print* report) {
  Preferences prefs;
  if (!prefs.begin(NVS_NS, true)) {   // read-only open fails when the namespace does not exist yet
    if (report) report->println(F("settings: nothing saved, using Config.cpp defaults"));
    return false;
  }
  bool any = false;
  Settings s;
  if (prefs.getBytesLength("cfg") == sizeof(Settings) && prefs.getBytes("cfg", &s, sizeof(s)) == sizeof(s) &&
      s.magic == SETTINGS_MAGIC && s.version == SETTINGS_VERSION && s.size == sizeof(Settings)) {
    settingsValidate(s, report);
    settings = s;
    any = true;
    if (report) report->println(F("settings: loaded from NVS"));
  } else if (prefs.isKey("cfg")) {
    if (report) report->println(F("settings: stored settings are from another firmware version, using defaults"));
  }

  size_t len = prefs.getBytesLength("map");
  if (len >= MAP_HEADER) {
    static ButtonMap m;   // static: 2 KB is too much for the loop task stack
    memset(&m, 0, sizeof(m));
    bool ok = len <= sizeof(m) && prefs.getBytes("map", &m, len) == len && m.magic == MAP_MAGIC &&
              m.version == MAP_VERSION && m.count <= MAP_MAX_ENTRIES && len == MAP_HEADER + m.count * sizeof(ButtonMapEntry);
    String err;
    for (uint8_t i = 0; ok && i < m.count; i++) {
      if (!buttonMapValidateEntry(m.e[i], err)) {
        ok = false;
        if (report) report->printf("map: row %u invalid (%s)\n", i, err.c_str());
      }
    }
    if (ok) {
      buttonMap = m;
      any = true;
      if (report) report->printf("map: loaded %u rows from NVS\n", m.count);
    } else if (report) {
      report->println(F("map: stored map unusable, using Config.cpp defaults"));
    }
  }
  prefs.end();
  return any;
}

bool settingsSave() {
  Preferences prefs;
  if (!prefs.begin(NVS_NS, false)) return false;
  settings.magic = SETTINGS_MAGIC;
  settings.version = SETTINGS_VERSION;
  settings.size = sizeof(Settings);
  buttonMap.magic = MAP_MAGIC;
  buttonMap.version = MAP_VERSION;
  size_t mapLen = MAP_HEADER + buttonMap.count * sizeof(ButtonMapEntry);
  bool ok = prefs.putBytes("cfg", &settings, sizeof(settings)) == sizeof(settings) &&
            prefs.putBytes("map", &buttonMap, mapLen) == mapLen;
  prefs.end();
  return ok;
}

void settingsBegin() {
  settingsFactoryReset();
  settingsLoad(&Serial);
}
