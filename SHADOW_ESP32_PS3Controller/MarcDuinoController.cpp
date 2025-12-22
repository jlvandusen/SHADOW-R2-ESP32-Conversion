#include "MarcDuinoController.h"
#include "Config.h"

// Define the two serial instances - adjust pins as needed for your ESP32 board
HardwareSerial DomeSerial(1);   // UART1 - e.g., RX=GPIO16, TX=GPIO17
HardwareSerial BodySerial(2);   // UART2 - e.g., RX=GPIO18, TX=GPIO19

MarcDuinoController::MarcDuinoController(bool isBody) : _isBody(isBody) {
  _serial = isBody ? &BodySerial : &DomeSerial;
}

void MarcDuinoController::init() {
  // You can remap pins here if needed
  if (!_isBody) {
    DomeSerial.begin(marcDuinoBaudRate, SERIAL_8N1, 16, 17);  // Example: RX=16, TX=17
  } else {
    BodySerial.begin(marcDuinoBaudRate, SERIAL_8N1, 18, 19);   // Example: RX=18, TX=19
  }
}

void MarcDuinoController::sendRaw(const String& cmd) {
  _serial->print(cmd + "\r");
}

void MarcDuinoController::sendSound(int bank) {
  String cmd;
  int soundNum = random(1, 27);  // Adjust range to your sound banks
  switch (bank) {
    case 1: cmd = "$1" + String(soundNum); break;   // Excited
    case 2: cmd = "$2" + String(soundNum); break;   // Happy
    case 3: cmd = "$3" + String(soundNum); break;   // Sad/leia
    default: cmd = "$2" + String(soundNum); break;
  }
  sendRaw(cmd);
}

void MarcDuinoController::sendPanelCommand(int panelNum, bool open) {
  String cmd = open ? ":OP" : ":CL";
  if (panelNum < 10) cmd += "0";
  cmd += String(panelNum + 1);  // Panels are 01-10
  sendRaw(cmd);
}

void MarcDuinoController::buttonPush(int type, int func, int mp3, int ld, int panel,
                                     bool dp1, int dp1_delay, int dp1_time,
                                     bool dp2, int dp2_delay, int dp2_time,
                                     bool dp3, int dp3_delay, int dp3_time,
                                     bool dp4, int dp4_delay, int dp4_time,
                                     bool dp5, int dp5_delay, int dp5_time,
                                     bool dp6, int dp6_delay, int dp6_time,
                                     bool dp7, int dp7_delay, int dp7_time,
                                     bool dp8, int dp8_delay, int dp8_time,
                                     bool dp9, int dp9_delay, int dp9_time,
                                     bool dp10, int dp10_delay, int dp10_time) {
  // Standard MarcDuino command
  if (type == 1) {
    String cmd = ":";
    if (func < 10) cmd += "0";
    cmd += String(func);
    sendRaw(cmd);
  }

  // Custom: MP3 + Light + Panel sequence
  if (type == 2) {
    if (mp3 > 0) {
      String cmd = "$" + String(mp3);
      sendRaw(cmd);
    }

    // Start custom panel routine if panel == 9 (common SHADOW trigger)
    if (panel == 9) {
      runningCustRoutine = true;

      bool dps[10] = {dp1, dp2, dp3, dp4, dp5, dp6, dp7, dp8, dp9, dp10};
      int delays[10] = {dp1_delay, dp2_delay, dp3_delay, dp4_delay, dp5_delay,
                        dp6_delay, dp7_delay, dp8_delay, dp9_delay, dp10_delay};
      int times[10] = {dp1_time, dp2_time, dp3_time, dp4_time, dp5_time,
                       dp6_time, dp7_time, dp8_time, dp9_time, dp10_time};

      for (int i = 0; i < 10; i++) {
        if (dps[i]) {
          dp[i].active = true;
          dp[i].openDelay = delays[i] * 1000;     // seconds → ms
          dp[i].stayOpenTime = times[i] * 1000;
          dp[i].startTime = millis();
          dp[i].isOpen = false;
        }
      }
    }
  }
}

void MarcDuinoController::runCustomSequences() {
  if (!runningCustRoutine) return;

  bool allDone = true;

  for (int i = 0; i < 10; i++) {
    if (!dp[i].active) continue;

    unsigned long elapsed = millis() - dp[i].startTime;

    if (!dp[i].isOpen && elapsed >= dp[i].openDelay) {
      sendPanelCommand(i + 1, true);
      dp[i].isOpen = true;
      dp[i].startTime = millis();  // reset for close timing
    }

    if (dp[i].isOpen && elapsed >= dp[i].stayOpenTime) {
      sendPanelCommand(i + 1, false);
      dp[i].active = false;
    }

    if (dp[i].active) allDone = false;
  }

  if (allDone) runningCustRoutine = false;
}