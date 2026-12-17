#include <Arduino.h>
#include "analog_read.h"
#include "setpoint_knob.h"

const int POTENTIOMETER_PIN = A2;
// 손잡이 양 끝의 설정 온도(섭씨).
const int SETPOINT_MIN_CELSIUS = 20;
const int SETPOINT_MAX_CELSIUS = 60;
// 읽은 값은 가만히 둬도 한두 칸씩 흔들린다. 이 폭 이상 움직여야 손잡이를 돌린 것으로 본다.
const int POTENTIOMETER_DEADBAND = 8;
// 흔들림을 걸러 내고 받아들인 손잡이 위치(0~1023).
int steadyPotentiometerValue = 0;
// 직전에 알린 설정 온도. 나올 수 없는 값에서 시작해, 켜진 직후 한 번 알리게 한다.
int previousSetpointCelsius = -1;

void setupSetpointKnob() {
    // 켜진 순간의 손잡이 위치에서 시작한다.
    steadyPotentiometerValue = analogRead(POTENTIOMETER_PIN);
}

int readSetpointCelsius() {
    int rawValue = analogRead(POTENTIOMETER_PIN);
    if (abs(rawValue - steadyPotentiometerValue) >= POTENTIOMETER_DEADBAND) {
        steadyPotentiometerValue = rawValue;
    }
    // 끝 값에 1씩 더해야 최고 온도도 다른 온도와 같은 폭을 차지한다.
    // (map은 소수점을 버려서, 더하지 않으면 최고 온도는 1023 한 칸에서만 나온다)
    return map(steadyPotentiometerValue, 0, ANALOG_READ_MAX + 1, SETPOINT_MIN_CELSIUS, SETPOINT_MAX_CELSIUS + 1);
}

void reportSetpoint() {
    Serial.print("SETPOINT ");
    Serial.println(readSetpointCelsius());
}

void reportSetpointChange() {
    int currentSetpointCelsius = readSetpointCelsius();
    if (currentSetpointCelsius != previousSetpointCelsius) {
        Serial.print("SETPOINT ");
        Serial.println(currentSetpointCelsius);
        previousSetpointCelsius = currentSetpointCelsius;
    }
}
