#include "DriveController.h"
#include "MarcDuinoController.h"

extern MarcDuinoController domeMarcDuino;

// ---------------------------------------------------------------- hardware objects
#if defined(FOOT_DRIVE_SABERTOOTH) || defined(DOME_DRIVE_SYREN) || defined(FOOT_DRIVE_ZLAC8015D) || defined(FOOT_DRIVE_HOVERBOARD)
HardwareSerial MotorSerial(MOTOR_UART_NUM);
#endif

#if defined(FOOT_DRIVE_SABERTOOTH) || defined(DOME_DRIVE_SYREN)
  #include <Sabertooth.h>
#endif

#if defined(FOOT_DRIVE_SABERTOOTH)
Sabertooth ST(SABERTOOTH_ADDR, MotorSerial);
#endif

#if defined(DOME_DRIVE_SYREN)
  #if defined(FOOT_DRIVE_SABERTOOTH) || defined(FOOT_DRIVE_NONE)
    // SyRen shares the packetized-serial line with the Sabertooth (or has it to itself)
    #define SYREN_ON_MOTOR_PORT
    Sabertooth Syren(SYREN_ADDR, MotorSerial);
  #else
    // Motor port is taken by the ZLAC8015D / hoverboard: SyRen gets a TX-only software serial
    #include <SoftwareSerial.h>
    EspSoftwareSerial::UART SyrenSerial;
    Sabertooth Syren(SYREN_ADDR, SyrenSerial);
  #endif
#endif

#if defined(FOOT_DRIVE_ZLAC8015D)
  #include "src/ZlacDrive/ZlacDrive.h"
  ZlacDrive Zlac(MotorSerial, 1, RS485_DE_PIN);
  static bool zlacReady = false;
  static unsigned long zlacLastTry = 0, zlacLastStatus = 0;
#endif

#if defined(FOOT_DRIVE_HOVERBOARD)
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
#endif

// ---------------------------------------------------------------- controller
DriveController::DriveController() {}

const char* DriveController::footDriveName() const {
#if defined(FOOT_DRIVE_SABERTOOTH)
  return "Sabertooth";
#elif defined(FOOT_DRIVE_ZLAC8015D)
  return "ZLAC8015D";
#elif defined(FOOT_DRIVE_HOVERBOARD)
  return "Hoverboard FOC";
#else
  return "none";
#endif
}

void DriveController::init() {
#if defined(FOOT_DRIVE_ZLAC8015D) || defined(FOOT_DRIVE_HOVERBOARD)
  // the ZLAC driver begins the port itself; the hoverboard needs it here
  #if defined(FOOT_DRIVE_HOVERBOARD)
  MotorSerial.begin(motorBusBaudRate, SERIAL_8N1, MOTOR_RX_PIN, MOTOR_TX_PIN);
  #endif
#elif defined(FOOT_DRIVE_SABERTOOTH) || defined(DOME_DRIVE_SYREN)
  MotorSerial.begin(motorControllerBaudRate, SERIAL_8N1, MOTOR_RX_PIN, MOTOR_TX_PIN);
#endif
  footInit();
  domeInit();
#ifdef SHADOW_DEBUG
  Serial.printf("Foot drive: %s, dome drive: %s\n", footDriveName(),
  #if defined(DOME_DRIVE_SYREN)
                "SyRen"
  #else
                "none"
  #endif
  );
#endif
}

void DriveController::setFootTarget(int speed, int turn) {
  targetFootSpeed = constrain(speed, -127, 127);
  targetFootTurn = constrain(turn, -127, 127);
}

void DriveController::setDomeTarget(int speed) {
  targetDomeSpeed = constrain(speed, -127, 127);
}

void DriveController::update() {
  footService();
  if (millis() - lastMotorUpdate < motorSerialLatency) return;
  lastMotorUpdate = millis();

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
#if defined(FOOT_DRIVE_SABERTOOTH)
  ST.autobaud();   // one autobaud byte sets every Sabertooth/SyRen on the line
#elif defined(FOOT_DRIVE_ZLAC8015D)
  Zlac.begin(MOTOR_RX_PIN, MOTOR_TX_PIN, motorBusBaudRate);
  Zlac.setInvert(zlacInvertLeft, zlacInvertRight);
  Zlac.setMaxRpm(zlacMaxRpm);
  zlacReady = Zlac.start(zlacAccelMs, zlacDecelMs, zlacWatchdogMs);
  zlacLastTry = millis();
  #ifdef SHADOW_DEBUG
  Serial.println(zlacReady ? F("ZLAC8015D ready") : F("ZLAC8015D not answering yet, retrying every second"));
  #endif
#elif defined(FOOT_DRIVE_HOVERBOARD)
  hoverSend(0, 0);
#endif
}

void DriveController::footSend(int speed, int turn, bool inDeadband) {
#if defined(FOOT_DRIVE_ZLAC8015D) || defined(FOOT_DRIVE_HOVERBOARD)
  // Classic SHADOW sends stick-forward as negative speed (the Sabertooth wiring absorbs it). The new backends
  // take forward = positive and turn-right = positive, so flip both here. Fine-tune with the invert settings.
  speed = -speed;
  turn = -turn;
#endif
#if defined(FOOT_DRIVE_SABERTOOTH)
  if (inDeadband) {
    ST.stop();
  } else {
    ST.motor(1, speed + turn);
    ST.motor(2, speed - turn);
  }
#elif defined(FOOT_DRIVE_ZLAC8015D)
  if (!zlacReady) return;
  // sent every update even at zero: it feeds the driver's comm watchdog and holds the droid still
  if (inDeadband) Zlac.setRpm(0, 0);
  else Zlac.drive(speed, turn, 127);
#elif defined(FOOT_DRIVE_HOVERBOARD)
  long sp = inDeadband ? 0 : (long)speed * hoverMaxCmd / 127;
  long st = inDeadband ? 0 : (long)turn * hoverMaxCmd / 127;
  hoverSend((int16_t)(hoverInvertSteer ? -st : st), (int16_t)(hoverInvertSpeed ? -sp : sp));
#else
  (void)speed; (void)turn; (void)inDeadband;
#endif
}

void DriveController::footStop() {
#if defined(FOOT_DRIVE_SABERTOOTH)
  ST.stop();
#elif defined(FOOT_DRIVE_ZLAC8015D)
  if (!zlacReady) return;
  Zlac.clearFaults();   // a (re)connect re-arms the driver after e.g. an under-voltage at power-up
  Zlac.enable();
  Zlac.setRpm(0, 0);    // ramped stop with the driver's decel time
#elif defined(FOOT_DRIVE_HOVERBOARD)
  hoverSend(0, 0);
#endif
}

void DriveController::footService() {
#if defined(FOOT_DRIVE_ZLAC8015D)
  // the driver may boot after the ESP32: keep trying until it answers
  if (!zlacReady && millis() - zlacLastTry > 1000) {
    zlacLastTry = millis();
    zlacReady = Zlac.start(zlacAccelMs, zlacDecelMs, zlacWatchdogMs);
  #ifdef SHADOW_DEBUG
    if (zlacReady) Serial.println(F("ZLAC8015D ready"));
  #endif
  }
  #ifdef SHADOW_DEBUG
  if (zlacReady && millis() - zlacLastStatus > 2000) {
    zlacLastStatus = millis();
    ZlacDrive::Status s;
    if (Zlac.readStatus(s) && (s.faultL || s.faultR))
      Serial.printf("ZLAC fault L 0x%04X (%s) R 0x%04X (%s), bus %.1f V\n", s.faultL, ZlacDrive::faultText(s.faultL),
                    s.faultR, ZlacDrive::faultText(s.faultR), s.busV);
  }
  #endif
#endif
}

// ---------------------------------------------------------------- dome backend
void DriveController::domeInit() {
#if defined(DOME_DRIVE_SYREN) && !defined(SYREN_ON_MOTOR_PORT)
  SyrenSerial.begin(motorControllerBaudRate, SWSERIAL_8N1, -1, SYREN_SOFT_TX_PIN);
  Syren.autobaud();
#endif
}

void DriveController::domeSend(int speed) {
#if defined(DOME_DRIVE_SYREN)
  Syren.motor(1, speed);
#else
  (void)speed;
#endif
}

void DriveController::domeStop() {
#if defined(DOME_DRIVE_SYREN)
  Syren.stop();
#endif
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
