#include <Arduino.h>
#include "heater.h"

const int HEATER_PIN = 11;
bool heaterOn = false;

void setupHeater() {
    pinMode(HEATER_PIN, OUTPUT);
    digitalWrite(HEATER_PIN, LOW);
}

void setHeater(bool turnOn) {
    heaterOn = turnOn;
    if (turnOn) {
        digitalWrite(HEATER_PIN, HIGH);
    } else {
        digitalWrite(HEATER_PIN, LOW);
    }
}

bool isHeaterOn() {
    return heaterOn;
}
