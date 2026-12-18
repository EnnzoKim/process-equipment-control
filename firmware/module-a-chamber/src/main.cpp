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

// 명령을 받아 처리했다고 PC에 답한다.
void replyOk() {
    Serial.println("OK");
}

// 물어본 것의 답을 값과 함께 보낸다. 값의 종류(글자, 정수, 소수)마다 하나씩 둔다.
void replyOkText(const char text[]) {
    Serial.print("OK ");
    Serial.println(text);
}

void replyOkNumber(int number) {
    Serial.print("OK ");
    Serial.println(number);
}

void replyOkDecimal(float number) {
    Serial.print("OK ");
    // 뒤의 1은 소수점 아래 한 자리까지만 보내라는 뜻이다.
    Serial.println(number, 1);
}

// 명령을 처리하지 못했다고, 이유와 함께 PC에 답한다.
void replyError(const char reason[]) {
    Serial.print("ERROR ");
    Serial.println(reason);
}

// 명령 한 줄을 처리한다. 명령 하나에는 반드시 답을 하나 보낸다.
// 시키는 명령은 "대상 동작" 모양이고, 묻는 명령은 끝에 ?를 붙인다.
void handleCommand(const char line[]) {
    // 명령에 붙어 온 숫자를 담을 곳.
    int value = 0;

    // strcmp는 두 글자 묶음을 비교해서, 완전히 같으면 0을 돌려준다.
    if (strcmp(line, "GREEN ON") == 0) {
        setLamp(GREEN_LAMP_PIN, true);
        replyOk();
    } else if (strcmp(line, "GREEN OFF") == 0) {
        setLamp(GREEN_LAMP_PIN, false);
        replyOk();
    } else if (strcmp(line, "YELLOW ON") == 0) {
        setLamp(YELLOW_LAMP_PIN, true);
        replyOk();
    } else if (strcmp(line, "YELLOW OFF") == 0) {
        setLamp(YELLOW_LAMP_PIN, false);
        replyOk();
    } else if (strcmp(line, "RED ON") == 0) {
        setLamp(RED_LAMP_PIN, true);
        replyOk();
    } else if (strcmp(line, "RED OFF") == 0) {
        setLamp(RED_LAMP_PIN, false);
        replyOk();
    } else if (strcmp(line, "BUZZER ON") == 0) {
        setBuzzer(true);
        replyOk();
    } else if (strcmp(line, "BUZZER OFF") == 0) {
        setBuzzer(false);
        replyOk();
    } else if (strcmp(line, "HEATER ON") == 0) {
        setHeater(true);
        replyOk();
    } else if (strcmp(line, "HEATER OFF") == 0) {
        setHeater(false);
        replyOk();
    } else if (strcmp(line, "FAN ON") == 0) {
        setFan(true);
        replyOk();
    } else if (strcmp(line, "FAN OFF") == 0) {
        setFan(false);
        replyOk();
    } else if (strcmp(line, "AUTO ON") == 0) {
        setHeaterControl(true);
        replyOk();
    } else if (strcmp(line, "AUTO OFF") == 0) {
        setHeaterControl(false);
        replyOk();
    } else if (strcmp(line, "REPORT ON") == 0) {
        setTemperatureReport(true);
        replyOk();
    } else if (strcmp(line, "REPORT OFF") == 0) {
        setTemperatureReport(false);
        replyOk();
    } else if (strcmp(line, "TEMP?") == 0) {
        replyOkDecimal(readTemperatureCelsius());
    } else if (strcmp(line, "SETPOINT?") == 0) {
        replyOkNumber(readSetpointCelsius());
    } else if (strcmp(line, "DOOR?") == 0) {
        if (isDoorOpen()) {
            replyOkText("OPEN");
        } else {
            replyOkText("CLOSED");
        }
    } else if (strcmp(line, "START?") == 0) {
        if (isStartButtonPressed()) {
            replyOkText("PRESSED");
        } else {
            replyOkText("RELEASED");
        }
    } else if (sscanf(line, "SETPOINT %d", &value) == 1) {
        // sscanf는 줄이 이 모양과 맞는지 보고, %d 자리의 숫자를 value에 넣어 준다.
        // 돌려주는 값은 꺼낸 숫자의 개수다. 1이면 숫자를 하나 꺼낸 것이다.
        if (setSetpointCelsius(value)) {
            replyOk();
        } else {
            replyError("RANGE");
        }
    } else {
        replyError("UNKNOWN");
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
