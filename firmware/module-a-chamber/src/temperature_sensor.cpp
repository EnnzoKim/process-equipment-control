#include <Arduino.h>
#include "analog_read.h"
#include "temperature_sensor.h"

const int TEMPERATURE_SENSOR_PIN = A0;
// 온도 센서와 한 줄로 이은 저항의 값.
const float TEMPERATURE_DIVIDER_OHM = 10000.0;
// 센서 제조사가 정한 값 두 개. 센서 종류가 바뀌면 이 둘을 바꿔야 온도가 맞는다.
// 25도일 때의 저항과, 온도에 따라 저항이 얼마나 빨리 변하는지를 나타내는 수(B 값)다.
const float SENSOR_OHM_AT_25_CELSIUS = 100000.0;
const float SENSOR_B_VALUE = 3950.0;
// 센서 공식은 절대온도(켈빈)로 계산한다. 섭씨에 이 값을 더하면 켈빈이 된다.
const float KELVIN_OFFSET = 273.15;

// 온도는 계속 조금씩 변해서, 바뀔 때마다가 아니라 정해진 간격으로 보낸다.
// 간격의 단위는 밀리초(1000분의 1초)다.
const unsigned long TEMPERATURE_REPORT_INTERVAL_MS = 1000;
// 마지막으로 온도를 보낸 시각(켜진 뒤 지난 밀리초).
unsigned long lastTemperatureReportMs = 0;
// 정해진 간격마다 온도를 보낼지. 손으로 시험할 때 화면이 조용하도록 끌 수 있다.
bool temperatureReportOn = true;

float readTemperatureCelsius() {
    float rawValue = analogRead(TEMPERATURE_SENSOR_PIN);
    // 1) 읽은 값 → 센서의 저항. 5V를 센서와 10kΩ이 나눠 쓰는 비율을 거꾸로 푼 것이다.
    float sensorOhm = TEMPERATURE_DIVIDER_OHM * (ANALOG_READ_MAX / rawValue - 1.0);
    // 2) 센서의 저항 → 온도. 제조사가 주는 공식이다.
    float kelvin = 1.0 / (1.0 / (25.0 + KELVIN_OFFSET) + log(sensorOhm / SENSOR_OHM_AT_25_CELSIUS) / SENSOR_B_VALUE);
    return kelvin - KELVIN_OFFSET;
}

void reportTemperature() {
    Serial.print("TEMP ");
    // 뒤의 1은 소수점 아래 한 자리까지만 보내라는 뜻이다.
    Serial.println(readTemperatureCelsius(), 1);
}

void setTemperatureReport(bool turnOn) {
    temperatureReportOn = turnOn;
    if (turnOn) {
        Serial.println("REPORT ON");
    } else {
        Serial.println("REPORT OFF");
    }
}

void reportTemperatureIfDue() {
    if (!temperatureReportOn) {
        return;
    }
    // millis()는 켜진 뒤 지난 시간이다. 마지막으로 보낸 뒤 간격만큼 지났으면 다시 보낸다.
    if (millis() - lastTemperatureReportMs >= TEMPERATURE_REPORT_INTERVAL_MS) {
        // 시켜서 한 답이 아니라 장비가 스스로 알리는 것이라 앞에 EVENT를 붙인다.
        Serial.print("EVENT ");
        reportTemperature();
        lastTemperatureReportMs = millis();
    }
}
