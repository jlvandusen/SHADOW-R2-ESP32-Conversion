
/*  SHADOW_ESP32_Bluepad32 — Complete conversion
 *  Supports: ESP32 (HUZZAH32), ESP32-S3, ESP32-C3, ESP32-C6
 *  Input: Bluepad32 (BLE/BT controllers: PS, Xbox, Switch, Wii, etc.)
 *  Behavior: Edge-triggered actions + drive mapping from sticks
 *
 *  References:
 *    - Bluepad32 install & supported boards: https://bluepad32.readthedocs.io/en/latest/plat_arduino/  (board URLs, how-to)  [Docs]
 *    - Arduino-ESP32 core 3.x adds ESP32-C6 support: https://espressif.github.io/arduino-esp32/         [Docs]
 *    - Bluepad32 Controller API example: https://github.com/ricardoquesada/bluepad32-arduino/blob/main/examples/Controller/Controller.ino  [GitHub]
 */

#include <Bluepad32.h>
#include "Config.h"
#include "DriveController.h"
#include "MarcDuinoController.h"
#include "SettingsMenu.h"

// Settings (drive type, speeds, button map) can be changed at runtime from the USB serial menu (115200, "help")
// and are kept in NVS; docs/SETTINGS.md. With padUsesShadowMap on, the pad's buttons run the classic SHADOW
// button -> MarcDuino map instead of the stub actions below.

// Drive and MarcDuino hardware: foot drive (Sabertooth / ZLAC8015D / hoverboard) and dome drive (SyRen)
// default to the Config.h defines (pin map there too) and can be switched from the serial menu ("drive", "dome").
DriveController driveController;
MarcDuinoController domeMarcDuino(false);   // Dome board
MarcDuinoController bodyMarcDuino(true);    // Body board

// ---------- Board detection & LED pin ----------
#if defined(CONFIG_IDF_TARGET_ESP32)
  #define BOARD_NAME "HUZZAH32 / ESP32-WROOM32"
  #define LED_PIN 13    // HUZZAH32 built-in LED  (Adafruit docs)
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
  #define BOARD_NAME "ESP32-S3"
  #define LED_PIN 38    // adjust per your S3 devkit
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
  #define BOARD_NAME "ESP32-C3"
  #define LED_PIN 8     // common on many C3 mini boards
#elif defined(CONFIG_IDF_TARGET_ESP32C6)
  #define BOARD_NAME "ESP32-C6"
  #define LED_PIN 8     // DFRobot Beetle C6 RGB LED = GPIO8 (wiki)
#else
  #define BOARD_NAME "Unknown ESP32"
  #define LED_PIN 13
#endif

// ---------- Legacy compatibility (actions) ----------
// Replace / extend this list to match your USB Host version 1:1.
enum ShadowAction : uint16_t {
  ACT_NONE = 0,
  ACT_TOGGLE_MAIN,         // Main power/enable
  ACT_PANEL_OPEN,
  ACT_PANEL_CLOSE,
  ACT_HOLO_TOGGLE,
  ACT_SOUND_BANK_NEXT,
  ACT_SOUND_PLAY_1,
  ACT_SOUND_PLAY_2,
  ACT_SERVO_HEAD_LEFT,
  ACT_SERVO_HEAD_RIGHT,
  ACT_SERVO_HEAD_CENTER,
  ACT_SERVO_HEAD_UP,       // <-- Added (fixes your compile error)
  ACT_SERVO_HEAD_DOWN,     // <-- Added (fixes your compile error)
  ACT_SERVO_DOOR_OPEN,
  ACT_SERVO_DOOR_CLOSE,
  ACT_LIGHTS_TOGGLE,
  ACT_RUMBLE_TEST,
};

// ---------- Downstream SHADOW / MarcDuino hooks (stubs) ----------
// Replace TODO bodies with your real implementations.
// These stubs keep the sketch buildable immediately.
static void md_toggle_main()         { Serial.println("[MD] toggle_main"); }
static void md_panel_open()          { Serial.println("[MD] panel_open"); }
static void md_panel_close()         { Serial.println("[MD] panel_close"); }
static void md_holo_toggle()         { Serial.println("[MD] holo_toggle"); }
static void md_sound_bank_next()     { Serial.println("[MD] sound_bank_next"); }
static void md_play_sound(int id)    { Serial.printf("[MD] play_sound(%d)\n", id); }
static void md_servo_head(int dir)   { Serial.printf("[MD] servo_head dir=%d\n", dir); } // -1 left, +1 right
static void md_servo_head_center()   { Serial.println("[MD] servo_head_center"); }
static void md_servo_head_vertical(int dir) { Serial.printf("[MD] servo_head_vertical dir=%d\n", dir); } // +1 up, -1 down
static void md_servo_door(bool open) { Serial.printf("[MD] servo_door open=%d\n", open); }
static void md_lights_toggle()       { Serial.println("[MD] lights_toggle"); }

// Map “actions” to your stubs (edit freely)
void shadow_run_action(ShadowAction a, ControllerPtr pad = nullptr) {
  switch (a) {
    case ACT_TOGGLE_MAIN:        md_toggle_main(); break;
    case ACT_PANEL_OPEN:         md_panel_open();  break;
    case ACT_PANEL_CLOSE:        md_panel_close(); break;
    case ACT_HOLO_TOGGLE:        md_holo_toggle(); break;
    case ACT_SOUND_BANK_NEXT:    md_sound_bank_next(); break;
    case ACT_SOUND_PLAY_1:       md_play_sound(1); break;
    case ACT_SOUND_PLAY_2:       md_play_sound(2); break;
    case ACT_SERVO_HEAD_LEFT:    md_servo_head(-1); break;
    case ACT_SERVO_HEAD_RIGHT:   md_servo_head(+1); break;
    case ACT_SERVO_HEAD_CENTER:  md_servo_head_center(); break;
    case ACT_SERVO_HEAD_UP:      md_servo_head_vertical(+1); break;
    case ACT_SERVO_HEAD_DOWN:    md_servo_head_vertical(-1); break;
    case ACT_SERVO_DOOR_OPEN:    md_servo_door(true); break;
    case ACT_SERVO_DOOR_CLOSE:   md_servo_door(false); break;
    case ACT_LIGHTS_TOGGLE:      md_lights_toggle(); break;
    case ACT_RUMBLE_TEST:
      if (pad) pad->setRumble(0xC0 /*force*/, 0xC0 /*duration*/);  // rumble (device-dependent intensity)
      break;
    default: break;
  }
}

// ---------- Drive mapping (sticks -> motion) ----------
static const int16_t STICK_DEADZONE = 32;
static inline int16_t dz(int16_t v) { return (abs(v) < STICK_DEADZONE) ? 0 : v; }

// Same mapping as the PS3 SHADOW: left stick drives the feet (L2 held = drivespeed2), right stick X turns the dome.
// Bluepad32 axes run about -511..512 with up = negative, the same sense as the PS3 hat (0 = up).
static inline int scaleAxis(int16_t v, int outMax) { return (int)constrain((long)v * outMax / 512, -outMax, outMax); }

void shadow_drive_from_sticks(int16_t lx, int16_t ly, int16_t rx, bool turbo) {
  int footSpeed = scaleAxis(ly, turbo ? drivespeed2 : drivespeed1);
  int footTurn  = scaleAxis(lx, turnspeed) * invertTurnDirection;
  driveController.setFootTarget(footSpeed, footTurn);
  driveController.setDomeTarget(scaleAxis(rx, domespeed));
}

// ---------- Bluepad32 globals ----------
ControllerPtr g_ctl[BP32_MAX_GAMEPADS] = {nullptr};

// Edge tracker for “press/release” semantics
struct BtnState {
  uint32_t buttons_prev = 0;   // face / shoulder / stick-press bitmask
  uint8_t  dpad_prev    = 0;   // DPAD 0x00/0x01/0x02/0x04/0x08 (+ combos)
  uint8_t  misc_prev    = 0;   // HOME/OPTIONS/SHARE bitmask
  uint16_t map_prev     = 0;   // PBIT mask for the button map (padUsesShadowMap)
};
BtnState g_state[BP32_MAX_GAMEPADS];

static inline bool rising(uint32_t now, uint32_t prev, uint32_t mask) { return ((now & mask) && !(prev & mask)); }
static inline bool falling(uint32_t now, uint32_t prev, uint32_t mask){ return (!(now & mask) && (prev & mask)); }

// Pad buttons as the PS3 Navigation buttons the button map uses: D-pad, A = Cross, B = Circle, L1, L2 (brake past
// the same threshold as the turbo), Home = PS.
static uint16_t padShadowButtons(ControllerPtr pad) {
  uint16_t h = 0;
  uint8_t d = pad->dpad();
  if (d & 0x01) h |= PBIT(PB_UP);
  if (d & 0x02) h |= PBIT(PB_RIGHT);
  if (d & 0x04) h |= PBIT(PB_DOWN);
  if (d & 0x08) h |= PBIT(PB_LEFT);
  uint32_t b = pad->buttons();
  if (b & 0x0001) h |= PBIT(PB_CROSS);
  if (b & 0x0002) h |= PBIT(PB_CIRCLE);
  if (b & 0x0010) h |= PBIT(PB_L1);
  if (pad->brake() > 128) h |= PBIT(PB_L2);
  if (pad->miscButtons() & 0x01) h |= PBIT(PB_PS);
  return h;
}

// ---------- Bluepad32 callbacks ----------
void onConnectedController(ControllerPtr ctl) {
  for (int i=0;i<BP32_MAX_GAMEPADS;i++){
    if (g_ctl[i]==nullptr) {
      g_ctl[i]=ctl;
      ControllerProperties p = ctl->getProperties();
      Serial.printf("Connected idx=%d model=%s VID=0x%04x PID=0x%04x\n",
                    i, ctl->getModelName().c_str(), p.vendor_id, p.product_id);
      driveController.stopAll();
      break;
    }
  }
}

void onDisconnectedController(ControllerPtr ctl) {
  for (int i=0;i<BP32_MAX_GAMEPADS;i++){
    if (g_ctl[i]==ctl) {
      g_ctl[i]=nullptr;
      g_state[i] = BtnState{};
      driveController.stopAll();   // lost controller: stop the droid
      Serial.printf("Disconnected idx=%d\n", i);
      break;
    }
  }
}

// ---------- Gamepad processing (full mapping) ----------
void processGamepad(ControllerPtr pad) {
  const int idx = pad->index();

  // Axes (range ~ -511..512)
  int16_t lx = dz(pad->axisX());
  int16_t ly = dz(pad->axisY());
  int16_t rx = dz(pad->axisRX());
  int16_t ry = dz(pad->axisRY());

  // Triggers (0..1023)
  int16_t throttle = pad->throttle();  // R2 (gas)
  int16_t brake    = pad->brake();     // L2 (brake)

  // Drive: left stick feet, right stick X dome, L2 held = fast speed
  (void)ry;
  shadow_drive_from_sticks(lx, ly, rx, brake > 128);

  // Bitmasks & DPAD
  uint32_t buttons_now = pad->buttons();     // face/shoulders/stick-press
  uint8_t  dpad_now    = pad->dpad();        // 0x01=UP, 0x02=RIGHT, 0x04=DOWN, 0x08=LEFT (+ combos)
  uint8_t  misc_now    = pad->miscButtons(); // HOME / OPTIONS / SHARE

  if (settings.padUsesShadowMap) {
    // ---- classic SHADOW button -> MarcDuino map ----
    uint16_t held = padShadowButtons(pad);
    uint16_t clicked = held & ~g_state[idx].map_prev;
    g_state[idx].map_prev = held;
    buttonMapDispatch(clicked, held);
  } else {
  // ---- FACE BUTTONS (A/B/X/Y) ----
  const uint32_t MASK_A = 0x0001;
  const uint32_t MASK_B = 0x0002;
  const uint32_t MASK_X = 0x0004;
  const uint32_t MASK_Y = 0x0008;

  if (rising(buttons_now, g_state[idx].buttons_prev, MASK_A)) shadow_run_action(ACT_TOGGLE_MAIN, pad);
  if (rising(buttons_now, g_state[idx].buttons_prev, MASK_B)) shadow_run_action(ACT_HOLO_TOGGLE, pad);
  if (rising(buttons_now, g_state[idx].buttons_prev, MASK_X)) shadow_run_action(ACT_SOUND_PLAY_1, pad);
  if (rising(buttons_now, g_state[idx].buttons_prev, MASK_Y)) shadow_run_action(ACT_SOUND_PLAY_2, pad);

  // ---- SHOULDERS & STICK PRESS ----
  const uint32_t MASK_L1 = 0x0010;
  const uint32_t MASK_R1 = 0x0020;
  const uint32_t MASK_L3 = 0x0040;
  const uint32_t MASK_R3 = 0x0080;

  if (rising(buttons_now, g_state[idx].buttons_prev, MASK_L1)) shadow_run_action(ACT_PANEL_OPEN, pad);
  if (rising(buttons_now, g_state[idx].buttons_prev, MASK_R1)) shadow_run_action(ACT_PANEL_CLOSE, pad);

  if (rising(buttons_now, g_state[idx].buttons_prev, MASK_L3)) shadow_run_action(ACT_SERVO_HEAD_CENTER, pad);
  if (rising(buttons_now, g_state[idx].buttons_prev, MASK_R3)) shadow_run_action(ACT_RUMBLE_TEST, pad);

  // ---- TRIGGERS (threshold emulate digital L2/R2) ----
  static const int TRIG_THR = 128;
  static bool l2_active=false, r2_active=false;
  if (!l2_active && brake > TRIG_THR)      { l2_active=true;  shadow_run_action(ACT_LIGHTS_TOGGLE, pad); }
  else if (l2_active && brake <= TRIG_THR) { l2_active=false; }
  if (!r2_active && throttle > TRIG_THR)      { r2_active=true;  shadow_run_action(ACT_SOUND_BANK_NEXT, pad); }
  else if (r2_active && throttle <= TRIG_THR) { r2_active=false; }

  // ---- DPAD (edge move commands) ----
  if (dpad_now != g_state[idx].dpad_prev) {
    switch (dpad_now) {
      case 0x01: shadow_run_action(ACT_SERVO_HEAD_UP,    pad); break; // UP
      case 0x02: shadow_run_action(ACT_SERVO_HEAD_RIGHT, pad); break; // RIGHT
      case 0x04: shadow_run_action(ACT_SERVO_HEAD_DOWN,  pad); break; // DOWN
      case 0x08: shadow_run_action(ACT_SERVO_HEAD_LEFT,  pad); break; // LEFT
      default: /* neutral / diagonals */ break;
    }
  }

  // ---- MISC (Home / Options / Share) ----
  const uint8_t MISC_HOME    = 0x01;
  const uint8_t MISC_OPTIONS = 0x02;
  const uint8_t MISC_SHARE   = 0x04;

  if ( (misc_now & MISC_HOME)    && !(g_state[idx].misc_prev & MISC_HOME) )    shadow_run_action(ACT_TOGGLE_MAIN, pad);
  if ( (misc_now & MISC_OPTIONS) && !(g_state[idx].misc_prev & MISC_OPTIONS) ) shadow_run_action(ACT_PANEL_OPEN,  pad);
  if ( (misc_now & MISC_SHARE)   && !(g_state[idx].misc_prev & MISC_SHARE) )   shadow_run_action(ACT_PANEL_CLOSE, pad);

  }  // legacy stub actions

  // ---- Optional cosmetics (LED color & player LEDs) ----
  static int colorIdx = 0;
  if (pad->a()) { // while held: rotate color (example)
    switch (colorIdx % 3) {
      case 0: pad->setColorLED(255, 0, 0); break;
      case 1: pad->setColorLED(0, 255, 0); break;
      case 2: pad->setColorLED(0, 0, 255); break;
    }
    colorIdx++;
  }
  static int seat = 0;
  if (pad->b()) { seat++; pad->setPlayerLEDs(seat & 0x0F); }

  // Save edge trackers
  g_state[idx].buttons_prev = buttons_now;
  g_state[idx].dpad_prev    = dpad_now;
  g_state[idx].misc_prev    = misc_now;
}

// ---------- Setup / Loop ----------
void setup() {
  Serial.setRxBufferSize(1024);   // room for an "import" line while the loop is busy
  Serial.begin(115200);
  settingsBegin();                // Config.cpp defaults, then anything saved from the serial menu
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  Serial.printf("SHADOW ESP32 Bluepad32 running on %s\n", BOARD_NAME);

  driveController.init();
  domeMarcDuino.init();
  if (settings.mdBodyConnected) bodyMarcDuino.init();
  settingsMenuBegin();

  // Mandatory Bluepad32 init + allow new connections
  BP32.setup(&onConnectedController, &onDisconnectedController);
  BP32.enableNewBluetoothConnections(true);

  // If you want “pairing reset”, uncomment once:
  // BP32.forgetBluetoothKeys();
}

void loop() {
  BP32.update();  // poll controllers

  bool anyConnected = false;
  for (int i=0;i<BP32_MAX_GAMEPADS;i++) {
    ControllerPtr ctl = g_ctl[i];
    if (ctl && ctl->isConnected() && ctl->isGamepad()) {
      processGamepad(ctl);
      anyConnected = true;
    }
  }
  if (!anyConnected) {             // no controller: no motion
    driveController.setFootTarget(0, 0);
    driveController.setDomeTarget(0);
  }
  driveController.update();        // ramping + motor commands every motorSerialLatency ms
  domeMarcDuino.runCustomSequences();
  if (settings.mdBodyConnected) bodyMarcDuino.runCustomSequences();
  settingsMenuTask();              // serial settings menu (non-blocking)
  digitalWrite(LED_PIN, anyConnected ? HIGH : LOW); // “connected” indicator
  delay(10);
}
