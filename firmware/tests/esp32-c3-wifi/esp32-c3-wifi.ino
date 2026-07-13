#include <WiFi.h>

const char* id = "your-ssid";          // Wi-Fi network name (SSID)
const char* psw = "your-password";    // Wi-Fi password

void setup() {
  Serial.begin(115200);
  WiFi.begin(id, psw);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.println("Connecting...");
  }

  Serial.println("Connected!");
}

void loop() {
  // Nothing to do after connecting.
}
