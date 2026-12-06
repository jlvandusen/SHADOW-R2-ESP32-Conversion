#ifndef DRIVECONTROLLER_H
#define DRIVECONTROLLER_H

// Foot and dome drive. Every backend is compiled in; the one used is read from the settings at boot
// (settings.footDrive / settings.domeDrive, defaults from the FOOT_DRIVE_* / DOME_DRIVE_* defines in Config.h):
//   Sabertooth (+ SyRen on the same packetized-serial line), ZLTECH ZLAC8015D hub motors over RS485 Modbus,
//   or a hoverboard board with the EFeru FOC firmware. Inputs are always speed/turn in -127..127.

#include <Arduino.h>
#include "Config.h"

class DriveController {
public:
  DriveController();
  void init();     // reads settings.footDrive / domeDrive once; a change needs a reboot
  void update();   // call every loop; motor commands go out every motorSerialLatency ms

  void setFootTarget(int speed, int turn);
  void setDomeTarget(int speed);
  void stopAll();  // ramp to zero now (controller connect / disconnect)

  // Settings editing: stop everything and ignore stick input for ms, so motor settings never change under way.
  void holdStopped(unsigned long ms);
  bool holding() const;
  // Push changed live settings into the backend (ZLAC invert / max rpm / ramps / watchdog).
  void applySettings();

  uint8_t footType() const { return _foot; }
  uint8_t domeType() const { return _dome; }
  const char* footDriveName() const;
  const char* domeDriveName() const;

private:
  uint8_t _foot = FOOT_NONE;
  uint8_t _dome = DOME_NONE;
  bool _syrenOnMotorPort = false;
  unsigned long _holdUntil = 0;
  bool _holdActive = false;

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
