#ifndef DRIVECONTROLLER_H
#define DRIVECONTROLLER_H

#include <Arduino.h>
#include <Sabertooth.h>

class DriveController {
public:
  DriveController();  // Default constructor - objects will be initialized in init()
  void init();
  void update();

  void setFootTarget(int speed, int turn);
  void setDomeTarget(int speed);
  void stopAll();

private:
  Sabertooth ST;      // Foot drive
  Sabertooth Syren;   // Dome rotation

  int currentFootSpeed = 0;
  int currentFootTurn = 0;
  int currentDomeSpeed = 0;

  int targetFootSpeed = 0;
  int targetFootTurn = 0;
  int targetDomeSpeed = 0;

  unsigned long lastSoundTime = 0;

  void playDriveSound(int absSpeed);
};

#endif