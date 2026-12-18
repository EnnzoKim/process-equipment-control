#include <Arduino.h>
#include "tower_lamp.h"
#include "buttons.h"
#include "buzzer.h"
#include "setpoint_knob.h"
#include "door_sensor.h"
#include "temperature_sensor.h"
#include "heater.h"
#include "heater_control.h"
#include "fan.h"
#include "status_display.h"

void setup() {
    setupTowerLamp();
    setupBuzzer();
    setupHeater();
    setupFan();
    setupButtons();
    setupSetpointKnob();
    setupStatusDisplay();
    Serial.begin(115200);
    Serial.println("READY");
    setupDoorSensor();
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
        } else if (command == 'Z') {
            setBuzzer(true);
        } else if (command == 'z') {
            setBuzzer(false);
        } else if (command == 'H') {
            setHeater(true);
        } else if (command == 'h') {
            setHeater(false);
        } else if (command == 'F') {
            setFan(true);
        } else if (command == 'f') {
            setFan(false);
        } else if (command == 'A') {
            setHeaterControl(true);
        } else if (command == 'a') {
            setHeaterControl(false);
        } else if (command == 'P') {
            reportSetpoint();
        } else if (command == 'T') {
            reportTemperature();
        } else if (command == 'D') {
            reportDoor();
        } else if (command == 'B') {
            reportStartButton();
        } else { 
            Serial.println("UNKNOWN");
        }
    }

    reportButtonChanges();

    reportDoorChange();

    reportSetpointChange();

    reportTemperatureIfDue();

    updateHeaterControl();

    updateStatusDisplay();
}