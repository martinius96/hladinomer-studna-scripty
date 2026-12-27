//PRINT VERSION OF ARDUINO CORE FOR ESP32 + ESP-IDF on which it is based
#include <esp_idf_version.h>

void setup() {
  Serial.begin(115200);
  #ifdef ESP_ARDUINO_VERSION_MAJOR
    Serial.printf("Arduino Core version: %d.%d.%d\n",
                  ESP_ARDUINO_VERSION_MAJOR,
                  ESP_ARDUINO_VERSION_MINOR,
                  ESP_ARDUINO_VERSION_PATCH);
  #elif defined(ARDUINO_ESP32_RELEASE)
    Serial.print(F("Arduino Core version: "));
    Serial.println(F(ARDUINO_ESP32_RELEASE));
  #else
    Serial.println(F("Arduino Core version: unknown"));
  #endif
  Serial.print(F("ESP-IDF version: "));
  Serial.println(esp_get_idf_version());
}

void loop() {

}
