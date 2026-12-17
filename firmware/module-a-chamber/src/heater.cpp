#include <Arduino.h>
#include "heater.h"

const int HEATER_PIN = 11;

void setupHeater() {
    pinMode(HEATER_PIN, OUTPUT);
    // 켜지자마자 히터가 돌면 위험하므로 꺼진 상태를 분명히 해 둔다.
    digitalWrite(HEATER_PIN, LOW);
}

void setHeater(bool turnOn) {
    // 이 모듈은 S에 5V(HIGH)를 주면 릴레이가 붙는다.
    if (turnOn) {
        digitalWrite(HEATER_PIN, HIGH);
        Serial.println("HEATER ON");
    } else {
        digitalWrite(HEATER_PIN, LOW);
        Serial.println("HEATER OFF");
    }
}
