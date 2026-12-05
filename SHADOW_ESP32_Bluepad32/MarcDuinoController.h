#ifndef MARCDUINOCONTROLLER_H
#define MARCDUINOCONTROLLER_H

#include <Arduino.h>
#include <HardwareSerial.h>

class MarcDuinoController {
public:
  // Constructor: false = Dome board, true = Body board
  MarcDuinoController(bool isBody = false);

  void init();
  void sendRaw(const String& cmd);
  void sendSound(int bank);  // Helper for happy/sad/excited sounds

  // Full buttonPush with support for custom panel sequences (10 panels)
  void buttonPush(int type, int func,
                  int mp3 = 0, int ld = 0, int panel = 0,
                  bool dp1 = false, int dp1_delay = 0, int dp1_time = 0,
                  bool dp2 = false, int dp2_delay = 0, int dp2_time = 0,
                  bool dp3 = false, int dp3_delay = 0, int dp3_time = 0,
                  bool dp4 = false, int dp4_delay = 0, int dp4_time = 0,
                  bool dp5 = false, int dp5_delay = 0, int dp5_time = 0,
                  bool dp6 = false, int dp6_delay = 0, int dp6_time = 0,
                  bool dp7 = false, int dp7_delay = 0, int dp7_time = 0,
                  bool dp8 = false, int dp8_delay = 0, int dp8_time = 0,
                  bool dp9 = false, int dp9_delay = 0, int dp9_time = 0,
                  bool dp10 = false, int dp10_delay = 0, int dp10_time = 0);

  void runCustomSequences();  // Call every loop - handles timed panel opens/closes

private:
  Print* _serial;   // dome: UART1, body: TX-only software serial (see Config.h pin map)
  bool _isBody;

  // Panel state tracking for custom sequences
  struct PanelState {
    bool active = false;
    unsigned long startTime = 0;
    int stayOpenTime = 0;
    int openDelay = 0;
    bool isOpen = false;
  };

  PanelState dp[10];  // dp[0] = DP1, dp[9] = DP10
  bool runningCustRoutine = false;

  void sendPanelCommand(int panelNum, bool open);
};

#endif