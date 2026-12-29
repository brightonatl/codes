/*
  Digital distance scale: Arduino Uno + HC-SR04 + push button
  Press the button to take a reading. It stays on screen until the next press.

  Sensor VCC -> 5V, TRIG -> D9, ECHO -> D10, GND -> GND
  Button: one leg -> D2, diagonally opposite leg -> GND
  Serial Monitor (9600 baud). No library needed.
*/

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
  if (cm < 0) { Serial.println("Out of range"); return; }
  Serial.print("Distance: ");
  Serial.print(cm, 1);
  Serial.println(" cm");
}

void setup() {
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  pinMode(BUTTON, INPUT_PULLUP);             // pressed = LOW
  Serial.begin(9600);
  Serial.println("Press button to measure");
}

void loop() {
  bool pressed = digitalRead(BUTTON) == LOW;
  if (pressed && !wasPressed) show(measure());
  wasPressed = pressed;
  delay(30);                                 // debounce
}
