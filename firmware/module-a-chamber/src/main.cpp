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
#include "pc_link.h"
#include "link_watchdog.h"

const int COMMAND_MAX_LENGTH = 32;
char commandLine[COMMAND_MAX_LENGTH + 1];
int commandLength = 0;

int requestId = 0;

void beginReply(const char result[]) {
    sendText(result);
    sendText(" ");
    sendNumber(requestId);
}

void replyOk() {
    beginReply("OK");
    endLine();
}

void replyOkText(const char text[]) {
    beginReply("OK");
    sendText(" ");
    sendText(text);
    endLine();
}

void replyOkNumber(int number) {
    beginReply("OK");
    sendText(" ");
    sendNumber(number);
    endLine();
}

void replyOkDecimal(float number) {
    beginReply("OK");
    sendText(" ");
    sendDecimal(number);
    endLine();
}

void replyError(const char reason[]) {
    beginReply("ERROR");
    sendText(" ");
    sendText(reason);
    endLine();
}

void handleCommand(const char command[]) {
    int value = 0;

    if (strcmp(command, "GREEN ON") == 0) {
        setLamp(GREEN_LAMP_PIN, true);
        replyOk();
    } else if (strcmp(command, "GREEN OFF") == 0) {
        setLamp(GREEN_LAMP_PIN, false);
        replyOk();
    } else if (strcmp(command, "YELLOW ON") == 0) {
        setLamp(YELLOW_LAMP_PIN, true);
        replyOk();
    } else if (strcmp(command, "YELLOW OFF") == 0) {
        setLamp(YELLOW_LAMP_PIN, false);
        replyOk();
    } else if (strcmp(command, "RED ON") == 0) {
        setLamp(RED_LAMP_PIN, true);
        replyOk();
    } else if (strcmp(command, "RED OFF") == 0) {
        setLamp(RED_LAMP_PIN, false);
        replyOk();
    } else if (strcmp(command, "BUZZER ON") == 0) {
        setBuzzer(true);
        replyOk();
    } else if (strcmp(command, "BUZZER OFF") == 0) {
        setBuzzer(false);
        replyOk();
    } else if (strcmp(command, "HEATER ON") == 0) {
        setHeater(true);
        replyOk();
    } else if (strcmp(command, "HEATER OFF") == 0) {
        setHeater(false);
        replyOk();
    } else if (strcmp(command, "FAN ON") == 0) {
        setFan(true);
        replyOk();
    } else if (strcmp(command, "FAN OFF") == 0) {
        setFan(false);
        replyOk();
    } else if (strcmp(command, "AUTO ON") == 0) {
        setHeaterControl(true);
        replyOk();
    } else if (strcmp(command, "AUTO OFF") == 0) {
        setHeaterControl(false);
        replyOk();
    } else if (strcmp(command, "REPORT ON") == 0) {
        setTemperatureReport(true);
        replyOk();
    } else if (strcmp(command, "REPORT OFF") == 0) {
        setTemperatureReport(false);
        replyOk();
    } else if (strcmp(command, "PING") == 0) {
        replyOk();
    } else if (strcmp(command, "TEMP?") == 0) {
        replyOkDecimal(readTemperatureCelsius());
    } else if (strcmp(command, "SETPOINT?") == 0) {
        replyOkNumber(readSetpointCelsius());
    } else if (strcmp(command, "DOOR?") == 0) {
        if (isDoorOpen()) {
            replyOkText("OPEN");
        } else {
            replyOkText("CLOSED");
        }
    } else if (strcmp(command, "START?") == 0) {
        if (isStartButtonPressed()) {
            replyOkText("PRESSED");
        } else {
            replyOkText("RELEASED");
        }
    } else if (sscanf(command, "SETPOINT %d", &value) == 1) {
        if (setSetpointCelsius(value)) {
            replyOk();
        } else {
            replyError("RANGE");
        }
    } else {
        replyError("UNKNOWN");
    }
}

bool removeValidChecksum(char line[]) {
    int starPosition = -1;
    for (int i = 0; line[i] != '\0'; i++) {
        if (line[i] == '*') {
            starPosition = i;
        }
    }
    if (starPosition == -1) {
        return false;
    }
    byte checksum = 0;
    for (int i = 0; i < starPosition; i++) {
        checksum ^= line[i];
    }
    char expectedText[3];
    sprintf(expectedText, "%02X", checksum);
    if (strcmp(line + starPosition + 1, expectedText) != 0) {
        return false;
    }
    line[starPosition] = '\0';
    return true;
}

void handleLine(char line[]) {
    int position = 0;
    requestId = 0;
    while (line[position] >= '0' && line[position] <= '9') {
        requestId = requestId * 10 + (line[position] - '0');
        position++;
    }
    if (!removeValidChecksum(line)) {
        replyError("CHECKSUM");
        return;
    }
    noteCommandReceived();
    if (position == 0 || line[position] != ' ') {
        replyError("FORMAT");
        return;
    }
    handleCommand(line + position + 1);
}

void readCommand() {
    if (Serial.available() > 0) {
        char received = Serial.read();
        if (received == '\r' || received == '\n') {
            if (commandLength > 0) {
                commandLine[commandLength] = '\0';
                handleLine(commandLine);
                commandLength = 0;
            }
        } else if (commandLength < COMMAND_MAX_LENGTH) {
            commandLine[commandLength] = received;
            commandLength++;
        }
    }
}

void setup() {
    setupTowerLamp();
    setupBuzzer();
    setupHeater();
    setupFan();
    setupButtons();
    setupSetpointKnob();
    setupStatusDisplay();
    Serial.begin(115200);
    sendText("READY");
    endLine();
    setupDoorSensor();
}

void loop() {
    readCommand();

    reportButtonChanges();

    reportDoorChange();

    reportSetpointChange();

    reportTemperatureIfDue();

    updateHeaterControl();
    updateLinkWatchdog();

    updateStatusDisplay();
}
