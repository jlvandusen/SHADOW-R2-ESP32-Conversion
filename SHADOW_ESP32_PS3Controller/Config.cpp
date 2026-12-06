#include "Config.h"

// The values in this file are the DEFAULTS. At boot the settings store (Settings.cpp) starts from them and then
// loads anything saved in NVS from the serial menu ("show", "set", "save", "defaults"). A board with nothing saved
// runs exactly these values. See docs/SETTINGS.md.

Settings settings;

// Classic SHADOW names, kept so the rest of the code reads as before: they point into the live settings.
uint8_t&  drivespeed1               = settings.drivespeed1;
uint8_t&  drivespeed2               = settings.drivespeed2;
uint8_t&  turnspeed                 = settings.turnspeed;
uint8_t&  domespeed                 = settings.domespeed;
uint8_t&  ramping                   = settings.ramping;
uint8_t&  joystickFootDeadZoneRange = settings.joystickFootDeadZoneRange;
uint8_t&  joystickDomeDeadZoneRange = settings.joystickDomeDeadZoneRange;
uint8_t&  driveDeadBandRange        = settings.driveDeadBandRange;
int8_t&   invertTurnDirection       = settings.invertTurnDirection;
uint8_t&  domeAutoSpeed             = settings.domeAutoSpeed;
uint16_t& time360DomeTurn           = settings.time360DomeTurn;
uint8_t&  zlacNodeId                = settings.zlacNodeId;
int16_t&  zlacMaxRpm                = settings.zlacMaxRpm;
uint16_t& zlacAccelMs               = settings.zlacAccelMs;
uint16_t& zlacDecelMs               = settings.zlacDecelMs;
uint16_t& zlacWatchdogMs            = settings.zlacWatchdogMs;
bool&     zlacInvertLeft            = settings.zlacInvertLeft;
bool&     zlacInvertRight           = settings.zlacInvertRight;
int16_t&  hoverMaxCmd               = settings.hoverMaxCmd;
bool&     hoverInvertSpeed          = settings.hoverInvertSpeed;
bool&     hoverInvertSteer          = settings.hoverInvertSteer;

void configDefaults(Settings& s) {
  memset(&s, 0, sizeof(s));
  s.magic = SETTINGS_MAGIC;
  s.version = SETTINGS_VERSION;
  s.size = sizeof(Settings);

  // === Drive hardware (the FOOT_DRIVE_* / DOME_DRIVE_* define in Config.h) ===
#if defined(FOOT_DRIVE_SABERTOOTH)
  s.footDrive = FOOT_SABERTOOTH;
#elif defined(FOOT_DRIVE_ZLAC8015D)
  s.footDrive = FOOT_ZLAC8015D;
#elif defined(FOOT_DRIVE_HOVERBOARD)
  s.footDrive = FOOT_HOVERBOARD;
#else
  s.footDrive = FOOT_NONE;
#endif
#if defined(DOME_DRIVE_SYREN)
  s.domeDrive = DOME_SYREN;
#else
  s.domeDrive = DOME_NONE;
#endif

  // === Drive Settings ===
  s.drivespeed1 = 100;
  s.drivespeed2 = 127;
  s.turnspeed = 100;
  s.domespeed = 75;
  s.ramping = 3;
  s.joystickFootDeadZoneRange = 15;
  s.joystickDomeDeadZoneRange = 10;
  s.driveDeadBandRange = 10;
  s.invertTurnDirection = -1;

  s.domeAutoSpeed = 60;
  s.time360DomeTurn = 1250;

  s.sabertoothAddr = SABERTOOTH_ADDR;
  s.syrenAddr = SYREN_ADDR;

  // === Foot drive backends ===
  s.zlacNodeId = 1;
  s.zlacMaxRpm = 200;              // 200 rpm on the 131 mm ZLTECH wheel = 1.37 m/s at full stick
  s.zlacAccelMs = 400;
  s.zlacDecelMs = 400;
  s.zlacWatchdogMs = 300;          // driver stops both motors if the ESP32 goes quiet this long
  s.zlacInvertLeft = false;        // mirrored feet
  s.zlacInvertRight = true;

  s.hoverMaxCmd = 600;
  s.hoverInvertSpeed = false;
  s.hoverInvertSteer = false;

  // === MarcDuino ===
#ifdef MD_BODY_CONNECTED
  s.mdBodyConnected = true;
#else
  s.mdBodyConnected = false;
#endif
  s.padUsesShadowMap = false;      // Bluepad32 sketch: false keeps its own button actions
}

// === Coin Slot ===
int COIN_SLOT_LED_PINS[numberOfCoinSlotLEDs] = {2, 4, 32};   // was {2, 3, 4}: GPIO3 is UART0 RX
unsigned long nextCoinSlotLedFlash[numberOfCoinSlotLEDs];
int coinSlotLedState[numberOfCoinSlotLEDs];

// === Button -> MarcDuino map (defaults) ===
// One row per classic SHADOW button variable set, in the order the old code checked them (rows run in this order,
// and several can fire on one click: e.g. L1+L2+UP runs the UP, UP+L2, UP+L1 and UP+L1+L2 rows, as before).
//   trigger : button clicked     held : buttons that must be down     notHeld : buttons that must be up
//   MA_MD   : ":NN" MarcDuino function (old type 1)    MA_MP3 : "$N" sound (old type 2)
#define H(x) PBIT(PB_##x)
#define ROW(trig, held, notHeld, act, tgt, val) { PB_##trig, act, tgt, 0, held, notHeld, val, "" }
const ButtonMapEntry kDefaultButtonMap[] = {
  ROW(UP,     0,              0,              MA_MP3, MT_DOME, 1),     //  0 btnUP_*            (cust panels unused)
  ROW(LEFT,   0,              0,              MA_MD,  MT_DOME, 3),     //  1 btnLeft_*
  ROW(RIGHT,  0,              0,              MA_MP3, MT_DOME, 2),     //  2 btnRight_*
  ROW(DOWN,   0,              0,              MA_MD,  MT_DOME, 7),     //  3 btnDown_*
  ROW(UP,     H(L2),          0,              MA_MP3, MT_DOME, 205),   //  4 btnUP_L2_*
  ROW(LEFT,   H(L2),          0,              MA_MD,  MT_DOME, 9),     //  5 btnLeft_L2_*
  ROW(RIGHT,  H(L2),          0,              MA_MD,  MT_DOME, 8),     //  6 btnRight_L2_*
  ROW(DOWN,   H(L2),          0,              MA_MP3, MT_DOME, 102),   //  7 btnDown_L2_*
  ROW(UP,     H(CIRCLE),      0,              MA_MD,  MT_DOME, 2),     //  8 btnUP_CIRCLE_*
  ROW(LEFT,   H(CIRCLE),      0,              MA_MD,  MT_DOME, 4),     //  9 btnLeft_CIRCLE_*
  ROW(RIGHT,  H(CIRCLE),      0,              MA_MD,  MT_DOME, 7),     // 10 btnRight_CIRCLE_*
  ROW(DOWN,   H(CIRCLE),      0,              MA_MD,  MT_DOME, 10),    // 11 btnDown_CIRCLE_*
  ROW(PS,     H(UP),          0,              MA_MP3, MT_DOME, 183),   // 12 btnUP_PS_*   (PS clicked, UP held)
  ROW(PS,     H(LEFT),        0,              MA_MP3, MT_DOME, 186),   // 13 btnLeft_PS_*
  ROW(PS,     H(RIGHT),       0,              MA_MP3, MT_DOME, 185),   // 14 btnRight_PS_*
  ROW(PS,     H(DOWN),        0,              MA_MP3, MT_DOME, 184),   // 15 btnDown_PS_*
  ROW(UP,     H(L1),          0,              MA_MD,  MT_DOME, 10),    // 16 btnUP_L1_*
  ROW(LEFT,   H(L1),          0,              MA_MP3, MT_DOME, 190),   // 17 btnLeft_L1_*
  ROW(RIGHT,  H(L1),          0,              MA_MP3, MT_DOME, 186),   // 18 btnRight_L1_*
  ROW(DOWN,   H(L1),          0,              MA_MP3, MT_DOME, 188),   // 19 btnDown_L1_*
  ROW(CROSS,  H(L1),          0,              MA_MD,  MT_DOME, 26),    // 20 btnCross_L1_*
  ROW(CROSS,  0,              H(L1),          MA_MD,  MT_BODY, 40),    // 21 btnCross_*         (body board)
  ROW(CIRCLE, H(L1),          0,              MA_MD,  MT_DOME, 27),    // 22 btnCircle_L1_*
  ROW(CIRCLE, H(L2),          H(L1),          MA_MD,  MT_DOME, 11),    // 23 btnCircle_L2_*
  ROW(CIRCLE, 0,              H(L1) | H(L2),  MA_MD,  MT_BODY, 38),    // 24 btnCircle_*        (body board)
  ROW(UP,     H(L1) | H(L2),  0,              MA_MP3, MT_DOME, 5),     // 25 btnUP_L1_L2_*
  ROW(RIGHT,  H(L1) | H(L2),  0,              MA_MP3, MT_DOME, 184),   // 26 btnRight_L1_L2_*
  ROW(DOWN,   H(L1) | H(L2),  0,              MA_MP3, MT_DOME, 204),   // 27 btnDown_L1_L2_*
  ROW(LEFT,   H(L1) | H(L2),  0,              MA_MP3, MT_DOME, 6),     // 28 btnLeft_L1_L2_*
  ROW(CROSS,  H(L1) | H(L2),  0,              MA_MP3, MT_DOME, 201),   // 29 btnCross_L1_L2_*
  ROW(CIRCLE, H(L1) | H(L2),  0,              MA_MD,  MT_BODY, 30),    // 30 btnCircle_L1_L2_*  (body board)
};
const uint8_t kDefaultButtonMapCount = sizeof(kDefaultButtonMap) / sizeof(kDefaultButtonMap[0]);
#undef ROW
#undef H
static_assert(sizeof(kDefaultButtonMap) / sizeof(kDefaultButtonMap[0]) <= MAP_MAX_ENTRIES, "button map too long");
