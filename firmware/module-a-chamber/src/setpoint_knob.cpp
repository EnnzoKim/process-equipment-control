#include <Arduino.h>
#include "analog_read.h"
#include "setpoint_knob.h"
#include "pc_link.h"

const int POTENTIOMETER_PIN = A2;
const int SETPOINT_MIN_CELSIUS = 20;
const int SETPOINT_MAX_CELSIUS = 60;
const int POTENTIOMETER_DEADBAND = 8;
int steadyPotentiometerValue = 0;
int setpointCelsius = SETPOINT_MIN_CELSIUS;
const int NOT_REPORTED_YET = -1;
int previousSetpointCelsius = NOT_REPORTED_YET;

int knobToCelsius(int knobValue) {
    return map(knobValue, 0, ANALOG_READ_MAX + 1, SETPOINT_MIN_CELSIUS, SETPOINT_MAX_CELSIUS + 1);
}

void setupSetpointKnob() {
    steadyPotentiometerValue = analogRead(POTENTIOMETER_PIN);
    setpointCelsius = knobToCelsius(steadyPotentiometerValue);
}

int readSetpointCelsius() {
    int rawValue = analogRead(POTENTIOMETER_PIN);
    if (abs(rawValue - steadyPotentiometerValue) >= POTENTIOMETER_DEADBAND) {
        steadyPotentiometerValue = rawValue;
        setpointCelsius = knobToCelsius(steadyPotentiometerValue);
    }
    return setpointCelsius;
}

bool setSetpointCelsius(int celsius) {
    if (celsius < SETPOINT_MIN_CELSIUS || celsius > SETPOINT_MAX_CELSIUS) {
        return false;
    }
    setpointCelsius = celsius;
    previousSetpointCelsius = celsius;
    return true;
}

void reportSetpointChange() {
    int currentSetpointCelsius = readSetpointCelsius();
    if (currentSetpointCelsius != previousSetpointCelsius) {
        sendText("EVENT SETPOINT ");
        sendNumber(currentSetpointCelsius);
        endLine();
        previousSetpointCelsius = currentSetpointCelsius;
    }
}
