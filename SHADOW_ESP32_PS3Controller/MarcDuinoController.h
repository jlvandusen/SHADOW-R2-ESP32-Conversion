#ifndef MARCDUINOCONTROLLER_H
#define MARCDUINOCONTROLLER_H

#include <Arduino.h>
#include <HardwareSerial.h>

// One MarcDuino board (dome or body). Buttons reach it through the button map (Settings.h, buttonMapDispatch).
class MarcDuinoController {
public:
  // Constructor: false = Dome board, true = Body board
  MarcDuinoController(bool isBody = false);

  void init();
  bool ready() const { return _ready; }

  void sendRaw(const String& cmd);   // cmd + "\r"; dropped if init() was not called (e.g. no body board)
  void sendSound(int bank);          // random sound from bank 1 excited, 2 happy, 3 sad (drive sounds)
  void sendFunction(int func);       // ":NN"  MarcDuino function (classic SHADOW button type 1)
  void sendSoundFile(int mp3);       // "$N"   sound, nothing if mp3 <= 0 (classic SHADOW button type 2)

  // Timed panel sequence: "panel:delay_s:open_s" items separated by commas, panel 1..10.
  // Each panel opens (":OPnn") after its delay and closes (":CLnn") after its open time.
  void startPanelSequence(const char* spec);

  void runCustomSequences();  // Call every loop - handles timed panel opens/closes

private:
  Print* _serial;   // dome: UART1, body: TX-only software serial (see Config.h pin map)
  bool _isBody;
  bool _ready = false;

  struct PanelState {
    bool active = false;
    bool isOpen = false;
    unsigned long startTime = 0;   // sequence start, then the moment it opened
    unsigned long openDelay = 0;   // ms
    unsigned long stayOpenTime = 0;
  };

  PanelState dp[10];  // dp[0] = panel 1, dp[9] = panel 10
  bool runningCustRoutine = false;

  void sendPanelCommand(int panelNum, bool open);   // panelNum 1..10
};

#endif
