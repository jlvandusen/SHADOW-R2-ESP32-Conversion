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

// === Hardware ===
const int motorControllerBaudRate = 9600;
const int marcDuinoBaudRate = 9600;

#define SABERTOOTH_ADDR 128
#define SYREN_ADDR      129

// === Coin Slot LEDs ===
#define numberOfCoinSlotLEDs 3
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