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

/// @brief Holds the next test key and turns on the board status LED.
void handleButtonPressed() {
  heldKey = nextKey;
  // Keyboard.press() persists in subsequent HID reports until the matching
  // release call, so retain heldKey for a guaranteed release path.
  Keyboard.press(heldKey);
  digitalWrite(kStatusLedPin, HIGH);
}

/// @brief Releases the active key and selects the next A/D test direction.
void handleButtonReleased() {
  if (heldKey != 0) {
    Keyboard.release(heldKey);
    heldKey = 0;
  }

  digitalWrite(kStatusLedPin, LOW);
  nextKey = (nextKey == 'a') ? 'd' : 'a';
}

/// @brief Debounces the active-high K1 input and dispatches stable transitions.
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

/// @brief Configures K1, the status LED, and composite USB HID interfaces.
void setup() {
  // K1 connects PC13 to 3.3 V when pressed, so it is active-high.
  pinMode(kUserButtonPin, INPUT_PULLDOWN);
  pinMode(kStatusLedPin, OUTPUT);
  digitalWrite(kStatusLedPin, LOW);

  // The STM32duino HID configuration exposes both interfaces over one USB
  // connection. Mouse movement will be added when motion input is available.
  Keyboard.begin();
  Mouse.begin();
  // Clear any report state retained across a rapid firmware reset before the
  // main loop begins processing physical input.
  Keyboard.releaseAll();

  rawButtonPressed = digitalRead(kUserButtonPin) == HIGH;
  rawButtonChangedAtMs = millis();
}

/// @brief Polls the debounced onboard HID test button.
void loop() {
  updateUserButton();
}
