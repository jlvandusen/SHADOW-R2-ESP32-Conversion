#include "MarcDuinoController.h"
#include "Config.h"

#include <SoftwareSerial.h>

// Dome MarcDuino on a hardware UART; body MarcDuino on a TX-only software serial (it only receives commands).
// The old code put the body board on UART2, which the motor port also uses, and on GPIO18/19, which the
// USB Host Shield's SPI bus uses. Pins live in Config.h.
HardwareSerial DomeSerial(DOME_MD_UART_NUM);
EspSoftwareSerial::UART BodySerial;

MarcDuinoController::MarcDuinoController(bool isBody) : _isBody(isBody) {
  _serial = isBody ? (Print*)&BodySerial : (Print*)&DomeSerial;
}

void MarcDuinoController::init() {
  if (!_isBody) {
    DomeSerial.begin(marcDuinoBaudRate, SERIAL_8N1, DOME_MD_RX_PIN, DOME_MD_TX_PIN);
  } else {
    BodySerial.begin(marcDuinoBaudRate, SWSERIAL_8N1, -1, BODY_MD_TX_PIN);
  }
  _ready = true;
}

void MarcDuinoController::sendRaw(const String& cmd) {
  if (!_ready) return;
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

void MarcDuinoController::sendFunction(int func) {
  String cmd = ":";
  if (func < 10) cmd += "0";
  cmd += String(func);
  sendRaw(cmd);
}

void MarcDuinoController::sendSoundFile(int mp3) {
  if (mp3 > 0) sendRaw("$" + String(mp3));
}

void MarcDuinoController::sendPanelCommand(int panelNum, bool open) {
  char cmd[8];
  snprintf(cmd, sizeof(cmd), "%s%02d", open ? ":OP" : ":CL", panelNum);
  sendRaw(cmd);
}

void MarcDuinoController::startPanelSequence(const char* spec) {
  char buf[48];
  strlcpy(buf, spec, sizeof(buf));
  unsigned long now = millis();
  for (char* tok = strtok(buf, ","); tok; tok = strtok(nullptr, ",")) {
    int p, d, t;
    if (sscanf(tok, "%d:%d:%d", &p, &d, &t) != 3 || p < 1 || p > 10 || d < 0 || t < 0) continue;
    PanelState& s = dp[p - 1];
    s.active = true;
    s.isOpen = false;
    s.startTime = now;
    s.openDelay = (unsigned long)d * 1000UL;
    s.stayOpenTime = (unsigned long)t * 1000UL;
    runningCustRoutine = true;
  }
}

void MarcDuinoController::runCustomSequences() {
  if (!runningCustRoutine) return;

  bool allDone = true;
  unsigned long now = millis();

  for (int i = 0; i < 10; i++) {
    PanelState& s = dp[i];
    if (!s.active) continue;

    if (!s.isOpen && now - s.startTime >= s.openDelay) {
      sendPanelCommand(i + 1, true);
      s.isOpen = true;
      s.startTime = now;   // close timing starts when it opens
    } else if (s.isOpen && now - s.startTime >= s.stayOpenTime) {
      sendPanelCommand(i + 1, false);
      s.active = false;
    }

    if (s.active) allDone = false;
  }

  if (allDone) runningCustRoutine = false;
}
