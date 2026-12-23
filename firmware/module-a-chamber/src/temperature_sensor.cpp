#include <Arduino.h>
#include "analog_read.h"
#include "temperature_sensor.h"
#include "pc_link.h"

const int TEMPERATURE_SENSOR_PIN = A0;
const float TEMPERATURE_DIVIDER_OHM = 10000.0;
const float SENSOR_OHM_AT_25_CELSIUS = 100000.0;
const float SENSOR_B_VALUE = 3950.0;
const float KELVIN_OFFSET = 273.15;

const unsigned long TEMPERATURE_REPORT_INTERVAL_MS = 1000;
unsigned long lastTemperatureReportMs = 0;
bool temperatureReportOn = true;

float readTemperatureCelsius() {
    float rawValue = analogRead(TEMPERATURE_SENSOR_PIN);
    float sensorOhm = TEMPERATURE_DIVIDER_OHM * (ANALOG_READ_MAX / rawValue - 1.0);
    float kelvin = 1.0 / (1.0 / (25.0 + KELVIN_OFFSET) + log(sensorOhm / SENSOR_OHM_AT_25_CELSIUS) / SENSOR_B_VALUE);
    return kelvin - KELVIN_OFFSET;
}

void setTemperatureReport(bool turnOn) {
    temperatureReportOn = turnOn;
}

void reportTemperatureIfDue() {
    if (!temperatureReportOn) {
        return;
    }
    if (millis() - lastTemperatureReportMs >= TEMPERATURE_REPORT_INTERVAL_MS) {
        sendText("EVENT TEMP ");
        sendDecimal(readTemperatureCelsius());
        endLine();
        lastTemperatureReportMs = millis();
    }
}
