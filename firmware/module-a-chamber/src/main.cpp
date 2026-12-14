#include <Arduino.h>

// 타워 램프 초록 등. 배선: 4번 핀 → 200Ω 저항 → LED 긴 다리, LED 짧은 다리 → GND
const int GREEN_LAMP_PIN = 4;
// 타워 램프 노랑 등. 배선은 초록과 같은 방식: 7번 핀 → 200Ω 저항 → LED 긴 다리, LED 짧은 다리 → GND
const int YELLOW_LAMP_PIN = 7;
// 타워 램프 빨강 등. 배선은 초록과 같은 방식: 8번 핀 → 200Ω 저항 → LED 긴 다리, LED 짧은 다리 → GND
const int RED_LAMP_PIN = 8;

// 등 하나를 켜거나 끄고, 무엇을 했는지 PC에 알린다.
// 세 등의 처리가 핀과 이름만 다르고 같아서 한 곳에 모았다.
void setLamp(int lampPin, const char lampName[], bool turnOn) {
    if (turnOn) {
        digitalWrite(lampPin, HIGH);
        Serial.print(lampName);
        Serial.println(" ON");
    } else {
        digitalWrite(lampPin, LOW);
        Serial.print(lampName);
        Serial.println(" OFF");
    }
}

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
            setLamp(GREEN_LAMP_PIN, "GREEN", true);
        } else if (command == 'g') { 
            setLamp(GREEN_LAMP_PIN, "GREEN", false);
        } else if (command == 'Y') {
            setLamp(YELLOW_LAMP_PIN, "YELLOW", true);
        } else if (command == 'y') {
            setLamp(YELLOW_LAMP_PIN, "YELLOW", false);
        } else if (command == 'R') {
            setLamp(RED_LAMP_PIN, "RED", true);
        } else if (command == 'r') {
            setLamp(RED_LAMP_PIN, "RED", false);
        } else { 
            Serial.println("UNKNOWN");
        }
    }
}