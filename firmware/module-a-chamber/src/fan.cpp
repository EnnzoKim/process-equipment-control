#include <Arduino.h>
#include "fan.h"

const int FAN_PIN = 5;

void setupFan() {
    pinMode(FAN_PIN, OUTPUT);
    digitalWrite(FAN_PIN, LOW);
}

void setFan(bool turnOn) {
    if (turnOn) {
        digitalWrite(FAN_PIN, HIGH);
        Serial.println("FAN ON");
    } else {
        digitalWrite(FAN_PIN, LOW);
        Serial.println("FAN OFF");
    }
}
