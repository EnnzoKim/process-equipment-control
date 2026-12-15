#include <Arduino.h>

// 타워 램프 초록 등. 배선: 4번 핀 → 200Ω 저항 → LED 긴 다리, LED 짧은 다리 → GND
const int GREEN_LAMP_PIN = 4;
// 타워 램프 노랑 등. 배선은 초록과 같은 방식: 7번 핀 → 200Ω 저항 → LED 긴 다리, LED 짧은 다리 → GND
const int YELLOW_LAMP_PIN = 7;
// 타워 램프 빨강 등. 배선은 초록과 같은 방식: 8번 핀 → 200Ω 저항 → LED 긴 다리, LED 짧은 다리 → GND
const int RED_LAMP_PIN = 8;
// 시작 버튼. 배선: 2번 핀 → 버튼 → GND. 저항은 따로 달지 않고 Uno 안에 있는 풀업 저항을 쓴다.
const int START_BUTTON_PIN = 2;

// 버튼이 바뀐 순간에만 알리려고 직전에 읽은 상태를 기억해 둔다.
// 풀업 배선이라 떼고 있을 때가 HIGH이므로 HIGH에서 시작한다.
int previousStartButtonState = HIGH;

// 정지 버튼. 배선은 시작 버튼과 같은 방식: 12번 핀 → 버튼 → GND
const int STOP_BUTTON_PIN = 12;
int previousStopButtonState = HIGH;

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
    pinMode(START_BUTTON_PIN, INPUT_PULLUP);
    pinMode(STOP_BUTTON_PIN, INPUT_PULLUP);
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
        } else if (command == 'B') {
            // 풀업 배선이라 버튼을 누르면 핀이 GND에 이어져 LOW로 읽힌다.
            if (digitalRead(START_BUTTON_PIN) == LOW) {
                Serial.println("START PRESSED");
            } else {
                Serial.println("START RELEASED");
            }
        } else { 
            Serial.println("UNKNOWN");
        }
    }

    int startButtonState = digitalRead(START_BUTTON_PIN);
    if (startButtonState != previousStartButtonState) {
        if (startButtonState == LOW) {
            Serial.println("START PRESSED");
        } else {
            Serial.println("START RELEASED");
        }
        previousStartButtonState = startButtonState;
    }

    int stopButtonState = digitalRead(STOP_BUTTON_PIN);
    if (stopButtonState != previousStopButtonState) {
        if (stopButtonState == LOW) {
            Serial.println("STOP PRESSED");
        } else {
            Serial.println("STOP RELEASED");
        }
        previousStopButtonState = stopButtonState;
    }
}