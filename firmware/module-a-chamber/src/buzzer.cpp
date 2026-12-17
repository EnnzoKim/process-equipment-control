#include <Arduino.h>
#include "buzzer.h"

const int BUZZER_PIN = 3;
// 1초에 켰다 껐다 하는 횟수. 소리의 높낮이가 된다.
const int BUZZER_FREQUENCY_HZ = 2000;

void setupBuzzer() {
    pinMode(BUZZER_PIN, OUTPUT);
}

void setBuzzer(bool turnOn) {
    if (turnOn) {
        tone(BUZZER_PIN, BUZZER_FREQUENCY_HZ);
        Serial.println("BUZZER ON");
    } else {
        noTone(BUZZER_PIN);
        Serial.println("BUZZER OFF");
    }
}
