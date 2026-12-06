#ifndef PS3CONTROLLER_H
#define PS3CONTROLLER_H

#include <Arduino.h>
#include <PS3BT.h>  // Always include for PS3BT mode

#include "DriveController.h"
#include "MarcDuinoController.h"

class PS3Controller {
public:
  PS3Controller();
  void init();
  void task();

  PS3BT* _ps3 = nullptr;  // Public so .ino can assign it

private:
  bool wasConnected = false;

  void handleJoysticks();
  void handleButtons();

};

#endif