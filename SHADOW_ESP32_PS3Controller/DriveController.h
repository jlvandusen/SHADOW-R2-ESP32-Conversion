#ifndef DRIVECONTROLLER_H
#define DRIVECONTROLLER_H

// Foot and dome drive. The hardware is chosen in Config.h (FOOT_DRIVE_* and DOME_DRIVE_*):
//   Sabertooth (+ SyRen on the same packetized-serial line), ZLTECH ZLAC8015D hub motors over RS485 Modbus,
//   or a hoverboard board with the EFeru FOC firmware. Inputs are always speed/turn in -127..127.

#include <Arduino.h>
#include "Config.h"

class DriveController {
public:
  DriveController();
  void init();
  void update();   // call every loop; motor commands go out every motorSerialLatency ms

  void setFootTarget(int speed, int turn);
  void setDomeTarget(int speed);
  void stopAll();  // ramp to zero now (controller connect / disconnect)

  const char* footDriveName() const;

private:
  int currentFootSpeed = 0;
  int currentFootTurn = 0;
  int currentDomeSpeed = 0;

  int targetFootSpeed = 0;
  int targetFootTurn = 0;
  int targetDomeSpeed = 0;

  unsigned long lastMotorUpdate = 0;
  unsigned long lastSoundTime = 0;

  void footInit();
  void footSend(int speed, int turn, bool inDeadband);
  void footStop();
  void footService();
  void domeInit();
  void domeSend(int speed);
  void domeStop();

  void playDriveSound(int absSpeed);
};

#endif
