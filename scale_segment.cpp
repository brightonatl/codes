/*
  Digital distance scale: Arduino Uno + HC-SR04 + push button
  Press the button to take a reading. It stays on screen until the next press.

  Sensor VCC -> 5V, TRIG -> D9, ECHO -> D10, GND -> GND
  Button: one leg -> D2, diagonally opposite leg -> GND
  Display CLK -> D5, DIO -> D6, VCC -> 5V, GND -> GND
  Library: "TM1637" by Avishay Orpaz
*/
#include <TM1637Display.h>
TM1637Display display(5, 6);             // CLK, DIO
const uint8_t DASHES[4] = {0x40, 0x40, 0x40, 0x40};
const uint8_t ERR[4]    = {0x79, 0x50, 0x50, 0x00};

const byte TRIG = 9, ECHO = 10, BUTTON = 2;
bool wasPressed = false;

// Median of 5 readings in cm, or -1 if nothing is within 2 to 400 cm
float measure() {
  float r[5];
  for (byte i = 0; i < 5; i++) {
    digitalWrite(TRIG, LOW);
    delayMicroseconds(3);
    digitalWrite(TRIG, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG, LOW);
    unsigned long us = pulseIn(ECHO, HIGH, 30000UL);
    float cm = us * 0.0343 / 2;              // speed of sound, there and back
    if (us == 0 || cm < 2 || cm > 400) cm = 9999;
    byte j = i;
    while (j > 0 && r[j - 1] > cm) { r[j] = r[j - 1]; j--; }
    r[j] = cm;
    delay(30);
  }
  return r[2] > 400 ? -1 : r[2];
}

void show(float cm) {
  if (cm < 0) { display.setSegments(ERR); return; }
  display.showNumberDec((int)(cm + 0.5));    // whole centimetres
}

void setup() {
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  pinMode(BUTTON, INPUT_PULLUP);             // pressed = LOW
  display.setBrightness(5);
  display.setSegments(DASHES);
}

void loop() {
  bool pressed = digitalRead(BUTTON) == LOW;
  if (pressed && !wasPressed) show(measure());
  wasPressed = pressed;
  delay(30);                                 // debounce
}
