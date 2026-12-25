#include <Arduino.h>

const int STATUS_LAMP_PIN = 2;
const unsigned long BLINK_INTERVAL_MS = 1000;

void setup() {
    Serial.begin(115200);
    pinMode(STATUS_LAMP_PIN, OUTPUT);
}

void loop() {
    digitalWrite(STATUS_LAMP_PIN, HIGH);
    Serial.println("LAMP ON");
    delay(BLINK_INTERVAL_MS);

    digitalWrite(STATUS_LAMP_PIN, LOW);
    Serial.println("LAMP OFF");
    delay(BLINK_INTERVAL_MS);
}
