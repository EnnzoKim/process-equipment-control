#include <Arduino.h>
#include "buttons.h"

// A1은 센서용 핀이지만 숫자 핀이 모자라서 버튼에 쓴다.
const int START_BUTTON_PIN = 2;
const int STOP_BUTTON_PIN = 12;
const int EMERGENCY_BUTTON_PIN = 6;
const int RESET_BUTTON_PIN = A1;

// 바뀐 순간에만 알리려고 직전 상태를 기억한다. 풀업이라 떼고 있을 때가 HIGH다.
int previousStartButtonState = HIGH;
int previousStopButtonState = HIGH;
int previousEmergencyButtonState = HIGH;
int previousResetButtonState = HIGH;

// 버튼 하나를 읽고, 직전과 달라졌으면 PC에 알린다.
// &는 넘겨받은 변수 자체를 고친다는 표시다. 없으면 복사본만 바뀌어 직전 값이 남는다.
void reportButtonChange(int buttonPin, const char buttonName[], int &previousState) {
    int currentState = digitalRead(buttonPin);
    if (currentState != previousState) {
        // 시켜서 한 답이 아니라 장비가 스스로 알리는 것이라 앞에 EVENT를 붙인다.
        Serial.print("EVENT ");
        Serial.print(buttonName);
        // 풀업이라 누르면 LOW다.
        if (currentState == LOW) {
            Serial.println(" PRESSED");
        } else {
            Serial.println(" RELEASED");
        }
        previousState = currentState;
    }
}

void setupButtons() {
    pinMode(START_BUTTON_PIN, INPUT_PULLUP);
    pinMode(STOP_BUTTON_PIN, INPUT_PULLUP);
    pinMode(EMERGENCY_BUTTON_PIN, INPUT_PULLUP);
    pinMode(RESET_BUTTON_PIN, INPUT_PULLUP);
}

void reportButtonChanges() {
    reportButtonChange(START_BUTTON_PIN, "START", previousStartButtonState);
    reportButtonChange(STOP_BUTTON_PIN, "STOP", previousStopButtonState);
    reportButtonChange(EMERGENCY_BUTTON_PIN, "EMERGENCY", previousEmergencyButtonState);
    reportButtonChange(RESET_BUTTON_PIN, "RESET", previousResetButtonState);
}

void reportStartButton() {
    if (digitalRead(START_BUTTON_PIN) == LOW) {
        Serial.println("START PRESSED");
    } else {
        Serial.println("START RELEASED");
    }
}
