// CarrierSelfTest: bench test for the SHADOW ESP32 carrier v1 (tools/pcb/boards.py).
//
// Board: ESP32 Dev Module (esp32:esp32:esp32, core 3.3.x). Serial monitor 115200, any line ending.
// A menu walks through each block of the carrier; every test ends PASS, FAIL or SKIP and the summary (g) lists them.
// Placement maps of every probe point: hardware/assembly/assembly_checklist.html, step "Self-test probe points".
//
// Pins (Config.h of both SHADOW sketches):
//   UART2 motor port    RX GPIO21 (via JP1)  TX GPIO22 -> U3 3A -> R3 -> J3/J13 (5 V)  and -> U4 DI  and -> R5 -> J5.2
//   dome MarcDuino      GPIO26 -> U3 1A -> R1 -> J6.1 / J16.1 (5 V)
//   body MarcDuino      GPIO27 -> U3 2A -> R2 -> J7.1 / J17.1 (5 V)
//   SyRen alone         GPIO25 -> U3 4A -> R4 -> J4.1 / J14.1 (5 V)
//   RS485 DE + /RE      GPIO33 (10k pull-down: receive by default). DE and /RE are tied: no on-chip loopback.
//   JP1                 1-2 = RS485 RO -> GPIO21, 2-3 = J5.3 hoverboard RX via R6 1k -> GPIO21
//   coin LEDs           GPIO2, GPIO4, GPIO32 -> 330R -> J8.1..3, J8.4 GND
//   I2C                 SDA GPIO13, SCL GPIO14 (J10, no pull-ups on the carrier)

#include <Arduino.h>
#include <Wire.h>

static const int PIN_MOTOR_RX = 21;
static const int PIN_MOTOR_TX = 22;
static const int PIN_DOME_TX = 26;
static const int PIN_BODY_TX = 27;
static const int PIN_SYREN_TX = 25;
static const int PIN_RS485_DE = 33;
static const int PIN_COIN[3] = {2, 4, 32};
static const int PIN_SDA = 13;
static const int PIN_SCL = 14;

// T_ prefix: the ESP-IDF headers already define an enum with PASS/FAIL
enum Result { T_NOT_RUN, T_PASS, T_FAIL, T_SKIP };
static const char *RESULT_TXT[] = {"-", "PASS", "FAIL", "SKIP"};

struct Test {
  char key;
  const char *name;
  Result result;
};
static Test tests[] = {
    {'a', "Chip info", T_NOT_RUN},
    {'b', "5 V buffered outputs (U3)", T_NOT_RUN},
    {'c', "Coin LED outputs", T_NOT_RUN},
    {'d', "UART2 loopback (hoverboard path)", T_NOT_RUN},
    {'e', "RS485 driver / DE pin", T_NOT_RUN},
    {'f', "I2C bus scan", T_NOT_RUN},
};
static const int NTESTS = sizeof(tests) / sizeof(tests[0]);

// ------------------------------------------------------------------------------------------ input helpers
static void drainInput() {
  delay(20);
  while (Serial.available()) Serial.read();
}

// Next non-blank character, lower case. Blocks.
static char readKey() {
  for (;;) {
    while (!Serial.available()) delay(5);
    char c = Serial.read();
    if (c == '\r' || c == '\n' || c == ' ' || c == '\t') continue;
    drainInput();
    return tolower(c);
  }
}

// y / n / s(kip). Repeats the question on anything else.
static char askYNS(const char *question) {
  for (;;) {
    Serial.printf("%s [y/n/s] ", question);
    char c = readKey();
    Serial.println(c);
    if (c == 'y' || c == 'n' || c == 's') return c;
  }
}

static bool keyPressed() {
  if (!Serial.available()) return false;
  drainInput();
  return true;
}

static Result fromAnswer(char c) { return c == 'y' ? T_PASS : (c == 'n' ? T_FAIL : T_SKIP); }

static Result combine(Result a, Result b) {
  if (a == T_FAIL || b == T_FAIL) return T_FAIL;
  if (a == T_PASS || b == T_PASS) return T_PASS;
  return T_SKIP;
}

static void setResult(char key, Result r) {
  for (int i = 0; i < NTESTS; i++)
    if (tests[i].key == key) tests[i].result = r;
  Serial.printf("\n==> (%c) %s\n", key, RESULT_TXT[r]);
}

// Park every output this sketch drives: UART released, buffer inputs LOW, DE LOW (receive).
static void allOutputsIdle() {
  Serial2.end();
  const int outs[] = {PIN_DOME_TX, PIN_BODY_TX, PIN_MOTOR_TX, PIN_SYREN_TX, PIN_RS485_DE,
                      PIN_COIN[0], PIN_COIN[1], PIN_COIN[2]};
  for (int p : outs) {
    pinMode(p, OUTPUT);
    digitalWrite(p, LOW);
  }
  pinMode(PIN_MOTOR_RX, INPUT);
}

// ------------------------------------------------------------------------------------------ (a) chip info
static void testChipInfo() {
  Serial.println("\n--- (a) Chip info ---");
  uint64_t mac = ESP.getEfuseMac();
  Serial.printf("Model      %s rev %d, %d core(s) @ %lu MHz\n", ESP.getChipModel(), ESP.getChipRevision(),
                ESP.getChipCores(), (unsigned long)ESP.getCpuFreqMHz());
  Serial.printf("Flash      %lu bytes @ %lu Hz\n", (unsigned long)ESP.getFlashChipSize(),
                (unsigned long)ESP.getFlashChipSpeed());
  Serial.printf("PSRAM      %lu bytes\n", (unsigned long)ESP.getPsramSize());
  Serial.printf("Free heap  %lu bytes\n", (unsigned long)ESP.getFreeHeap());
  Serial.printf("MAC        %02X:%02X:%02X:%02X:%02X:%02X\n", (uint8_t)(mac), (uint8_t)(mac >> 8),
                (uint8_t)(mac >> 16), (uint8_t)(mac >> 24), (uint8_t)(mac >> 32), (uint8_t)(mac >> 40));
  Serial.printf("SDK        %s, Arduino core %d.%d.%d\n", ESP.getSdkVersion(), ESP_ARDUINO_VERSION_MAJOR,
                ESP_ARDUINO_VERSION_MINOR, ESP_ARDUINO_VERSION_PATCH);
  Serial.println("Write the MAC on the board's label if you track boards by number.");
  setResult('a', ESP.getFlashChipSize() >= 4UL * 1024 * 1024 ? T_PASS : T_FAIL);
}

// ------------------------------------------------------------------------------------------ (b) 5 V outputs
struct BufOut {
  int pin;
  const char *where;
};
static const BufOut BUF_OUTS[] = {
    {PIN_DOME_TX, "J6 pin 1 (DOME MD) / J16 pin 1"},
    {PIN_BODY_TX, "J7 pin 1 (BODY MD) / J17 pin 1"},
    {PIN_MOTOR_TX, "J3 pins 1+2 (ST/SYREN S1) / J13 pin 1"},
    {PIN_SYREN_TX, "J4 pin 1 (SYREN) / J14 pin 1"},
};

// Toggle one pin every 1 s until a key is pressed, printing the expected level.
static void slowToggle(int pin, const char *highTxt, const char *lowTxt) {
  bool level = false;
  uint32_t last = 0;
  while (!keyPressed()) {
    if (millis() - last >= 1000) {
      last = millis();
      level = !level;
      digitalWrite(pin, level);
      Serial.printf("  %s\n", level ? highTxt : lowTxt);
    }
    delay(5);
  }
  digitalWrite(pin, LOW);
}

static void testBufferedOutputs() {
  Serial.println("\n--- (b) 5 V buffered outputs, one at a time ---");
  Serial.println("Meter (DC V) black lead on GND (J18 upper screw, or pin 2/3 of the connector),");
  Serial.println("red lead on the pin named below. It should swing 0 V <-> about 5 V every second.");
  Serial.println("All other outputs are held LOW. Press any key to stop toggling, then answer.");
  allOutputsIdle();
  Result r = T_SKIP;
  for (const BufOut &o : BUF_OUTS) {
    Serial.printf("\nGPIO%d -> %s. Press a key to start.\n", o.pin, o.where);
    readKey();
    slowToggle(o.pin, "HIGH: expect 4.8-5.1 V", "LOW : expect 0.0-0.1 V");
    Serial.printf("GPIO%d -> %s", o.pin, o.where);
    r = combine(r, fromAnswer(askYNS(": did it swing 0 <-> 5 V?")));
  }
  setResult('b', r);
}

// ------------------------------------------------------------------------------------------ (c) coin LEDs
static void testCoinLeds() {
  Serial.println("\n--- (c) Coin LED outputs ---");
  Serial.println("Plug the coin LEDs into J8 (pin 1..3 = LED anodes, pin 4 = GND; 330R is on the board),");
  Serial.println("or meter J8 pin N to pin 4: about 3.3 V open circuit, ~1.8-2.2 V with an LED fitted.");
  allOutputsIdle();
  Result r = T_SKIP;
  for (int i = 0; i < 3; i++) {
    Serial.printf("\nCoin LED %d: GPIO%d -> R%d -> J8 pin %d, blinking 1 Hz. Any key to stop.\n", i + 1, PIN_COIN[i],
                  9 + i, i + 1);
    slowToggle(PIN_COIN[i], "on", "off");
    char q[64];
    snprintf(q, sizeof q, "Coin LED %d (J8 pin %d) blinked?", i + 1, i + 1);
    r = combine(r, fromAnswer(askYNS(q)));
  }
  setResult('c', r);
}

// ------------------------------------------------------------------------------------------ (d) UART loopback
static void testUartLoopback() {
  Serial.println("\n--- (d) UART2 loopback through the hoverboard path ---");
  Serial.println("Set up: JP1 shunt on 2-3 (HOV), and a shunt across J15 pins 2-3");
  Serial.println("(or a jumper wire J5 pin 2 'TX' to J5 pin 3 'RX'). TX22 -> R5 -> link -> R6 -> JP1 -> RX21.");
  if (askYNS("Ready?") != 'y') {
    setResult('d', T_SKIP);
    return;
  }
  allOutputsIdle();
  Serial2.begin(115200, SERIAL_8N1, PIN_MOTOR_RX, PIN_MOTOR_TX);
  delay(20);
  while (Serial2.available()) Serial2.read();
  const uint32_t bauds[] = {9600, 115200};
  Result r = T_PASS;
  for (uint32_t baud : bauds) {
    Serial2.updateBaudRate(baud);
    delay(10);
    while (Serial2.available()) Serial2.read();
    int ok = 0, total = 0;
    for (int n = 0; n < 4; n++) {
      char msg[40];
      snprintf(msg, sizeof msg, "SHADOW-%lu-%d-0123456789", (unsigned long)baud, n);
      Serial2.print(msg);
      Serial2.flush();
      char got[48] = {0};
      size_t len = strlen(msg), i = 0;
      uint32_t t0 = millis();
      while (i < len && millis() - t0 < 200) {
        if (Serial2.available()) got[i++] = Serial2.read();
      }
      total++;
      bool match = (i == len) && memcmp(got, msg, len) == 0;
      if (match) ok++;
      Serial.printf("  %6lu baud  sent \"%s\"  got \"%s\"  %s\n", (unsigned long)baud, msg, got, match ? "ok" : "MISMATCH");
    }
    if (ok != total) r = T_FAIL;
  }
  Serial2.end();
  if (r == T_FAIL) {
    Serial.println("Nothing back: check JP1 is on 2-3, the J15/J5 link, R5 and R6, and the DevKit is seated.");
    Serial.println("Garbled: R5/R6 value or a solder bridge on J5/J15.");
  }
  setResult('d', r);
}

// ------------------------------------------------------------------------------------------ (e) RS485
static void testRs485() {
  Serial.println("\n--- (e) RS485: DE pin and driver ---");
  Serial.println("DE and /RE are tied (GPIO33): the transceiver cannot hear itself, so this test uses a meter");
  Serial.println("and, optionally, a USB-RS485 dongle.");
  Serial.println("Part 1, meter only. Disconnect J2/J12. Meter (DC V): red on J2 'A' (right screw), black on 'B'.");
  allOutputsIdle();
  Result r = T_SKIP;

  pinMode(PIN_MOTOR_TX, OUTPUT);
  digitalWrite(PIN_RS485_DE, HIGH);
  digitalWrite(PIN_MOTOR_TX, HIGH);
  Serial.println("\nDE HIGH (driving), DI HIGH: expect A-B = +1.5 to +3.3 V.");
  r = combine(r, fromAnswer(askYNS("A-B positive?")));
  digitalWrite(PIN_MOTOR_TX, LOW);
  Serial.println("DE HIGH (driving), DI LOW: expect A-B = -1.5 to -3.3 V. (J3 also goes to 0 V: normal.)");
  r = combine(r, fromAnswer(askYNS("A-B negative?")));
  digitalWrite(PIN_RS485_DE, LOW);
  digitalWrite(PIN_MOTOR_TX, HIGH);
  Serial.println("DE LOW (receive): driver off. With JP2 on (120R) expect about 0 V; with JP2 off it floats.");
  r = combine(r, fromAnswer(askYNS("A-B near 0 V with JP2 on (or no longer the +/-2 V above)?")));
  digitalWrite(PIN_MOTOR_TX, LOW);

  Serial.println("\nPart 2, optional: USB-RS485 dongle on a PC terminal at 115200 8N1.");
  Serial.println("Wire dongle A to J2 A, B to J2 B, GND to J2 GND. Move JP1 to 1-2 (485).");
  if (askYNS("Run the dongle test?") != 'y') {
    setResult('e', r);
    return;
  }
  Serial2.begin(115200, SERIAL_8N1, PIN_MOTOR_RX, PIN_MOTOR_TX);
  delay(20);
  digitalWrite(PIN_RS485_DE, HIGH);
  delayMicroseconds(50);
  Serial2.print("SHADOW carrier RS485 says hello 0123456789\r\n");
  Serial2.flush();   // waits until the last stop bit has left the UART
  delayMicroseconds(100);
  digitalWrite(PIN_RS485_DE, LOW);
  while (Serial2.available()) Serial2.read();
  r = combine(r, fromAnswer(askYNS("Did the PC terminal show 'SHADOW carrier RS485 says hello 0123456789'?")));

  Serial.println("Now type a line in the PC terminal and press Enter. Listening 15 s (any key here ends early)...");
  uint32_t t0 = millis();
  int count = 0;
  while (millis() - t0 < 15000 && !keyPressed()) {
    while (Serial2.available()) {
      int c = Serial2.read();
      count++;
      if (c == '\r') continue;
      if (c >= 32 || c == '\n') Serial.write((char)c);
      else Serial.printf("<%02X>", c);
    }
    delay(2);
  }
  Serial.printf("\n(%d bytes received)\n", count);
  Serial2.end();
  if (count == 0) Serial.println("Nothing: check JP1 on 1-2, A/B not swapped, U4 (SP3485) and D3 (SM712) soldering.");
  r = combine(r, fromAnswer(askYNS("Did the text you typed appear above, unchanged?")));
  Serial.println("Put JP1 back on 2-3 if you want to rerun (d).");
  setResult('e', r);
}

// ------------------------------------------------------------------------------------------ (f) I2C
static void testI2c() {
  Serial.println("\n--- (f) I2C scan, SDA GPIO13, SCL GPIO14 (J10) ---");
  Serial.println("The carrier has no I2C pull-ups: attach a module that has them (most breakouts do).");
  // a shorted line shows up as LOW with the internal pull-up on
  pinMode(PIN_SDA, INPUT_PULLUP);
  pinMode(PIN_SCL, INPUT_PULLUP);
  delay(5);
  int sda = digitalRead(PIN_SDA), scl = digitalRead(PIN_SCL);
  Serial.printf("Idle levels with pull-ups: SDA %s, SCL %s\n", sda ? "high" : "LOW", scl ? "high" : "LOW");
  if (!sda || !scl) {
    Serial.println("A line is stuck LOW: solder bridge on J10, or a faulty module.");
    setResult('f', T_FAIL);
    return;
  }
  Wire.begin(PIN_SDA, PIN_SCL, 100000);
  int found = 0;
  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.printf("  device at 0x%02X\n", addr);
      found++;
    }
  }
  Wire.end();
  Serial.printf("%d device(s) found.\n", found);
  if (found > 0) {
    setResult('f', T_PASS);
  } else {
    Serial.println("None found. With nothing on J10 that is expected (SKIP); with a module fitted it is a FAIL.");
    setResult('f', fromAnswer(askYNS("Was a module attached? (y = FAIL it, s = SKIP)")) == T_PASS ? T_FAIL : T_SKIP);
  }
}

// ------------------------------------------------------------------------------------------ (g) summary
static void printSummary() {
  Serial.println("\n+-----+----------------------------------+--------+");
  Serial.println("| key | test                             | result |");
  Serial.println("+-----+----------------------------------+--------+");
  int fails = 0, passes = 0;
  for (int i = 0; i < NTESTS; i++) {
    Serial.printf("|  %c  | %-32s | %-6s |\n", tests[i].key, tests[i].name, RESULT_TXT[tests[i].result]);
    if (tests[i].result == T_FAIL) fails++;
    if (tests[i].result == T_PASS) passes++;
  }
  Serial.println("+-----+----------------------------------+--------+");
  Serial.printf("%d PASS, %d FAIL. Board %s.\n", passes, fails,
                fails ? "FAILS: see hardware/assembly/README.md, 'When a test fails'" :
                        (passes == NTESTS ? "is GOOD" : "has untested blocks"));
}

static void runAll() {
  testChipInfo();
  testBufferedOutputs();
  testCoinLeds();
  testUartLoopback();
  testRs485();
  testI2c();
  printSummary();
}

static void printMenu() {
  Serial.println("\n=== SHADOW ESP32 carrier self-test ===");
  for (int i = 0; i < NTESTS; i++)
    Serial.printf("  %c  %-34s [%s]\n", tests[i].key, tests[i].name, RESULT_TXT[tests[i].result]);
  Serial.println("  g  Summary table");
  Serial.println("  r  Run all in order");
  Serial.println("  x  Clear results (next board)");
  Serial.print("Choice: ");
}

void setup() {
  // DE low first so the RS485 transceiver never drives the bus during boot
  pinMode(PIN_RS485_DE, OUTPUT);
  digitalWrite(PIN_RS485_DE, LOW);
  allOutputsIdle();
  Serial.begin(115200);
  delay(300);
  printMenu();
}

void loop() {
  char c = readKey();
  Serial.println(c);
  switch (c) {
    case 'a': testChipInfo(); break;
    case 'b': testBufferedOutputs(); break;
    case 'c': testCoinLeds(); break;
    case 'd': testUartLoopback(); break;
    case 'e': testRs485(); break;
    case 'f': testI2c(); break;
    case 'g': printSummary(); break;
    case 'r': runAll(); break;
    case 'x':
      for (int i = 0; i < NTESTS; i++) tests[i].result = T_NOT_RUN;
      Serial.println("Results cleared.");
      break;
    default: break;
  }
  allOutputsIdle();
  printMenu();
}
