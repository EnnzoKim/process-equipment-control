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

// ── PC에서 오는 명령 ──
// 글자는 하나씩 따로 도착한다. 엔터가 올 때까지 여기에 모아 두었다가 한 줄을 명령으로 처리한다.
// 명령 한 줄에 담을 수 있는 가장 긴 글자 수.
const int COMMAND_MAX_LENGTH = 32;
// 모으는 중인 글자들. 끝을 알리는 표시가 들어갈 한 칸을 더 잡는다.
char commandLine[COMMAND_MAX_LENGTH + 1];
// 지금까지 모은 글자 수.
int commandLength = 0;

// 글자 한 개짜리 명령을 처리한다. 낱말 명령으로 다 옮기기 전까지 남겨 둔다.
void handleLetterCommand(char command) {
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

// 명령 한 줄을 처리한다.
void handleCommand(const char line[]) {
    // strcmp는 두 글자 묶음을 비교해서, 완전히 같으면 0을 돌려준다.
    if (strcmp(line, "HEATER ON") == 0) {
        setHeater(true);
    } else if (strcmp(line, "HEATER OFF") == 0) {
        setHeater(false);
    } else if (strlen(line) == 1) {
        // strlen은 글자 수를 돌려준다. 한 글자면 전부터 쓰던 명령이다.
        handleLetterCommand(line[0]);
    } else {
        Serial.println("UNKNOWN");
    }
}

// PC에서 온 글자를 하나 읽어 모으고, 엔터가 오면 모은 한 줄을 명령으로 처리한다.
void readCommand() {
    if (Serial.available() > 0) {
        char received = Serial.read();
        // 엔터는 프로그램에 따라 '\r', '\n', 또는 둘 다로 온다. 어느 쪽이든 줄의 끝으로 본다.
        if (received == '\r' || received == '\n') {
            if (commandLength > 0) {
                // 글자 묶음은 끝에 '\0'이 있어야 어디까지인지 알 수 있다.
                commandLine[commandLength] = '\0';
                handleCommand(commandLine);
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
    Serial.println("READY");
    setupDoorSensor();
}

void loop() {
    readCommand();

    reportButtonChanges();

    reportDoorChange();

    reportSetpointChange();

    reportTemperatureIfDue();

    updateHeaterControl();

    updateStatusDisplay();
}
