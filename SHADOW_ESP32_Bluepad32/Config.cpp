#include "Config.h"

// === Drive Settings ===
byte drivespeed1 = 100;
byte drivespeed2 = 127;
byte turnspeed = 100;
byte domespeed = 75;
byte ramping = 3;
byte joystickFootDeadZoneRange = 15;
byte joystickDomeDeadZoneRange = 10;
byte driveDeadBandRange = 10;
int  invertTurnDirection = -1;

byte domeAutoSpeed = 60;
int  time360DomeTurn = 1250;

// === Foot drive backends ===
uint8_t  zlacNodeId = 1;
int16_t  zlacMaxRpm = 200;          // 200 rpm on the 131 mm ZLTECH wheel = 1.37 m/s at full stick
uint16_t zlacAccelMs = 400, zlacDecelMs = 400;
uint16_t zlacWatchdogMs = 300;      // driver stops both motors if the ESP32 goes quiet this long
bool     zlacInvertLeft = false, zlacInvertRight = true;   // mirrored feet

int16_t  hoverMaxCmd = 600;
bool     hoverInvertSpeed = false, hoverInvertSteer = false;

// === Coin Slot ===
int COIN_SLOT_LED_PINS[numberOfCoinSlotLEDs] = {2, 4, 32};   // was {2, 3, 4}: GPIO3 is UART0 RX
unsigned long nextCoinSlotLedFlash[numberOfCoinSlotLEDs];
int coinSlotLedState[numberOfCoinSlotLEDs];

// === Button Values (from your original code) ===
int btnUP_type = 2;
int btnUP_MD_func = 11;
int btnUP_cust_MP3_num = 1;
int btnUP_cust_LD_type = 0;
int btnUP_cust_panel = 0;
const char* btnUP_cust_LD_text = "";

int btnLeft_type = 1;
int btnLeft_MD_func = 3;
int btnLeft_cust_MP3_num = 0;
int btnLeft_cust_LD_type = 0;
int btnLeft_cust_panel = 0;
const char* btnLeft_cust_LD_text = "";

int btnRight_type = 2;
int btnRight_MD_func = 13;
int btnRight_cust_MP3_num = 2;
int btnRight_cust_LD_type = 0;
int btnRight_cust_panel = 0;
const char* btnRight_cust_LD_text = "";

int btnDown_type = 1;
int btnDown_MD_func = 7;
int btnDown_cust_MP3_num = 0;
int btnDown_cust_LD_type = 0;
int btnDown_cust_panel = 0;
const char* btnDown_cust_LD_text = "";

int btnUP_L2_type = 2;
int btnUP_L2_MD_func = 0;
int btnUP_L2_cust_MP3_num = 205;
int btnUP_L2_cust_LD_type = 0;
int btnUP_L2_cust_panel = 0;
const char* btnUP_L2_cust_LD_text = "";

int btnLeft_L2_type = 1;
int btnLeft_L2_MD_func = 9;

int btnRight_L2_type = 1;
int btnRight_L2_MD_func = 8;

int btnDown_L2_type = 2;
int btnDown_L2_MD_func = 0;
int btnDown_L2_cust_MP3_num = 102;

int btnUP_CIRCLE_type = 1;
int btnUP_CIRCLE_MD_func = 2;

int btnLeft_CIRCLE_type = 1;
int btnLeft_CIRCLE_MD_func = 4;

int btnRight_CIRCLE_type = 1;
int btnRight_CIRCLE_MD_func = 7;

int btnDown_CIRCLE_type = 1;
int btnDown_CIRCLE_MD_func = 10;

int btnUP_PS_type = 2;
int btnUP_PS_MD_func = 0;
int btnUP_PS_cust_MP3_num = 183;

int btnLeft_PS_type = 2;
int btnLeft_PS_MD_func = 0;
int btnLeft_PS_cust_MP3_num = 186;
const char* btnLeft_PS_cust_LD_text = " GARY R2D2 ";

int btnRight_PS_type = 2;
int btnRight_PS_MD_func = 0;
int btnRight_PS_cust_MP3_num = 185;
const char* btnRight_PS_cust_LD_text = "DEATH STAR BITE ME";

int btnDown_PS_type = 2;
int btnDown_PS_MD_func = 0;
int btnDown_PS_cust_MP3_num = 184;

int btnUP_L1_type = 1;
int btnUP_L1_MD_func = 10;

int btnLeft_L1_type = 2;
int btnLeft_L1_MD_func = 0;
int btnLeft_L1_cust_MP3_num = 190;

int btnRight_L1_type = 2;
int btnRight_L1_MD_func = 0;
int btnRight_L1_cust_MP3_num = 186;

int btnDown_L1_type = 2;
int btnDown_L1_MD_func = 0;
int btnDown_L1_cust_MP3_num = 188;

int btnCross_L1_type = 1;
int btnCross_L1_MD_func = 26;

int btnCircle_L1_type = 1;
int btnCircle_L1_MD_func = 27;

int btnCircle_L2_type = 1;
int btnCircle_L2_MD_func = 11;

int btnUP_L1_L2_type = 2;
int btnUP_L1_L2_MD_func = 0;
int btnUP_L1_L2_cust_MP3_num = 5;

int btnRight_L1_L2_type = 2;
int btnRight_L1_L2_MD_func = 0;
int btnRight_L1_L2_cust_MP3_num = 184;

int btnDown_L1_L2_type = 2;
int btnDown_L1_L2_MD_func = 0;
int btnDown_L1_L2_cust_MP3_num = 204;

int btnLeft_L1_L2_type = 2;
int btnLeft_L1_L2_MD_func = 0;
int btnLeft_L1_L2_cust_MP3_num = 6;

int btnCross_L1_L2_type = 2;
int btnCross_L1_L2_MD_func = 0;
int btnCross_L1_L2_cust_MP3_num = 201;

int btnCircle_L1_L2_type = 1;
int btnCircle_L1_L2_MD_func = 30;

int btnCross_type = 1;
int btnCross_MD_func = 40;

int btnCircle_type = 1;
int btnCircle_MD_func = 38;

// Foot Trigger
int FTbtnUP_MD_func = 6;
int FTbtnLeft_MD_func = 56;
int FTbtnRight_MD_func = 57;
int FTbtnDown_MD_func = 19;

int FTbtnUP_L2_MD_func = 28;
int FTbtnLeft_L2_MD_func = 33;
int FTbtnRight_L2_MD_func = 30;
int FTbtnDown_L2_MD_func = 29;

int FTbtnUP_CIRCLE_MD_func = 22;
int FTbtnLeft_CIRCLE_MD_func = 23;
int FTbtnRight_CIRCLE_MD_func = 24;
int FTbtnDown_CIRCLE_MD_func = 25;

int FTbtnUP_PS_MD_func = 38;
int FTbtnLeft_PS_MD_func = 40;
int FTbtnRight_PS_MD_func = 41;
int FTbtnDown_PS_MD_func = 39;

int FTbtnUP_L1_MD_func = 34;
int FTbtnLeft_L1_MD_func = 36;
int FTbtnRight_L1_MD_func = 37;
int FTbtnDown_L1_MD_func = 35;

// Custom Panel Support (example for UP — set others to false/0)
bool btnUP_use_DP1 = false; int btnUP_DP1_open_start_delay = 0; int btnUP_DP1_stay_open_time = 5;
bool btnUP_use_DP2 = false; int btnUP_DP2_open_start_delay = 0; int btnUP_DP2_stay_open_time = 0;
bool btnUP_use_DP3 = false; int btnUP_DP3_open_start_delay = 0; int btnUP_DP3_stay_open_time = 0;
bool btnUP_use_DP4 = false; int btnUP_DP4_open_start_delay = 0; int btnUP_DP4_stay_open_time = 0;
bool btnUP_use_DP5 = false; int btnUP_DP5_open_start_delay = 0; int btnUP_DP5_stay_open_time = 0;
bool btnUP_use_DP6 = false; int btnUP_DP6_open_start_delay = 0; int btnUP_DP6_stay_open_time = 0;
bool btnUP_use_DP7 = false; int btnUP_DP7_open_start_delay = 0; int btnUP_DP7_stay_open_time = 0;
bool btnUP_use_DP8 = false; int btnUP_DP8_open_start_delay = 0; int btnUP_DP8_stay_open_time = 0;
bool btnUP_use_DP9 = false; int btnUP_DP9_open_start_delay = 0; int btnUP_DP9_stay_open_time = 0;
bool btnUP_use_DP10 = false; int btnUP_DP10_open_start_delay = 0; int btnUP_DP10_stay_open_time = 0;