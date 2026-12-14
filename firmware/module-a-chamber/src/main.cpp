#include <Arduino.h>

// 타워 램프 초록 등. 배선: 4번 핀 → 200Ω 저항 → LED 긴 다리, LED 짧은 다리 → GND
const int GREEN_LAMP_PIN = 4;
// 타워 램프 노랑 등. 배선은 초록과 같은 방식: 7번 핀 → 200Ω 저항 → LED 긴 다리, LED 짧은 다리 → GND
const int YELLOW_LAMP_PIN = 7;
// 타워 램프 빨강 등. 배선은 초록과 같은 방식: 8번 핀 → 200Ω 저항 → LED 긴 다리, LED 짧은 다리 → GND
const int RED_LAMP_PIN = 8;

void setup() { 
    pinMode(GREEN_LAMP_PIN, OUTPUT);
    pinMode(YELLOW_LAMP_PIN, OUTPUT);
    pinMode(RED_LAMP_PIN, OUTPUT);
    Serial.begin(115200);
    Serial.println("READY");
}

void loop() { 
    if (Serial.available() > 0) { 
        char command = Serial.read();

        if (command == 'G') { 
            digitalWrite(GREEN_LAMP_PIN, HIGH);
            Serial.println("GREEN ON");
        } else if (command == 'g') { 
            digitalWrite(GREEN_LAMP_PIN, LOW);
            Serial.println("GREEN OFF");
        } else if (command == 'Y') {
            digitalWrite(YELLOW_LAMP_PIN, HIGH);
            Serial.println("YELLOW ON");
        } else if (command == 'y') {
            digitalWrite(YELLOW_LAMP_PIN, LOW);
            Serial.println("YELLOW OFF");
        } else if (command == 'R') {
            digitalWrite(RED_LAMP_PIN, HIGH);
            Serial.println("RED ON");
        } else if (command == 'r') {
            digitalWrite(RED_LAMP_PIN, LOW);
            Serial.println("RED OFF");
        } else { 
            Serial.println("UNKNOWN");
        }
    }
}