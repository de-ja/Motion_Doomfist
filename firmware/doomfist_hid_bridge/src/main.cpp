#include <Arduino.h>
#include <Keyboard.h>
#include <Mouse.h>

namespace {

constexpr uint32_t kUserButtonPin = PC13;
constexpr uint32_t kStatusLedPin = PE3;
constexpr uint32_t kDebounceMs = 25;

bool rawButtonPressed = false;
bool stableButtonPressed = false;
uint32_t rawButtonChangedAtMs = 0;

char nextKey = 'a';
char heldKey = 0;

void handleButtonPressed() {
  heldKey = nextKey;
  Keyboard.press(heldKey);
  digitalWrite(kStatusLedPin, HIGH);
}

void handleButtonReleased() {
  if (heldKey != 0) {
    Keyboard.release(heldKey);
    heldKey = 0;
  }

  digitalWrite(kStatusLedPin, LOW);
  nextKey = (nextKey == 'a') ? 'd' : 'a';
}

void updateUserButton() {
  const bool buttonPressed = digitalRead(kUserButtonPin) == HIGH;
  const uint32_t nowMs = millis();

  if (buttonPressed != rawButtonPressed) {
    rawButtonPressed = buttonPressed;
    rawButtonChangedAtMs = nowMs;
  }

  if (rawButtonPressed != stableButtonPressed &&
      nowMs - rawButtonChangedAtMs >= kDebounceMs) {
    stableButtonPressed = rawButtonPressed;

    if (stableButtonPressed) {
      handleButtonPressed();
    } else {
      handleButtonReleased();
    }
  }
}

}  // namespace

void setup() {
  // K1 connects PC13 to 3.3 V when pressed, so it is active-high.
  pinMode(kUserButtonPin, INPUT_PULLDOWN);
  pinMode(kStatusLedPin, OUTPUT);
  digitalWrite(kStatusLedPin, LOW);

  // The STM32duino HID configuration exposes both interfaces over one USB
  // connection. Mouse movement will be added when motion input is available.
  Keyboard.begin();
  Mouse.begin();
  Keyboard.releaseAll();

  rawButtonPressed = digitalRead(kUserButtonPin) == HIGH;
  rawButtonChangedAtMs = millis();
}

void loop() {
  updateUserButton();
}
