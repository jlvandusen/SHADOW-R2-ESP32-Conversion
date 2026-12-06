#include "DriveController.h"
#include "MarcDuinoController.h"

#include <Sabertooth.h>
#include <SoftwareSerial.h>
#include "src/ZlacDrive/ZlacDrive.h"

extern MarcDuinoController domeMarcDuino;

// ---------------------------------------------------------------- hardware objects
// All backends are built in; init() creates the ones settings.footDrive / domeDrive ask for.
HardwareSerial MotorSerial(MOTOR_UART_NUM);
EspSoftwareSerial::UART SyrenSerial;     // SyRen TX-only port, used when the motor port belongs to ZLAC / hoverboard

static Sabertooth* ST = nullptr;         // foot Sabertooth (motor port)
static Sabertooth* Syren = nullptr;      // dome SyRen (motor port, or SyrenSerial)
static ZlacDrive* Zlac = nullptr;
static bool zlacReady = false;
static unsigned long zlacLastTry = 0, zlacLastStatus = 0;

// EFeru hoverboard-firmware-hack-FOC, USART control: 0xABCD, steer, speed, XOR checksum, little-endian
struct __attribute__((packed)) HoverCommand { uint16_t start; int16_t steer; int16_t speed; uint16_t checksum; };
static void hoverSend(int16_t steer, int16_t speed) {
  HoverCommand c;
  c.start = 0xABCD;
  c.steer = steer;
  c.speed = speed;
  c.checksum = (uint16_t)(c.start ^ (uint16_t)c.steer ^ (uint16_t)c.speed);
  MotorSerial.write((const uint8_t*)&c, sizeof(c));
}

// ---------------------------------------------------------------- controller
DriveController::DriveController() {}

const char* DriveController::footDriveName() const {
  switch (_foot) {
    case FOOT_SABERTOOTH: return "Sabertooth";
    case FOOT_ZLAC8015D:  return "ZLAC8015D";
    case FOOT_HOVERBOARD: return "Hoverboard FOC";
    default:              return "none";
  }
}

const char* DriveController::domeDriveName() const { return _dome == DOME_SYREN ? "SyRen" : "none"; }

void DriveController::init() {
  _foot = settings.footDrive < FOOT_TYPE_COUNT ? settings.footDrive : FOOT_NONE;
  _dome = settings.domeDrive < DOME_TYPE_COUNT ? settings.domeDrive : DOME_NONE;
  // SyRen shares the packetized-serial line with the Sabertooth (or has it to itself); when the motor port is
  // taken by the ZLAC8015D / hoverboard it gets a TX-only software serial on SYREN_SOFT_TX_PIN.
  _syrenOnMotorPort = (_foot == FOOT_SABERTOOTH || _foot == FOOT_NONE);

  if (_foot == FOOT_HOVERBOARD) {
    MotorSerial.begin(motorBusBaudRate, SERIAL_8N1, MOTOR_RX_PIN, MOTOR_TX_PIN);
  } else if (_foot == FOOT_SABERTOOTH || (_foot == FOOT_NONE && _dome == DOME_SYREN)) {
    MotorSerial.begin(motorControllerBaudRate, SERIAL_8N1, MOTOR_RX_PIN, MOTOR_TX_PIN);
  }
  // (the ZLAC driver begins the port itself)

  if (_foot == FOOT_SABERTOOTH) ST = new Sabertooth(settings.sabertoothAddr, MotorSerial);
  if (_foot == FOOT_ZLAC8015D) Zlac = new ZlacDrive(MotorSerial, settings.zlacNodeId, RS485_DE_PIN);
  if (_dome == DOME_SYREN)
    Syren = new Sabertooth(settings.syrenAddr, _syrenOnMotorPort ? (SabertoothStream&)MotorSerial
                                                                 : (SabertoothStream&)SyrenSerial);
  footInit();
  domeInit();
#ifdef SHADOW_DEBUG
  Serial.printf("Foot drive: %s, dome drive: %s\n", footDriveName(), domeDriveName());
#endif
}

void DriveController::setFootTarget(int speed, int turn) {
  if (holding()) return;
  targetFootSpeed = constrain(speed, -127, 127);
  targetFootTurn = constrain(turn, -127, 127);
}

void DriveController::setDomeTarget(int speed) {
  if (holding()) return;
  targetDomeSpeed = constrain(speed, -127, 127);
}

void DriveController::holdStopped(unsigned long ms) {
  stopAll();
  _holdActive = true;
  _holdUntil = millis() + ms;
}

bool DriveController::holding() const {
  return _holdActive && (long)(_holdUntil - millis()) > 0;
}

void DriveController::applySettings() {
  if (_foot == FOOT_ZLAC8015D && Zlac) {
    Zlac->setInvert(zlacInvertLeft, zlacInvertRight);
    Zlac->setMaxRpm(zlacMaxRpm);
    // ramps and watchdog live in the driver: write them again (also re-enables at zero speed)
    zlacReady = Zlac->start(zlacAccelMs, zlacDecelMs, zlacWatchdogMs);
    zlacLastTry = millis();
  }
  // Sabertooth, SyRen and hoverboard settings are read on every update.
}

void DriveController::update() {
  footService();
  if (millis() - lastMotorUpdate < motorSerialLatency) return;
  lastMotorUpdate = millis();

  if (_holdActive) {
    if (holding()) {
      targetFootSpeed = targetFootTurn = targetDomeSpeed = 0;
      currentFootSpeed = currentFootTurn = currentDomeSpeed = 0;
    } else {
      _holdActive = false;
    }
  }

  // Foot ramping (one step per motor update, as classic SHADOW)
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

  bool deadband = abs(currentFootSpeed + currentFootTurn) < driveDeadBandRange &&
                  abs(currentFootSpeed - currentFootTurn) < driveDeadBandRange;
  footSend(currentFootSpeed, currentFootTurn, deadband);

  if (abs(currentDomeSpeed) < 5) domeStop();
  else domeSend(currentDomeSpeed);
}

void DriveController::stopAll() {
  footStop();
  domeStop();
  currentFootSpeed = currentFootTurn = currentDomeSpeed = 0;
  targetFootSpeed = targetFootTurn = targetDomeSpeed = 0;
}

// ---------------------------------------------------------------- foot backends
void DriveController::footInit() {
  switch (_foot) {
    case FOOT_SABERTOOTH:
      ST->autobaud();   // one autobaud byte sets every Sabertooth/SyRen on the line
      break;
    case FOOT_ZLAC8015D:
      Zlac->begin(MOTOR_RX_PIN, MOTOR_TX_PIN, motorBusBaudRate);
      Zlac->setInvert(zlacInvertLeft, zlacInvertRight);
      Zlac->setMaxRpm(zlacMaxRpm);
      zlacReady = Zlac->start(zlacAccelMs, zlacDecelMs, zlacWatchdogMs);
      zlacLastTry = millis();
#ifdef SHADOW_DEBUG
      Serial.println(zlacReady ? F("ZLAC8015D ready") : F("ZLAC8015D not answering yet, retrying every second"));
#endif
      break;
    case FOOT_HOVERBOARD:
      hoverSend(0, 0);
      break;
    default:
      break;
  }
}

void DriveController::footSend(int speed, int turn, bool inDeadband) {
  if (_foot == FOOT_ZLAC8015D || _foot == FOOT_HOVERBOARD) {
    // Classic SHADOW sends stick-forward as negative speed (the Sabertooth wiring absorbs it). The new backends
    // take forward = positive and turn-right = positive, so flip both here. Fine-tune with the invert settings.
    speed = -speed;
    turn = -turn;
  }
  switch (_foot) {
    case FOOT_SABERTOOTH:
      if (inDeadband) {
        ST->stop();
      } else {
        ST->motor(1, speed + turn);
        ST->motor(2, speed - turn);
      }
      break;
    case FOOT_ZLAC8015D:
      if (!zlacReady) return;
      // sent every update even at zero: it feeds the driver's comm watchdog and holds the droid still
      if (inDeadband) Zlac->setRpm(0, 0);
      else Zlac->drive(speed, turn, 127);
      break;
    case FOOT_HOVERBOARD: {
      long sp = inDeadband ? 0 : (long)speed * hoverMaxCmd / 127;
      long st = inDeadband ? 0 : (long)turn * hoverMaxCmd / 127;
      hoverSend((int16_t)(hoverInvertSteer ? -st : st), (int16_t)(hoverInvertSpeed ? -sp : sp));
      break;
    }
    default:
      break;
  }
}

void DriveController::footStop() {
  switch (_foot) {
    case FOOT_SABERTOOTH:
      ST->stop();
      break;
    case FOOT_ZLAC8015D:
      if (!zlacReady) return;
      Zlac->clearFaults();   // a (re)connect re-arms the driver after e.g. an under-voltage at power-up
      Zlac->enable();
      Zlac->setRpm(0, 0);    // ramped stop with the driver's decel time
      break;
    case FOOT_HOVERBOARD:
      hoverSend(0, 0);
      break;
    default:
      break;
  }
}

void DriveController::footService() {
  if (_foot != FOOT_ZLAC8015D) return;
  // the driver may boot after the ESP32: keep trying until it answers
  if (!zlacReady && millis() - zlacLastTry > 1000) {
    zlacLastTry = millis();
    zlacReady = Zlac->start(zlacAccelMs, zlacDecelMs, zlacWatchdogMs);
#ifdef SHADOW_DEBUG
    if (zlacReady) Serial.println(F("ZLAC8015D ready"));
#endif
  }
#ifdef SHADOW_DEBUG
  if (zlacReady && millis() - zlacLastStatus > 2000) {
    zlacLastStatus = millis();
    ZlacDrive::Status s;
    if (Zlac->readStatus(s) && (s.faultL || s.faultR))
      Serial.printf("ZLAC fault L 0x%04X (%s) R 0x%04X (%s), bus %.1f V\n", s.faultL, ZlacDrive::faultText(s.faultL),
                    s.faultR, ZlacDrive::faultText(s.faultR), s.busV);
  }
#endif
}

// ---------------------------------------------------------------- dome backend
void DriveController::domeInit() {
  if (_dome == DOME_SYREN && !_syrenOnMotorPort) {
    SyrenSerial.begin(motorControllerBaudRate, SWSERIAL_8N1, -1, SYREN_SOFT_TX_PIN);
    Syren->autobaud();
  }
}

void DriveController::domeSend(int speed) {
  if (Syren) Syren->motor(1, speed);
}

void DriveController::domeStop() {
  if (Syren) Syren->stop();
}

// ---------------------------------------------------------------- sounds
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
