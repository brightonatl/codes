/*
  4-digit calculator: Arduino Uno + 4x4 keypad + TM1637 4-digit 7-segment display

  KEYPAD (pins left to right, keys facing you)      TM1637 DISPLAY
    R1 -> D9    C1 -> D5                              CLK -> D10
    R2 -> D8    C2 -> D4                              DIO -> D11
    R3 -> D7    C3 -> D3                              VCC -> 5V
    R4 -> D6    C4 -> D2                              GND -> GND

  KEYS:  A = +   B = -   C = x   D = divide   * = clear   # = equals

  Libraries (Arduino IDE > Library Manager):
    "Keypad" by Mark Stanley, Alexander Brevig
    "TM1637" by Avishay Orpaz   (gives TM1637Display.h)

  Whole numbers only. Shows -999 to 9999, anything outside that shows Err.
*/
#include <Keypad.h>
#include <TM1637Display.h>

const byte ROWS = 4, COLS = 4;
char keys[ROWS][COLS] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};
byte rowPins[ROWS] = {9, 8, 7, 6};
byte colPins[COLS] = {5, 4, 3, 2};
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

const byte CLK_PIN = 10, DIO_PIN = 11;
TM1637Display display(CLK_PIN, DIO_PIN);

const uint8_t SEG_ERR[4] = {0x79, 0x50, 0x50, 0x00};   // "Err "

long firstNum = 0;     // number before the operator
long current = 0;      // number being typed
char op = 0;           // 'A' 'B' 'C' 'D', 0 = none yet
bool typing = false;   // true while digits are being entered
bool error = false;

void showNumber(long n) {
  if (n > 9999 || n < -999) {
    error = true;
    display.setSegments(SEG_ERR);
  } else {
    display.showNumberDec((int)n);
  }
}

void clearAll() {
  firstNum = 0;
  current = 0;
  op = 0;
  typing = false;
  error = false;
  showNumber(0);
}

// Works out firstNum (op) current and leaves the answer in firstNum
void calculate() {
  if (op == 'A') firstNum = firstNum + current;
  if (op == 'B') firstNum = firstNum - current;
  if (op == 'C') firstNum = firstNum * current;
  if (op == 'D') {
    if (current == 0) {
      error = true;
      display.setSegments(SEG_ERR);
      return;
    }
    firstNum = firstNum / current;
  }
  showNumber(firstNum);
}

void handleKey(char key) {
  if (key == '*') { clearAll(); return; }
  if (error) return;                          // after Err only * works

  if (key >= '0' && key <= '9') {
    if (!typing) { current = 0; typing = true; }
    if (current <= 999) current = current * 10 + (key - '0');   // max 4 digits
    showNumber(current);
    return;
  }

  if (key == '#') {                           // equals
    if (op && typing) {
      calculate();
      op = 0;
      typing = false;
    }
    return;
  }

  // A, B, C or D
  if (typing) {
    if (op) calculate();                      // allows 5 + 3 + 2
    else firstNum = current;
  }
  op = key;
  typing = false;
}

void setup() {
  display.setBrightness(5);
  clearAll();
}

void loop() {
  char key = keypad.getKey();
  if (key) handleKey(key);
}
