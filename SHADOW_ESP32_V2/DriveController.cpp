#include "DriveController.h"
#include "MarcDuinoController.h"
#include "Config.h"

extern MarcDuinoController domeMarcDuino;

// Single shared serial for both controllers
HardwareSerial MotorSerial(2);  // Use UART2

DriveController::DriveController()
  : ST(SABERTOOTH_ADDR, MotorSerial),   // Address 128
    Syren(SYREN_ADDR, MotorSerial)      // Address 129
{
  // Objects initialized here
}

void DriveController::init() {
  MotorSerial.begin(motorControllerBaudRate, SERIAL_8N1, 21, 22);  // RX=21, TX=22 — change to your pins

  // Single autobaud call detects and sets for ALL devices on the line
  ST.autobaud();  // Or Syren.autobaud() — one is enough
}

void DriveController::setFootTarget(int speed, int turn) {
  targetFootSpeed = constrain(speed, -127, 127);
  targetFootTurn = constrain(turn, -127, 127);
}

void DriveController::setDomeTarget(int speed) {
  targetDomeSpeed = constrain(speed, -127, 127);
}

void DriveController::update() {
  // Foot ramping
  if (currentFootSpeed != targetFootSpeed) {
    int diff = targetFootSpeed - currentFootSpeed;
    currentFootSpeed += constrain(diff, -ramping, ramping);
    playDriveSound(abs(currentFootSpeed));
  }
  if (currentFootTurn != targetFootTurn) {
    int diff = targetFootTurn - currentFootTurn;
    currentFootTurn += constrain(diff, -ramping, ramping);
  }

  // Dome ramping
  if (currentDomeSpeed != targetDomeSpeed) {
    int diff = targetDomeSpeed - currentDomeSpeed;
    currentDomeSpeed += constrain(diff, -ramping, ramping);
    playDriveSound(abs(currentDomeSpeed));
  }

  // Send commands — mixed drive for feet
  ST.motor(1, currentFootSpeed + currentFootTurn);
  ST.motor(2, currentFootSpeed - currentFootTurn);

  // Single motor for SyRen dome
  Syren.motor(1, currentDomeSpeed);

  // Stop if near zero
  if (abs(currentFootSpeed + currentFootTurn) < driveDeadBandRange &&
      abs(currentFootSpeed - currentFootTurn) < driveDeadBandRange) {
    ST.stop();
  }
  if (abs(currentDomeSpeed) < 5) {
    Syren.stop();
  }
}

void DriveController::playDriveSound(int absSpeed) {
  if (millis() - lastSoundTime < 800) return;

  if (absSpeed < 30) {
    domeMarcDuino.sendSound(3);  // Sad/whistle
  } else if (absSpeed > 90) {
    domeMarcDuino.sendSound(1);  // Excited
  } else {
    domeMarcDuino.sendSound(2);  // Happy
  }
  lastSoundTime = millis();
}

void DriveController::stopAll() {
  ST.stop();
  Syren.stop();
  currentFootSpeed = currentFootTurn = currentDomeSpeed = 0;
  targetFootSpeed = targetFootTurn = targetDomeSpeed = 0;
}