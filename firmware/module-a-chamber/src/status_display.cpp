#include <Arduino.h>
#include <LiquidCrystal_I2C.h>
#include "setpoint_knob.h"
#include "status_display.h"
#include "temperature_sensor.h"

const int DISPLAY_ADDRESS = 0x27;
const int DISPLAY_COLUMNS = 16;
const int DISPLAY_ROWS = 2;

const unsigned long DISPLAY_REFRESH_INTERVAL_MS = 500;
unsigned long lastDisplayRefreshMs = 0;

LiquidCrystal_I2C display(DISPLAY_ADDRESS, DISPLAY_COLUMNS, DISPLAY_ROWS);

void setupStatusDisplay() {
    display.init();
    display.backlight();
}

void updateStatusDisplay() {
    if (millis() - lastDisplayRefreshMs >= DISPLAY_REFRESH_INTERVAL_MS) {
        lastDisplayRefreshMs = millis();

        display.setCursor(0, 0);
        display.print("TEMP ");
        display.print(readTemperatureCelsius(), 1);
        display.print(" C   ");

        display.setCursor(0, 1);
        display.print("SET  ");
        display.print(readSetpointCelsius());
        display.print(" C   ");
    }
}
