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

// ── PC에서 오는 명령 ──
// 글자는 하나씩 따로 도착한다. 엔터가 올 때까지 여기에 모아 두었다가 한 줄을 명령으로 처리한다.
// 명령 한 줄에 담을 수 있는 가장 긴 글자 수.
const int COMMAND_MAX_LENGTH = 32;
// 모으는 중인 글자들. 끝을 알리는 표시가 들어갈 한 칸을 더 잡는다.
char commandLine[COMMAND_MAX_LENGTH + 1];
// 지금까지 모은 글자 수.
int commandLength = 0;

// 지금 처리 중인 요청의 번호. PC가 명령 앞에 붙여 보낸 것을 답에 그대로 돌려준다.
// PC는 이 번호로 어느 명령의 답인지 알아본다.
int requestId = 0;

// 답의 앞부분("OK 17" 또는 "ERROR 17")을 보낸다. 줄은 아직 끝내지 않는다.
void beginReply(const char result[]) {
    sendText(result);
    sendText(" ");
    sendNumber(requestId);
}

// 명령을 받아 처리했다고 PC에 답한다.
void replyOk() {
    beginReply("OK");
    endLine();
}

// 물어본 것의 답을 값과 함께 보낸다. 값의 종류(글자, 정수, 소수)마다 하나씩 둔다.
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

// 명령을 처리하지 못했다고, 이유와 함께 PC에 답한다.
void replyError(const char reason[]) {
    beginReply("ERROR");
    sendText(" ");
    sendText(reason);
    endLine();
}

// 번호를 떼어 낸 명령을 처리한다. 명령 하나에는 반드시 답을 하나 보낸다.
// 시키는 명령은 "대상 동작" 모양이고, 묻는 명령은 끝에 ?를 붙인다.
void handleCommand(const char command[]) {
    // 명령에 붙어 온 숫자를 담을 곳.
    int value = 0;

    // strcmp는 두 글자 묶음을 비교해서, 완전히 같으면 0을 돌려준다.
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
        // 시킬 일은 없고 PC가 살아 있다는 것만 알리는 명령이다. 받았다는 답만 한다.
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

// 줄 끝의 검사 값("*4A")이 맞는지 본다. 맞으면 줄에서 검사 값을 잘라 내고 true를 돌려준다.
// 검사 값은 * 앞의 모든 글자를 차례로 XOR 한 값을 16진수 두 글자로 적은 것이다.
// 가는 도중에 글자가 하나라도 바뀌면 계산한 값이 달라져서 알아챌 수 있다.
bool removeValidChecksum(char line[]) {
    // 줄에서 *가 있는 칸을 찾는다. 없으면 -1로 남는다.
    int starPosition = -1;
    for (int i = 0; line[i] != '\0'; i++) {
        if (line[i] == '*') {
            starPosition = i;
        }
    }
    if (starPosition == -1) {
        return false;
    }
    // * 앞의 글자를 하나씩 섞어 검사 값을 직접 계산한다. ^= 는 XOR 해서 다시 담는다는 뜻이다.
    byte checksum = 0;
    for (int i = 0; i < starPosition; i++) {
        checksum ^= line[i];
    }
    // 계산한 값을 "4A" 같은 두 글자로 바꿔서, 줄에 붙어 온 글자와 비교한다.
    char expectedText[3];
    sprintf(expectedText, "%02X", checksum);
    if (strcmp(line + starPosition + 1, expectedText) != 0) {
        return false;
    }
    // * 자리에 끝 표시를 넣어, 뒤의 검사 값을 줄에서 잘라 낸다.
    line[starPosition] = '\0';
    return true;
}

// 받은 한 줄("17 TEMP?*5B")에서 검사 값을 확인하고 맨 앞의 요청 번호를 떼어 낸 뒤,
// 나머지를 명령으로 처리한다.
void handleLine(char line[]) {
    // 줄의 몇 번째 글자를 보고 있는지.
    int position = 0;
    requestId = 0;
    // 맨 앞의 숫자 글자들을 하나씩 읽어 번호로 만든다. "17"이면 1, 그다음 1 x 10 + 7 = 17이 된다.
    // 글자 '0'을 빼는 것은 글자 '7'을 숫자 7로 바꾸기 위해서다.
    while (line[position] >= '0' && line[position] <= '9') {
        requestId = requestId * 10 + (line[position] - '0');
        position++;
    }
    // 검사 값이 없거나 틀리면 깨진 줄이다. 내용을 믿을 수 없으니 처리하지 않는다.
    if (!removeValidChecksum(line)) {
        replyError("CHECKSUM");
        return;
    }
    // 깨지지 않은 줄이 왔으니 PC가 살아 있다.
    noteCommandReceived();
    // 숫자가 하나도 없거나 번호 뒤에 빈칸이 없으면 약속한 모양이 아니다.
    if (position == 0 || line[position] != ' ') {
        replyError("FORMAT");
        return;
    }
    // line + 숫자는 "줄의 그 번째 글자부터"라는 뜻이다. 빈칸 다음 글자부터가 명령이다.
    handleCommand(line + position + 1);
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
