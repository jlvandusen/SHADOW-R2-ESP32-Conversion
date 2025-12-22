// BodyMechanics.h
#ifndef BODYMECHANICS_H
#define BODYMECHANICS_H

#include <Adafruit_PWMServoDriver.h>

class BodyMechanics {
public:
    void init();
    void setServo(uint8_t num, int pos);
    void openLeftDoor();
    void closeGripper();
    // etc.

private:
    Adafruit_PWMServoDriver pwm1;
    Adafruit_PWMServoDriver pwm2;
};

#endif