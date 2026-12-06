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
  // Buttons go through the button -> MarcDuino map (Settings.h; defaults in Config.cpp, edit with "map" in the
  // serial menu). Each button's click flag is read once per pass, as the old per-button code did.
  static const ButtonEnum kButtons[PB_COUNT] = {UP, DOWN, LEFT, RIGHT, CROSS, CIRCLE, L1, L2, PS};
  uint16_t held = 0, clicked = 0;
  for (uint8_t b = 0; b < PB_COUNT; b++) {
    if (_ps3->getButtonPress(kButtons[b])) held |= PBIT(b);
    if (_ps3->getButtonClick(kButtons[b])) clicked |= PBIT(b);
  }
  buttonMapDispatch(clicked, held);
}
