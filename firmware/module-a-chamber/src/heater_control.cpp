#include <Arduino.h>
#include "heater.h"
#include "heater_control.h"
#include "pc_link.h"
#include "setpoint_knob.h"
#include "temperature_sensor.h"

const unsigned long HEATER_CONTROL_INTERVAL_MS = 1000;
unsigned long lastHeaterControlMs = 0;
bool heaterControlOn = false;

void setHeaterControl(bool turnOn) {
    heaterControlOn = turnOn;
    if (!turnOn) {
        setHeater(false);
    }
}

void updateHeaterControl() {
    if (!heaterControlOn) {
        return;
    }
    if (millis() - lastHeaterControlMs >= HEATER_CONTROL_INTERVAL_MS) {
        lastHeaterControlMs = millis();
        bool shouldHeat = readTemperatureCelsius() < readSetpointCelsius();
        if (shouldHeat != isHeaterOn()) {
            setHeater(shouldHeat);
            if (shouldHeat) {
                sendText("EVENT HEATER ON");
            } else {
                sendText("EVENT HEATER OFF");
            }
            endLine();
        }
    }
}
