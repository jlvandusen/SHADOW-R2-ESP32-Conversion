#include "PS3Controller.h"
#include "Config.h"

extern DriveController driveController;
extern MarcDuinoController domeMarcDuino;
extern MarcDuinoController bodyMarcDuino;

PS3Controller::PS3Controller() {}

void PS3Controller::init() {
  // No special init needed for PS3BT
}

void PS3Controller::task() {
  bool currentlyConnected = false;

  if (_ps3 && (_ps3->PS3NavigationConnected || _ps3->PS3Connected)) {
    currentlyConnected = true;
  }

  if (currentlyConnected && !wasConnected) {
#ifdef SHADOW_DEBUG
    Serial.println(F("PS3 Controller Connected"));
#endif
    wasConnected = true;
    driveController.stopAll();
  } else if (!currentlyConnected && wasConnected) {
#ifdef SHADOW_DEBUG
    Serial.println(F("PS3 Controller Disconnected"));
#endif
    wasConnected = false;
    driveController.stopAll();
  }

  if (currentlyConnected) {
    handleJoysticks();
    handleButtons();
  }
}

void PS3Controller::handleJoysticks() {
  int footY = _ps3->getAnalogHat(LeftHatY);
  int footX = _ps3->getAnalogHat(LeftHatX);
  int domeX = _ps3->getAnalogHat(RightHatX);

  int footSpeed = 0;
  int footTurn = 0;

  if (abs(footY - 128) > joystickFootDeadZoneRange) {
    if (_ps3->getButtonPress(L2)) {
      footSpeed = map(footY, 0, 255, -drivespeed2, drivespeed2);
    } else {
      footSpeed = map(footY, 0, 255, -drivespeed1, drivespeed1);
    }
  }

  if (abs(footX - 128) > joystickFootDeadZoneRange) {
    footTurn = map(footX, 0, 255, -turnspeed, turnspeed) * invertTurnDirection;
  }

  driveController.setFootTarget(footSpeed, footTurn);

  int domeSpeed = 0;
  if (abs(domeX - 128) > joystickDomeDeadZoneRange) {
    domeSpeed = map(domeX, 0, 255, -domespeed, domespeed);
  }
  driveController.setDomeTarget(domeSpeed);
}

void PS3Controller::handleButtons() {
  btnUpClick = btnDownClick = btnLeftClick = btnRightClick = false;
  btnCircleClick = btnCrossClick = btnPSClick = false;

  btnUp     = _ps3->getButtonPress(UP);
  btnDown   = _ps3->getButtonPress(DOWN);
  btnLeft   = _ps3->getButtonPress(LEFT);
  btnRight  = _ps3->getButtonPress(RIGHT);
  btnCircle = _ps3->getButtonPress(CIRCLE);
  btnCross  = _ps3->getButtonPress(CROSS);
  btnL1     = _ps3->getButtonPress(L1);
  btnL2     = _ps3->getButtonPress(L2);
  btnPS     = _ps3->getButtonPress(PS);

  btnUpClick     = _ps3->getButtonClick(UP);
  btnDownClick   = _ps3->getButtonClick(DOWN);
  btnLeftClick   = _ps3->getButtonClick(LEFT);
  btnRightClick  = _ps3->getButtonClick(RIGHT);
  btnCircleClick = _ps3->getButtonClick(CIRCLE);
  btnCrossClick  = _ps3->getButtonClick(CROSS);
  btnPSClick     = _ps3->getButtonClick(PS);

  // Full original SHADOW button logic
  if (btnUpClick) {
    domeMarcDuino.buttonPush(btnUP_type, btnUP_MD_func, btnUP_cust_MP3_num, btnUP_cust_LD_type, btnUP_cust_panel,
                             btnUP_use_DP1, btnUP_DP1_open_start_delay, btnUP_DP1_stay_open_time,
                             btnUP_use_DP2, btnUP_DP2_open_start_delay, btnUP_DP2_stay_open_time,
                             btnUP_use_DP3, btnUP_DP3_open_start_delay, btnUP_DP3_stay_open_time,
                             btnUP_use_DP4, btnUP_DP4_open_start_delay, btnUP_DP4_stay_open_time,
                             btnUP_use_DP5, btnUP_DP5_open_start_delay, btnUP_DP5_stay_open_time,
                             btnUP_use_DP6, btnUP_DP6_open_start_delay, btnUP_DP6_stay_open_time,
                             btnUP_use_DP7, btnUP_DP7_open_start_delay, btnUP_DP7_stay_open_time,
                             btnUP_use_DP8, btnUP_DP8_open_start_delay, btnUP_DP8_stay_open_time,
                             btnUP_use_DP9, btnUP_DP9_open_start_delay, btnUP_DP9_stay_open_time,
                             btnUP_use_DP10, btnUP_DP10_open_start_delay, btnUP_DP10_stay_open_time);
  }

  if (btnLeftClick) domeMarcDuino.buttonPush(btnLeft_type, btnLeft_MD_func);
  if (btnRightClick) domeMarcDuino.buttonPush(btnRight_type, btnRight_MD_func, btnRight_cust_MP3_num);
  if (btnDownClick) domeMarcDuino.buttonPush(btnDown_type, btnDown_MD_func);

  if (btnL2) {
    if (btnUpClick) domeMarcDuino.buttonPush(btnUP_L2_type, btnUP_L2_MD_func, btnUP_L2_cust_MP3_num);
    if (btnLeftClick) domeMarcDuino.buttonPush(btnLeft_L2_type, btnLeft_L2_MD_func);
    if (btnRightClick) domeMarcDuino.buttonPush(btnRight_L2_type, btnRight_L2_MD_func);
    if (btnDownClick) domeMarcDuino.buttonPush(btnDown_L2_type, btnDown_L2_MD_func, btnDown_L2_cust_MP3_num);
  }

  if (btnCircle) {
    if (btnUpClick) domeMarcDuino.buttonPush(btnUP_CIRCLE_type, btnUP_CIRCLE_MD_func);
    if (btnLeftClick) domeMarcDuino.buttonPush(btnLeft_CIRCLE_type, btnLeft_CIRCLE_MD_func);
    if (btnRightClick) domeMarcDuino.buttonPush(btnRight_CIRCLE_type, btnRight_CIRCLE_MD_func);
    if (btnDownClick) domeMarcDuino.buttonPush(btnDown_CIRCLE_type, btnDown_CIRCLE_MD_func);
  }

  if (btnPSClick) {
    if (btnUp) domeMarcDuino.buttonPush(btnUP_PS_type, btnUP_PS_MD_func, btnUP_PS_cust_MP3_num);
    if (btnLeft) domeMarcDuino.buttonPush(btnLeft_PS_type, btnLeft_PS_MD_func, btnLeft_PS_cust_MP3_num);
    if (btnRight) domeMarcDuino.buttonPush(btnRight_PS_type, btnRight_PS_MD_func, btnRight_PS_cust_MP3_num);
    if (btnDown) domeMarcDuino.buttonPush(btnDown_PS_type, btnDown_PS_MD_func, btnDown_PS_cust_MP3_num);
  }

  if (btnL1) {
    if (btnUpClick) domeMarcDuino.buttonPush(btnUP_L1_type, btnUP_L1_MD_func);
    if (btnLeftClick) domeMarcDuino.buttonPush(btnLeft_L1_type, btnLeft_L1_MD_func, btnLeft_L1_cust_MP3_num);
    if (btnRightClick) domeMarcDuino.buttonPush(btnRight_L1_type, btnRight_L1_MD_func, btnRight_L1_cust_MP3_num);
    if (btnDownClick) domeMarcDuino.buttonPush(btnDown_L1_type, btnDown_L1_MD_func, btnDown_L1_cust_MP3_num);
  }

  if (btnCrossClick) {
    if (btnL1) {
      domeMarcDuino.buttonPush(btnCross_L1_type, btnCross_L1_MD_func);
    } else {
      bodyMarcDuino.buttonPush(btnCross_type, btnCross_MD_func);
    }
  }

  if (btnCircleClick) {
    if (btnL1) {
      domeMarcDuino.buttonPush(btnCircle_L1_type, btnCircle_L1_MD_func);
    } else if (btnL2) {
      domeMarcDuino.buttonPush(btnCircle_L2_type, btnCircle_L2_MD_func);
    } else {
      bodyMarcDuino.buttonPush(btnCircle_type, btnCircle_MD_func);
    }
  }

  if (btnL1 && btnL2) {
    if (btnUpClick) domeMarcDuino.buttonPush(btnUP_L1_L2_type, btnUP_L1_L2_MD_func, btnUP_L1_L2_cust_MP3_num);
    if (btnRightClick) domeMarcDuino.buttonPush(btnRight_L1_L2_type, btnRight_L1_L2_MD_func, btnRight_L1_L2_cust_MP3_num);
    if (btnDownClick) domeMarcDuino.buttonPush(btnDown_L1_L2_type, btnDown_L1_L2_MD_func, btnDown_L1_L2_cust_MP3_num);
    if (btnLeftClick) domeMarcDuino.buttonPush(btnLeft_L1_L2_type, btnLeft_L1_L2_MD_func, btnLeft_L1_L2_cust_MP3_num);
    if (btnCrossClick) domeMarcDuino.buttonPush(btnCross_L1_L2_type, btnCross_L1_L2_MD_func, btnCross_L1_L2_cust_MP3_num);
    if (btnCircleClick) bodyMarcDuino.buttonPush(btnCircle_L1_L2_type, btnCircle_L1_L2_MD_func);
  }
}