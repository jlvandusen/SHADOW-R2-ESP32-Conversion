#ifndef SETTINGS_H
#define SETTINGS_H

// Runtime settings: every tunable from Config.cpp plus the drive choice, kept in ESP32 NVS (Preferences) and edited
// from the USB serial menu (SettingsMenu). Config.cpp holds the defaults (configDefaults, kDefaultButtonMap), so a
// board with nothing stored behaves exactly as the compiled Config.cpp says. See docs/SETTINGS.md.

#include <Arduino.h>

// ---------------------------------------------------------------- drive choice (picked at boot)
enum FootDriveType : uint8_t { FOOT_SABERTOOTH = 0, FOOT_ZLAC8015D, FOOT_HOVERBOARD, FOOT_NONE, FOOT_TYPE_COUNT };
enum DomeDriveType : uint8_t { DOME_SYREN = 0, DOME_NONE, DOME_TYPE_COUNT };

#define SETTINGS_MAGIC   0x57444853UL   // "SHDW"
#define SETTINGS_VERSION 1              // bump when the Settings layout changes (stored copies then fall back to defaults)

struct Settings {
  uint32_t magic;
  uint16_t version;
  uint16_t size;

  uint8_t footDrive;                    // FootDriveType, applied at boot
  uint8_t domeDrive;                    // DomeDriveType, applied at boot

  uint8_t drivespeed1, drivespeed2, turnspeed, domespeed, ramping;
  uint8_t joystickFootDeadZoneRange, joystickDomeDeadZoneRange, driveDeadBandRange;
  int8_t  invertTurnDirection;          // 1 or -1
  uint8_t domeAutoSpeed;
  uint16_t time360DomeTurn;

  uint8_t sabertoothAddr, syrenAddr;    // packetized-serial addresses, applied at boot

  uint8_t  zlacNodeId;                  // applied at boot
  int16_t  zlacMaxRpm;
  uint16_t zlacAccelMs, zlacDecelMs, zlacWatchdogMs;
  bool     zlacInvertLeft, zlacInvertRight;

  int16_t hoverMaxCmd;
  bool    hoverInvertSpeed, hoverInvertSteer;

  bool mdBodyConnected;                 // applied at boot
  bool padUsesShadowMap;                // Bluepad32 sketch: drive the MarcDuinos from the button map
};

extern Settings settings;               // the live values (Config.h exposes the classic names as references)
void configDefaults(Settings& s);       // Config.cpp: the compiled defaults

// ---------------------------------------------------------------- setting table (menu, NVS checks, JSON)
enum SettingType : uint8_t { ST_U8, ST_I8, ST_U16, ST_I16, ST_BOOL, ST_FOOT, ST_DOME };
enum SettingFlags : uint8_t {
  SF_MOTOR  = 1,   // changes motor behaviour: motors are stopped while it is applied
  SF_REBOOT = 2,   // read once at boot: save and reboot to apply
};

struct SettingDef {
  const char* name;
  SettingType type;
  uint16_t offset;
  int32_t minV, maxV;
  uint8_t flags;
  const char* unit;
  const char* help;
};

extern const SettingDef kSettingDefs[];
extern const size_t kSettingDefCount;

const SettingDef* settingFind(const char* name);
int32_t settingGet(const Settings& s, const SettingDef* d);
// Parses and range-checks v (number, true/false/on/off, or a drive name) into s. On failure err says why.
bool settingParse(Settings& s, const SettingDef* d, const char* v, String& err);
String settingValueText(const Settings& s, const SettingDef* d);
bool settingsValidate(Settings& s, Print* report);   // clamps bad values to defaults; true if all were fine

const char* footDriveText(uint8_t t);
const char* domeDriveText(uint8_t t);

// ---------------------------------------------------------------- button -> MarcDuino map
enum PadButton : uint8_t { PB_UP = 0, PB_DOWN, PB_LEFT, PB_RIGHT, PB_CROSS, PB_CIRCLE, PB_L1, PB_L2, PB_PS, PB_COUNT };
#define PBIT(b) ((uint16_t)(1u << (b)))

enum MapAction : uint8_t {
  MA_NONE = 0,   // do nothing
  MA_MD,         // MarcDuino function: value -> ":NN"   (old type 1)
  MA_MP3,        // sound: value -> "$N", nothing if value <= 0   (old type 2)
  MA_RAW,        // send cmd as-is
  MA_PANELS,     // sound value (if > 0) plus a timed panel sequence in cmd: "panel:delay_s:open_s,..."
  MA_COUNT
};
enum MapTarget : uint8_t { MT_DOME = 0, MT_BODY, MT_BOTH, MT_COUNT };

#define MAP_CMD_LEN     32
#define MAP_MAX_ENTRIES 48
#define MAP_MAGIC       0x4D42   // "BM"
#define MAP_VERSION     1

// One row: when `trigger` is clicked while every button in `held` is down and no button in `notHeld` is down,
// run `action` on `target`. Rows run in table order; several rows can fire on one click.
struct ButtonMapEntry {
  uint8_t  trigger;     // PadButton
  uint8_t  action;      // MapAction
  uint8_t  target;      // MapTarget
  uint8_t  reserved;
  uint16_t held;        // PBIT mask
  uint16_t notHeld;     // PBIT mask
  int16_t  value;       // MarcDuino function or MP3 number
  char     cmd[MAP_CMD_LEN];
};

struct ButtonMap {
  uint16_t magic;
  uint8_t  version;
  uint8_t  count;
  ButtonMapEntry e[MAP_MAX_ENTRIES];
};

extern ButtonMap buttonMap;
extern const ButtonMapEntry kDefaultButtonMap[];   // Config.cpp
extern const uint8_t kDefaultButtonMapCount;

void buttonMapDefaults(ButtonMap& m);
bool buttonMapValidateEntry(const ButtonMapEntry& e, String& err);
// clicked: buttons clicked since the last call; held: buttons down now (PBIT masks)
void buttonMapDispatch(uint16_t clicked, uint16_t held);
void buttonMapDispatchRow(uint8_t i);                   // run one row now (menu "map test")

const char* padButtonText(uint8_t b);
String comboText(uint16_t mask);                         // "L1+L2", "-" for none
bool comboParse(const char* s, uint16_t& mask);          // "L1+L2", "-" or "" for none
const char* mapActionText(uint8_t a);
const char* mapTargetText(uint8_t t);
bool mapActionParse(const char* s, uint8_t& a);
bool mapTargetParse(const char* s, uint8_t& t);
bool padButtonParse(const char* s, uint8_t& b);
String mapEntryText(const ButtonMapEntry& e);            // "trig=UP held=L2 not=- act=mp3 tgt=dome val=205 cmd="

// ---------------------------------------------------------------- store
void settingsBegin();        // defaults, then NVS; call first thing in setup()
bool settingsSave();         // settings + map to NVS
bool settingsLoad(Print* report);
void settingsFactoryReset(); // defaults in RAM (save to make them stick)

#endif
