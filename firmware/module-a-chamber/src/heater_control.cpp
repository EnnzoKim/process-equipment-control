#include <Arduino.h>
#include "heater.h"
#include "heater_control.h"
#include "setpoint_knob.h"
#include "temperature_sensor.h"

// 온도를 비교하는 간격. 단위는 밀리초(1000분의 1초)다.
// 릴레이는 안의 쇠 조각이 움직이는 부품이라, 너무 자주 판단해서 자주 켰다 껐다 하면 닳는다.
const unsigned long HEATER_CONTROL_INTERVAL_MS = 1000;
// 마지막으로 온도를 비교한 시각(켜진 뒤 지난 밀리초).
unsigned long lastHeaterControlMs = 0;
// 자동 제어가 켜져 있는지. 켜진 직후에는 꺼져 있고, PC가 시작하라고 해야 켜진다.
bool heaterControlOn = false;

void setHeaterControl(bool turnOn) {
    heaterControlOn = turnOn;
    if (turnOn) {
        Serial.println("AUTO ON");
    } else {
        Serial.println("AUTO OFF");
        // 자동 제어를 멈추면 히터를 켜 둔 채로 두지 않는다.
        if (isHeaterOn()) {
            setHeater(false);
        }
    }
}

void updateHeaterControl() {
    if (!heaterControlOn) {
        return;
    }
    if (millis() - lastHeaterControlMs >= HEATER_CONTROL_INTERVAL_MS) {
        lastHeaterControlMs = millis();
        bool shouldHeat = readTemperatureCelsius() < readSetpointCelsius();
        // 상태가 달라질 때만 히터를 건드린다. 매번 부르면 같은 말을 1초마다 PC에 보내게 된다.
        if (shouldHeat != isHeaterOn()) {
            // 시켜서 한 답이 아니라 장비가 스스로 알리는 것이라 앞에 EVENT를 붙인다.
            Serial.print("EVENT ");
            setHeater(shouldHeat);
        }
    }
}
