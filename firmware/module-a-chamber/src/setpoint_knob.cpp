#include <Arduino.h>
#include "analog_read.h"
#include "setpoint_knob.h"

const int POTENTIOMETER_PIN = A2;
// 설정 온도로 받아들이는 범위(섭씨). 손잡이 양 끝이기도 하고, PC가 보낼 수 있는 한계이기도 하다.
const int SETPOINT_MIN_CELSIUS = 20;
const int SETPOINT_MAX_CELSIUS = 60;
// 읽은 값은 가만히 둬도 한두 칸씩 흔들린다. 이 폭 이상 움직여야 손잡이를 돌린 것으로 본다.
const int POTENTIOMETER_DEADBAND = 8;
// 흔들림을 걸러 내고 받아들인 손잡이 위치(0~1023).
int steadyPotentiometerValue = 0;
// 지금의 설정 온도. 손잡이와 PC 중 마지막으로 바꾼 쪽의 값이 들어 있다.
int setpointCelsius = SETPOINT_MIN_CELSIUS;
// 직전에 알린 설정 온도. 나올 수 없는 값에서 시작해, 켜진 직후 한 번 알리게 한다.
const int NOT_REPORTED_YET = -1;
int previousSetpointCelsius = NOT_REPORTED_YET;

// 손잡이 위치(0~1023)를 설정 온도로 바꾼다.
int knobToCelsius(int knobValue) {
    // 끝 값에 1씩 더해야 최고 온도도 다른 온도와 같은 폭을 차지한다.
    // (map은 소수점을 버려서, 더하지 않으면 최고 온도는 1023 한 칸에서만 나온다)
    return map(knobValue, 0, ANALOG_READ_MAX + 1, SETPOINT_MIN_CELSIUS, SETPOINT_MAX_CELSIUS + 1);
}

void setupSetpointKnob() {
    // 켜진 순간의 손잡이 위치에서 시작한다.
    steadyPotentiometerValue = analogRead(POTENTIOMETER_PIN);
    setpointCelsius = knobToCelsius(steadyPotentiometerValue);
}

int readSetpointCelsius() {
    int rawValue = analogRead(POTENTIOMETER_PIN);
    // 손잡이를 돌렸을 때만 손잡이 값으로 바꾼다. 가만히 두면 PC가 정한 값이 그대로 남는다.
    if (abs(rawValue - steadyPotentiometerValue) >= POTENTIOMETER_DEADBAND) {
        steadyPotentiometerValue = rawValue;
        setpointCelsius = knobToCelsius(steadyPotentiometerValue);
    }
    return setpointCelsius;
}

void setSetpointCelsius(int celsius) {
    if (celsius < SETPOINT_MIN_CELSIUS || celsius > SETPOINT_MAX_CELSIUS) {
        Serial.println("ERROR RANGE");
        return;
    }
    setpointCelsius = celsius;
    Serial.print("SETPOINT ");
    Serial.println(setpointCelsius);
    // PC가 시켜서 바뀐 것은 방금 답했으니, 스스로 알리는 보고가 또 나가지 않게 한다.
    previousSetpointCelsius = celsius;
}

void reportSetpoint() {
    Serial.print("SETPOINT ");
    Serial.println(readSetpointCelsius());
}

void reportSetpointChange() {
    int currentSetpointCelsius = readSetpointCelsius();
    if (currentSetpointCelsius != previousSetpointCelsius) {
        // 시켜서 한 답이 아니라 장비가 스스로 알리는 것이라 앞에 EVENT를 붙인다.
        Serial.print("EVENT SETPOINT ");
        Serial.println(currentSetpointCelsius);
        previousSetpointCelsius = currentSetpointCelsius;
    }
}
