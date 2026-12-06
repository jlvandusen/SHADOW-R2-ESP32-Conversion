#ifndef SETTINGSMENU_H
#define SETTINGSMENU_H

// Serial settings menu on the USB serial port (115200). Non-blocking: call settingsMenuTask() every loop.
// Type "help" for the commands; docs/SETTINGS.md lists every setting.

void settingsMenuBegin();   // after Serial.begin() and settingsBegin()
void settingsMenuTask();

#endif
