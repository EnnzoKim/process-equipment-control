#include <Arduino.h>
#include "buzzer.h"

const int BUZZER_PIN = 3;
const int BUZZER_FREQUENCY_HZ = 2000;

void setupBuzzer() {
    pinMode(BUZZER_PIN, OUTPUT);
}

void setBuzzer(bool turnOn) {
    if (turnOn) {
        tone(BUZZER_PIN, BUZZER_FREQUENCY_HZ);
    } else {
        noTone(BUZZER_PIN);
    }
}
