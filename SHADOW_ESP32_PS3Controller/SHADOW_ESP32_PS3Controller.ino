/**
 * SHADOW_ESP32.ino
 * Full ESP32-based SHADOW R2-D2 Controller
 * Supports:
 *   - PS3 Navigation Controller via USB Host Shield (USE_PS3BT_USBHOST)
 *   - Modern Bluetooth controllers via Bluepad32 (USE_BLUEPAD32) different code set
 *   - Dual MarcDuino v1.5 boards (Dome + Body)
 *   - Sabertooth (feet) + SyRen (dome) on shared packetized serial
 *   - Full original SHADOW button logic with custom panels
 *   - Settings (drive type, speeds, button map) changeable at runtime: USB serial menu, stored in NVS
 *     (type "help" at 115200; see docs/SETTINGS.md)
 */

#include "Config.h"

// === USB Host Shield + PS3BT (only if enabled) ===
#ifdef USE_PS3BT_USBHOST
  #include <usbhub.h>
  #include <PS3BT.h>
  USB Usb;
  BTD Btd(&Usb);
  PS3BT PS3Nav(&Btd);  // Connects to any paired PS3 controller
#endif

// === Bluepad32 (only if enabled) ===
#ifdef USE_BLUEPAD32
  #include <Bluepad32.h>
#endif

#include "PS3Controller.h"
#include "DriveController.h"
#include "MarcDuinoController.h"
#include "SettingsMenu.h"

// === Global Instances ===
PS3Controller ps3Controller;        // Always created with no arguments
DriveController driveController;
MarcDuinoController domeMarcDuino(false);   // Dome board
MarcDuinoController bodyMarcDuino(true);    // Body board

void setup() {
  Serial.setRxBufferSize(1024);   // room for an "import" line while the loop is busy
  Serial.begin(115200);
  settingsBegin();                // Config.cpp defaults, then anything saved from the serial menu

#ifdef SHADOW_DEBUG
  Serial.println(F("\n=== SHADOW ESP32 R2-D2 Controller Starting ==="));
#endif
#ifdef USE_PS3BT_USBHOST
  ps3Controller._ps3 = &PS3Nav;
#endif

  // === USB Host Shield Initialization (PS3BT only) ===
#ifdef USE_PS3BT_USBHOST
  if (Usb.Init() == -1) {
    Serial.println(F("ERROR: USB Host Shield failed to initialize!"));
    while (1);  // Halt
  }
#ifdef SHADOW_DEBUG
  Serial.println(F("USB Host Shield initialized successfully"));
#endif

  // Set the PS3BT pointer AFTER the object is created
  ps3Controller._ps3 = &PS3Nav;
#endif

  // === Subsystem Initialization ===
  driveController.init();
  domeMarcDuino.init();

  if (settings.mdBodyConnected) bodyMarcDuino.init();

  ps3Controller.init();
  settingsMenuBegin();

  // === Coin Slot Random LED Blinking Setup ===
  for (int i = 0; i < numberOfCoinSlotLEDs; i++) {
    pinMode(COIN_SLOT_LED_PINS[i], OUTPUT);
    digitalWrite(COIN_SLOT_LED_PINS[i], LOW);
    nextCoinSlotLedFlash[i] = millis() + random(100, 1000);
    coinSlotLedState[i] = LOW;
  }

#ifdef SHADOW_DEBUG
  Serial.println(F("Setup complete. Waiting for controller connection..."));
#endif
}

void loop() {
  // === USB Task for PS3BT ===
#ifdef USE_PS3BT_USBHOST
  Usb.Task();
#endif

  // === Main Controller Processing ===
  ps3Controller.task();        // Handles input from PS3BT or Bluepad32

  // === Drive System Update ===
  driveController.update();    // Ramping, motor commands, emotional sounds

  // === Custom Panel Sequences ===
  domeMarcDuino.runCustomSequences();

  if (settings.mdBodyConnected) bodyMarcDuino.runCustomSequences();

  // === Serial settings menu (non-blocking) ===
  settingsMenuTask();

  // === Coin Slot LED Animation ===
  flashCoinSlotLEDs();
}

// Random blinking animation for coin return slots
void flashCoinSlotLEDs() {
  for (int i = 0; i < numberOfCoinSlotLEDs; i++) {
    if (millis() >= nextCoinSlotLedFlash[i]) {
      coinSlotLedState[i] = !coinSlotLedState[i];
      digitalWrite(COIN_SLOT_LED_PINS[i], coinSlotLedState[i]);
      nextCoinSlotLedFlash[i] = millis() + random(100, 1000);
    }
  }
}