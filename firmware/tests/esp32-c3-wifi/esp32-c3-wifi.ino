#include <WiFi.h>

const char* id = "your-ssid";          // Wi-Fi network name (SSID)
const char* psw = "your-password";    // Wi-Fi password

/// @brief Connects the ESP32-C3 to the configured infrastructure network.
void setup() {
  Serial.begin(115200);
  // WiFi.begin() starts connection work asynchronously; status polling below
  // waits for the station interface to receive network access.
  WiFi.begin(id, psw);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.println("Connecting...");
  }

  Serial.println("Connected!");
}

/// @brief Keeps the one-shot connectivity test idle after association.
void loop() {
  // Nothing to do after connecting.
}
