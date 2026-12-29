/*
  Reaction timer: Arduino Uno + push button + active buzzer + TM1637 4-digit display

  CLK -> D10    DIO -> D11    VCC -> 5V    GND -> GND
  Buzzer (+) -> D8            Buzzer (-) -> GND
  Button leg -> D2            Diagonally opposite leg -> GND

  Press to start. Wait for the beep, then press as fast as you can.
  The result is in milliseconds. Pressing before the beep shows Err.
  Press again to get ready for the next round.

  Library: "TM1637" by Avishay Orpaz (gives TM1637Display.h)
*/
#include <TM1637Display.h>

const byte CLK_PIN = 10, DIO_PIN = 11, BUTTON_PIN = 2, BUZZER_PIN = 8;
const unsigned long BEEP_MS = 150;
TM1637Display display(CLK_PIN, DIO_PIN);

const uint8_t SEG_DASH[4] = {0x40, 0x40, 0x40, 0x40};   // ----
const uint8_t SEG_ERR[4]  = {0x79, 0x50, 0x50, 0x00};   // Err

enum State { READY, WAITING, TIMING, RESULT };
State state = READY;

volatile bool pressed = false;
volatile unsigned long pressedAt = 0;
unsigned long goAt = 0, startAt = 0, shownAt = 0;

void onPress() {                       // interrupt: notes the exact time of the press
  if (!pressed) { pressedAt = millis(); pressed = true; }
}

void waitForRelease() {                // ignores switch bounce
  delay(50);
  while (digitalRead(BUTTON_PIN) == LOW) delay(1);
  delay(50);
  pressed = false;
}

void getReady() {
  display.setSegments(SEG_DASH);
  state = READY;
}

void finish() {
  digitalWrite(BUZZER_PIN, LOW);
  state = RESULT;
  waitForRelease();
}

void setup() {
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);
  attachInterrupt(digitalPinToInterrupt(BUTTON_PIN), onPress, FALLING);
  display.setBrightness(5);
  getReady();
}

void loop() {
  if (state == READY && pressed) {
    randomSeed(micros());              // your press timing makes each wait different
    display.clear();
    waitForRelease();
    goAt = millis() + random(2000, 5001);   // 2 to 5 seconds
    state = WAITING;
  }
  else if (state == WAITING) {
    if (pressed) {                     // too early
      display.setSegments(SEG_ERR);
      finish();
    } else if (millis() >= goAt) {
      startAt = millis();
      shownAt = startAt;
      digitalWrite(BUZZER_PIN, HIGH);
      state = TIMING;
    }
  }
  else if (state == TIMING) {
    unsigned long now = millis();
    if (now - startAt >= BEEP_MS) digitalWrite(BUZZER_PIN, LOW);
    if (pressed) {
      unsigned long t = pressedAt - startAt;
      if (t > 9999) display.setSegments(SEG_ERR);
      else display.showNumberDec((int)t);
      finish();
    } else if (now - startAt > 9999) {
      display.setSegments(SEG_ERR);
      finish();
    } else if (now - shownAt >= 25) {
      shownAt = now;
      display.showNumberDec((int)(now - startAt));
    }
  }
  else if (state == RESULT && pressed) {
    getReady();
    waitForRelease();
  }
}
