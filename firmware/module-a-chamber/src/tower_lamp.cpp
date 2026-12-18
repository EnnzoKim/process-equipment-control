#include <Arduino.h>
#include "tower_lamp.h"

void setupTowerLamp() {
    pinMode(GREEN_LAMP_PIN, OUTPUT);
    pinMode(YELLOW_LAMP_PIN, OUTPUT);
    pinMode(RED_LAMP_PIN, OUTPUT);
}

void setLamp(int lampPin, bool turnOn) {
    if (turnOn) {
        digitalWrite(lampPin, HIGH);
    } else {
        digitalWrite(lampPin, LOW);
    }
}
