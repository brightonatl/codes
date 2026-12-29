/*
  Clock + countdown timer: Arduino Uno + TM1637 4-digit 7-segment display
  Set everything from the Serial Monitor (9600 baud).

    CLK -> D10    DIO -> D11    VCC -> 5V    GND -> GND

  COMMANDS
    C 10:30      set the clock (24 hour). C 10:30:45 also works
    T 05:00      start a countdown of 5 minutes (MM:SS, up to 99:59)
    P            pause / resume the timer
    S            show the clock

  Library: "TM1637" by Avishay Orpaz (TM1637Display.h)
  No RTC module: the time is lost on power off or reset.
*/
#include <TM1637Display.h>
#include <stdio.h>
#include <ctype.h>

TM1637Display display(10, 11);          // CLK, DIO

long clockSec = 0;                      // seconds since midnight
long timerSec = 0;                      // seconds left
unsigned long clockTick = 0, timerTick = 0, lastChar = 0;
bool timerMode = false, running = false, finished = false;
char line[20];
byte len = 0;

void show() {
  unsigned long now = millis();
  int value;
  bool colon = true;
  if (timerMode) {
    value = (timerSec / 60) * 100 + timerSec % 60;               // MMSS
    if (finished && (now - timerTick) % 1000 >= 500) {           // blink at zero
      display.clear();
      return;
    }
  } else {
    value = (clockSec / 3600) * 100 + (clockSec / 60) % 60;      // HHMM
    colon = now - clockTick < 500;                               // blinking colon
  }
  display.showNumberDecEx(value, colon ? 0x40 : 0, true);
}

void runCommand() {
  char cmd = toupper(line[0]);
  int a = 0, b = 0, c = 0;
  int n = sscanf(line + 1, "%d:%d:%d", &a, &b, &c);

  if (cmd == 'C' && n >= 2 && a >= 0 && a < 24 && b >= 0 && b < 60 && c >= 0 && c < 60) {
    clockSec = a * 3600L + b * 60 + c;
    clockTick = millis();
    timerMode = running = finished = false;
    Serial.println("Clock set");
  } else if (cmd == 'T' && n == 2 && a >= 0 && a < 100 && b >= 0 && b < 60 && a + b > 0) {
    timerSec = a * 60L + b;
    timerTick = millis();
    timerMode = running = true;
    finished = false;
    Serial.println("Timer started");
  } else if (cmd == 'P' && timerMode && !finished) {
    running = !running;
    timerTick = millis();
    Serial.println(running ? "Timer resumed" : "Timer paused");
  } else if (cmd == 'S') {
    timerMode = running = finished = false;
    Serial.println("Showing clock");
  } else {
    Serial.println("Use: C HH:MM  T MM:SS  P  S");
  }
}

void readSerial() {
  while (Serial.available()) {
    char ch = Serial.read();
    lastChar = millis();
    if (ch == '\n' || ch == '\r') {
      if (len) { line[len] = 0; runCommand(); len = 0; }
    } else if (len < sizeof(line) - 1) {
      line[len++] = ch;
    }
  }
  if (len && millis() - lastChar > 100) {    // works with "No line ending" too
    line[len] = 0; runCommand(); len = 0;
  }
}

void setup() {
  Serial.begin(9600);
  display.setBrightness(5);
  Serial.println("Ready. C HH:MM  T MM:SS  P  S");
}

void loop() {
  readSerial();
  unsigned long now = millis();

  while (now - clockTick >= 1000) {          // the clock always keeps running
    clockTick += 1000;
    clockSec = (clockSec + 1) % 86400L;
  }
  while (running && now - timerTick >= 1000) {
    timerTick += 1000;
    if (--timerSec == 0) {
      running = false;
      finished = true;
      Serial.println("Time up!");
    }
  }
  show();
  delay(20);
}
