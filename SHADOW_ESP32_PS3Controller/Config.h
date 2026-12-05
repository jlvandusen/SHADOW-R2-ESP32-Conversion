#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// === Features ===
#define SHADOW_DEBUG
// #define SHADOW_VERBOSE
#define MD_BODY_CONNECTED

// === Controller Mode ===
// Comment out one to choose your controller type
#define USE_PS3BT_USBHOST     // Original USB Host Shield + PS3 Navigation controller
// #define USE_BLUEPAD32       // Native Bluetooth via Bluepad32 library (PS4/PS5/Switch/Xbox/etc.)

// === Drive Settings ===
extern byte drivespeed1;
extern byte drivespeed2;
extern byte turnspeed;
extern byte domespeed;
extern byte ramping;
extern byte joystickFootDeadZoneRange;
extern byte joystickDomeDeadZoneRange;
extern byte driveDeadBandRange;
extern int  invertTurnDirection;

extern byte domeAutoSpeed;
extern int  time360DomeTurn;

// === Drive hardware: pick ONE foot drive and ONE dome drive ===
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
#define RS485_DE_PIN       -1     // MAX485-style module: its DE+RE pin; auto-direction module: -1

const int motorControllerBaudRate = 9600;    // Sabertooth / SyRen
const int marcDuinoBaudRate = 9600;
const uint32_t motorBusBaudRate = 115200;    // ZLAC8015D / hoverboard
const unsigned long motorSerialLatency = 25; // ms between motor updates (classic SHADOW value)

#define SABERTOOTH_ADDR 128
#define SYREN_ADDR      129

// ZLAC8015D foot drive (see r2d2/motor_drives/firmware/README.md)
extern uint8_t zlacNodeId;
extern int16_t zlacMaxRpm;            // full stick (drivespeed2) = this rpm
extern uint16_t zlacAccelMs, zlacDecelMs, zlacWatchdogMs;
extern bool zlacInvertLeft, zlacInvertRight;

// Hoverboard FOC foot drive
extern int16_t hoverMaxCmd;           // full stick = this command (FOC range -1000..1000)
extern bool hoverInvertSpeed, hoverInvertSteer;

// === Coin Slot LEDs ===
#define numberOfCoinSlotLEDs 3   // pins in Config.cpp (not GPIO1/3: UART0)
extern int COIN_SLOT_LED_PINS[numberOfCoinSlotLEDs];
extern unsigned long nextCoinSlotLedFlash[numberOfCoinSlotLEDs];
extern int coinSlotLedState[numberOfCoinSlotLEDs];

// === Button Configurations (extern declarations) ===
// All buttons from your original code — using const char* instead of String

// Directional single
extern int btnUP_type, btnUP_MD_func, btnUP_cust_MP3_num, btnUP_cust_LD_type, btnUP_cust_panel;
extern const char* btnUP_cust_LD_text;

extern int btnLeft_type, btnLeft_MD_func, btnLeft_cust_MP3_num, btnLeft_cust_LD_type, btnLeft_cust_panel;
extern const char* btnLeft_cust_LD_text;

extern int btnRight_type, btnRight_MD_func, btnRight_cust_MP3_num, btnRight_cust_LD_type, btnRight_cust_panel;
extern const char* btnRight_cust_LD_text;

extern int btnDown_type, btnDown_MD_func, btnDown_cust_MP3_num, btnDown_cust_LD_type, btnDown_cust_panel;
extern const char* btnDown_cust_LD_text;

// L2 + Direction
extern int btnUP_L2_type, btnUP_L2_MD_func, btnUP_L2_cust_MP3_num, btnUP_L2_cust_LD_type, btnUP_L2_cust_panel;
extern const char* btnUP_L2_cust_LD_text;

extern int btnLeft_L2_type, btnLeft_L2_MD_func;
extern int btnRight_L2_type, btnRight_L2_MD_func;
extern int btnDown_L2_type, btnDown_L2_MD_func, btnDown_L2_cust_MP3_num;

// CIRCLE + Direction
extern int btnUP_CIRCLE_type, btnUP_CIRCLE_MD_func;
extern int btnLeft_CIRCLE_type, btnLeft_CIRCLE_MD_func;
extern int btnRight_CIRCLE_type, btnRight_CIRCLE_MD_func;
extern int btnDown_CIRCLE_type, btnDown_CIRCLE_MD_func;

// PS + Direction
extern int btnUP_PS_type, btnUP_PS_MD_func, btnUP_PS_cust_MP3_num;
extern int btnLeft_PS_type, btnLeft_PS_MD_func, btnLeft_PS_cust_MP3_num;
extern const char* btnLeft_PS_cust_LD_text;
extern int btnRight_PS_type, btnRight_PS_MD_func, btnRight_PS_cust_MP3_num;
extern const char* btnRight_PS_cust_LD_text;
extern int btnDown_PS_type, btnDown_PS_MD_func, btnDown_PS_cust_MP3_num;

// L1 + Direction
extern int btnUP_L1_type, btnUP_L1_MD_func;
extern int btnLeft_L1_type, btnLeft_L1_MD_func, btnLeft_L1_cust_MP3_num;
extern int btnRight_L1_type, btnRight_L1_MD_func, btnRight_L1_cust_MP3_num;
extern int btnDown_L1_type, btnDown_L1_MD_func, btnDown_L1_cust_MP3_num;

// Face + Shoulder
extern int btnCross_L1_type, btnCross_L1_MD_func;
extern int btnCircle_L1_type, btnCircle_L1_MD_func;
extern int btnCircle_L2_type, btnCircle_L2_MD_func;

// Triple combos
extern int btnUP_L1_L2_type, btnUP_L1_L2_MD_func, btnUP_L1_L2_cust_MP3_num;
extern int btnRight_L1_L2_type, btnRight_L1_L2_MD_func, btnRight_L1_L2_cust_MP3_num;
extern int btnDown_L1_L2_type, btnDown_L1_L2_MD_func, btnDown_L1_L2_cust_MP3_num;
extern int btnLeft_L1_L2_type, btnLeft_L1_L2_MD_func, btnLeft_L1_L2_cust_MP3_num;
extern int btnCross_L1_L2_type, btnCross_L1_L2_MD_func, btnCross_L1_L2_cust_MP3_num;
extern int btnCircle_L1_L2_type, btnCircle_L1_L2_MD_func;

// Single face buttons
extern int btnCross_type, btnCross_MD_func;
extern int btnCircle_type, btnCircle_MD_func;

// Foot Trigger (simple MD_func only)
extern int FTbtnUP_MD_func, FTbtnLeft_MD_func, FTbtnRight_MD_func, FTbtnDown_MD_func;
extern int FTbtnUP_L2_MD_func, FTbtnLeft_L2_MD_func, FTbtnRight_L2_MD_func, FTbtnDown_L2_MD_func;
extern int FTbtnUP_CIRCLE_MD_func, FTbtnLeft_CIRCLE_MD_func, FTbtnRight_CIRCLE_MD_func, FTbtnDown_CIRCLE_MD_func;
extern int FTbtnUP_PS_MD_func, FTbtnLeft_PS_MD_func, FTbtnRight_PS_MD_func, FTbtnDown_PS_MD_func;
extern int FTbtnUP_L1_MD_func, FTbtnLeft_L1_MD_func, FTbtnRight_L1_MD_func, FTbtnDown_L1_MD_func;

// Custom Panel Support (only for buttons that use it — e.g. UP)
extern bool btnUP_use_DP1, btnUP_use_DP2, btnUP_use_DP3, btnUP_use_DP4, btnUP_use_DP5;
extern bool btnUP_use_DP6, btnUP_use_DP7, btnUP_use_DP8, btnUP_use_DP9, btnUP_use_DP10;
extern int btnUP_DP1_open_start_delay, btnUP_DP1_stay_open_time;
extern int btnUP_DP2_open_start_delay, btnUP_DP2_stay_open_time;
extern int btnUP_DP3_open_start_delay, btnUP_DP3_stay_open_time;
extern int btnUP_DP4_open_start_delay, btnUP_DP4_stay_open_time;
extern int btnUP_DP5_open_start_delay, btnUP_DP5_stay_open_time;
extern int btnUP_DP6_open_start_delay, btnUP_DP6_stay_open_time;
extern int btnUP_DP7_open_start_delay, btnUP_DP7_stay_open_time;
extern int btnUP_DP8_open_start_delay, btnUP_DP8_stay_open_time;
extern int btnUP_DP9_open_start_delay, btnUP_DP9_stay_open_time;
extern int btnUP_DP10_open_start_delay, btnUP_DP10_stay_open_time;

#endif