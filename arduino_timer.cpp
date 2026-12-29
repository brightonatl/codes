/*
  Clock + countdown timer: Arduino Uno, TM1637 4-digit display, 4 buttons, active buzzer

  TM1637:  CLK -> D10   DIO -> D11   VCC -> 5V   GND -> GND
  Buttons (each between the pin and GND, no resistor needed):
           MODE -> D2   HR/MIN -> D3   MIN/SEC -> D4   START -> D5
  Buzzer:  + -> D8      - -> GND

  CLOCK (24 hour):  HR/MIN adds an hour, MIN/SEC adds a minute
  TIMER (MM:SS):    HR/MIN adds 1 minute, MIN/SEC adds 10 seconds
                    START = start / pause, hold 1 second = reset
                    Any button stops the alarm

  Library (Arduino IDE > Library Manager): "TM1637" by Avishay Orpaz
  The clock uses millis(), so it drifts a little and restarts at 12:00 after power off.
*/
#include <TM1637Display.h>

const byte CLK_PIN = 10, DIO_PIN = 11, BUZZER = 8;
const byte BTN[4] = {2, 3, 4, 5};            // MODE, HR/MIN, MIN/SEC, START
TM1637Display display(CLK_PIN, DIO_PIN);

bool timerMode = false, running = false, alarmOn = false;
long clockSecs = 12L * 3600;                 // time of day in seconds
long leftMs = 0;                             // timer time left
unsigned long lastTick = 0, lastLoop = 0, alarmStart = 0;

bool stableState[4] = {HIGH, HIGH, HIGH, HIGH};
bool lastRead[4] = {HIGH, HIGH, HIGH, HIGH};
unsigned long changedAt[4], pressedAt[4];
bool ignoreRelease = false;

void addTime(long ms) {
  if (running) return;                       // pause first to add time
  leftMs += ms;
  if (leftMs > 5999000L) leftMs = 5999000L;  // 99:59
}

void press(byte b) {
  if (alarmOn) {                             // any button stops the alarm
    alarmOn = false;
    if (b == 3) ignoreRelease = true;
    return;
  }
  if (b == 0) { timerMode = !timerMode; return; }
  if (timerMode) {
    if (b == 1) addTime(60000L);
    if (b == 2) addTime(10000L);
  } else {
    long h = clockSecs / 3600, m = (clockSecs / 60) % 60;
    if (b == 1) h = (h + 1) % 24;
    if (b == 2) m = (m + 1) % 60;
    if (b == 1 || b == 2) { clockSecs = h * 3600 + m * 60; lastTick = millis(); }
  }
}

void release(byte b, unsigned long held) {
  if (b != 3) return;
  if (ignoreRelease) { ignoreRelease = false; return; }
  if (!timerMode) return;
  if (held >= 1000) { running = false; leftMs = 0; }     // long press = reset
  else if (running) running = false;                     // pause
  else if (leftMs > 0) running = true;                   // start
}

void readButtons(unsigned long now) {
  for (byte i = 0; i < 4; i++) {
    bool r = digitalRead(BTN[i]);
    if (r != lastRead[i]) { lastRead[i] = r; changedAt[i] = now; }
    if (now - changedAt[i] >= 30 && r != stableState[i]) {   // debounce
      stableState[i] = r;
      if (r == LOW) { pressedAt[i] = now; press(i); }
      else release(i, now - pressedAt[i]);
    }
  }
}

void showTime(int left, int right, bool colon) {
  display.showNumberDecEx(left * 100 + right, colon ? 0x40 : 0, true);
}

void updateDisplay(unsigned long now) {
  if (timerMode) {
    long s = (leftMs + 999) / 1000;
    if (alarmOn && ((now - alarmStart) / 250) % 2) display.clear();   // blink
    else showTime(s / 60, s % 60, true);
  } else {
    showTime(clockSecs / 3600, (clockSecs / 60) % 60, (now - lastTick) < 500);
  }
}

void setup() {
  for (byte i = 0; i < 4; i++) pinMode(BTN[i], INPUT_PULLUP);
  pinMode(BUZZER, OUTPUT);
  display.setBrightness(5);
  lastTick = lastLoop = millis();
}

void loop() {
  unsigned long now = millis();

  while (now - lastTick >= 1000) {           // clock keeps running in both modes
    lastTick += 1000;
    clockSecs = (clockSecs + 1) % 86400L;
  }

  if (running) {
    leftMs -= (long)(now - lastLoop);
    if (leftMs <= 0) {
      leftMs = 0;
      running = false;
      alarmOn = true;
      alarmStart = now;
      timerMode = true;                      // show the timer even if clock was open
    }
  }
  lastLoop = now;

  readButtons(now);
  digitalWrite(BUZZER, alarmOn && ((now - alarmStart) / 250) % 2 == 0);
  updateDisplay(now);
}
