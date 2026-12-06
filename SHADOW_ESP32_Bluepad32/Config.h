#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// === Features ===
#define SHADOW_DEBUG
// #define SHADOW_VERBOSE
#define MD_BODY_CONNECTED    // default for the mdBodyConnected setting (serial menu)

// === Controller Mode ===
// Comment out one to choose your controller type
#define USE_PS3BT_USBHOST     // Original USB Host Shield + PS3 Navigation controller
// #define USE_BLUEPAD32       // Native Bluetooth via Bluepad32 library (PS4/PS5/Switch/Xbox/etc.)

// === Drive Settings ===
// These are the live values from the settings store (Settings.h): the defaults are set in Config.cpp
// (configDefaults), and the serial menu can change them at runtime. See docs/SETTINGS.md.
#include "Settings.h"
extern uint8_t&  drivespeed1;
extern uint8_t&  drivespeed2;
extern uint8_t&  turnspeed;
extern uint8_t&  domespeed;
extern uint8_t&  ramping;
extern uint8_t&  joystickFootDeadZoneRange;
extern uint8_t&  joystickDomeDeadZoneRange;
extern uint8_t&  driveDeadBandRange;
extern int8_t&   invertTurnDirection;

extern uint8_t&  domeAutoSpeed;
extern uint16_t& time360DomeTurn;

// === Drive hardware: pick ONE foot drive and ONE dome drive ===
// All backends are compiled in. These defines only set the DEFAULT drive; the serial menu
// ("drive zlac", "dome none", ...) stores another choice in NVS, used from the next boot.
#define FOOT_DRIVE_SABERTOOTH     // Sabertooth 2x12/2x25/2x32, packetized serial (classic SHADOW)
// #define FOOT_DRIVE_ZLAC8015D   // ZLTECH hub motors + ZLAC8015D over RS485 Modbus (r2d2/motor_drives)
// #define FOOT_DRIVE_HOVERBOARD  // hoverboard main board with EFeru hoverboard-firmware-hack-FOC, USART
// #define FOOT_DRIVE_NONE

#define DOME_DRIVE_SYREN          // SyRen 10/25/50, packetized serial
// #define DOME_DRIVE_NONE

#if defined(FOOT_DRIVE_SABERTOOTH) + defined(FOOT_DRIVE_ZLAC8015D) + defined(FOOT_DRIVE_HOVERBOARD) + defined(FOOT_DRIVE_NONE) != 1
  #error "Config.h: define exactly one FOOT_DRIVE_*"
#endif
#if defined(DOME_DRIVE_SYREN) + defined(DOME_DRIVE_NONE) != 1
  #error "Config.h: define exactly one DOME_DRIVE_*"
#endif

// === Pin map (ESP32-WROOM-32 / HUZZAH32) ===
// Kept clear of the USB Host Shield (SPI SCK 18, MISO 19, MOSI 23, SS 5, INT 17), the flash pins (6-11),
// input-only pins (34-39) and UART0 (1, 3).
//
//   UART2 "motor port"  GPIO21 RX / GPIO22 TX
//       Sabertooth mode:      Sabertooth + SyRen share it (packetized serial, 9600, addresses 128/129)
//       ZLAC8015D mode:       TTL-RS485 module to the ZLAC8015D (115200)
//       Hoverboard mode:      hoverboard board USART (115200, 3.3 V logic)
//   UART1               GPIO16 RX / GPIO26 TX    dome MarcDuino
//   software serial TX  GPIO27                    body MarcDuino (TX only, 9600)
//   software serial TX  GPIO25                    SyRen, when the motor port is taken by ZLAC / hoverboard
#define MOTOR_UART_NUM     2
#define MOTOR_RX_PIN       21
#define MOTOR_TX_PIN       22
#define DOME_MD_UART_NUM   1
#define DOME_MD_RX_PIN     16
#define DOME_MD_TX_PIN     26
#define BODY_MD_TX_PIN     27
#define SYREN_SOFT_TX_PIN  25
#define RS485_DE_PIN       33     // carrier board MAX3485 DE+/RE (also fine with an auto-direction module)

const int motorControllerBaudRate = 9600;    // Sabertooth / SyRen
const int marcDuinoBaudRate = 9600;
const uint32_t motorBusBaudRate = 115200;    // ZLAC8015D / hoverboard
const unsigned long motorSerialLatency = 25; // ms between motor updates (classic SHADOW value)

#define SABERTOOTH_ADDR 128     // defaults for the sabertoothAddr / syrenAddr settings
#define SYREN_ADDR      129

// ZLAC8015D foot drive (see r2d2/motor_drives/firmware/README.md) -- live values, defaults in Config.cpp
extern uint8_t&  zlacNodeId;
extern int16_t&  zlacMaxRpm;            // full stick (drivespeed2) = this rpm
extern uint16_t& zlacAccelMs;
extern uint16_t& zlacDecelMs;
extern uint16_t& zlacWatchdogMs;
extern bool&     zlacInvertLeft;
extern bool&     zlacInvertRight;

// Hoverboard FOC foot drive
extern int16_t&  hoverMaxCmd;           // full stick = this command (FOC range -1000..1000)
extern bool&     hoverInvertSpeed;
extern bool&     hoverInvertSteer;

// === Coin Slot LEDs ===
#define numberOfCoinSlotLEDs 3   // pins in Config.cpp (not GPIO1/3: UART0)
extern int COIN_SLOT_LED_PINS[numberOfCoinSlotLEDs];
extern unsigned long nextCoinSlotLedFlash[numberOfCoinSlotLEDs];
extern int coinSlotLedState[numberOfCoinSlotLEDs];

// === Button -> MarcDuino map ===
// The classic SHADOW btnXXX_type / _MD_func / _cust_MP3_num variables are now one table, kDefaultButtonMap in
// Config.cpp (editable at runtime: "map list", "map set" in the serial menu). docs/SETTINGS.md maps each old
// variable to its row.

#endif
