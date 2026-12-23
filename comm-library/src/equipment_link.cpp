#include "equipment_link.h"

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <mutex>
#include <thread>

#include "serial_port.h"

// 장비가 연결된 포트와 통신 속도. 속도는 펌웨어의 Serial.begin(115200)과 같아야 한다.
const std::string PORT_NAME = "COM3";
const int BAUD_RATE = 115200;
// 명령을 보낸 뒤 대답을 기다리는 최대 시간. 이 시간이 지나면 대답이 안 온 것으로 친다.
const int REPLY_TIMEOUT_MS = 1000;
// 대답이 없을 때 같은 명령을 보내 보는 최대 횟수(처음 보낸 것 포함).
// Uno가 다시 시작하는 데 2~3초 걸리므로, 1초씩 기다려 그 시간을 넘길 수 있게 5로 한다.
const int MAX_SEND_COUNT = 5;
// PING을 보내는 간격. 장비는 10초 동안 명령이 없으면 연결이 끊긴 것으로 보므로 그보다 짧게 한다.
const int PING_INTERVAL_MS = 3000;
// 연결을 지키는 스레드가 포트를 놓고 쉬는 시간. 이 사이에 다른 스레드가 명령을 보낸다.
const int PORT_YIELD_MS = 5;
// 연결이 끊긴 뒤 포트를 다시 열어 보는 간격.
const int RECONNECT_INTERVAL_MS = 1000;

// 지금 시각을 1000분의 1초 단위 숫자로 돌려준다. Arduino의 millis()와 같은 역할이다.
// 두 번 불러서 뺀 값이 그 사이에 흐른 시간이다.
long long currentTimeMs() {
    auto now = std::chrono::steady_clock::now().time_since_epoch();
    return std::chrono::duration_cast<std::chrono::milliseconds>(now).count();
}

// 장비가 마지막으로 알려 준 온도(섭씨). 아직 모르면 NAN(숫자가 아님을 뜻하는 특별한 값)이다.
std::atomic<double> latestTemperature = NAN;

// 장비가 마지막으로 알려 준 문 상태. 아직 모르면 DOOR_UNKNOWN이다.
std::atomic<int> latestDoorState = DOOR_UNKNOWN;

// 장비가 보낸 문 상태 글자("OPEN" 또는 "CLOSED")를 숫자로 바꿔 적어 둔다.
void storeDoorState(std::string doorText) {
    if (doorText == "OPEN") {
        latestDoorState = DOOR_OPEN;
    } else if (doorText == "CLOSED") {
        latestDoorState = DOOR_CLOSED;
    }
}

// 히터가 켜져 있는지. PC의 명령으로도, 장비 스스로도 바뀌므로 두 곳에서 모두 여기에 적는다.
std::atomic<bool> heaterOn = false;

// 지금 목표 온도(섭씨). 손잡이로도, PC의 명령으로도 바뀐다. 아직 모르면 SETPOINT_UNKNOWN이다.
std::atomic<int> latestSetpoint = SETPOINT_UNKNOWN;

// 소식에 담긴 값을 꺼내 변수에 적어 둔다. 화면은 이 변수를 읽어 간다.
// 예: content가 "TEMP 25.8"이면 25.8을 적는다.
void storeEventValue(std::string content) {
    const std::string temperatureName = "TEMP ";
    const std::string doorName = "DOOR ";
    const std::string setpointName = "SETPOINT ";
    if (content.rfind(temperatureName, 0) == 0) {
        std::string valueText = content.substr(temperatureName.size());
        // 받은 것은 글자라서, 비교하고 계산할 수 있게 숫자로 바꾼다.
        latestTemperature = std::atof(valueText.c_str());
    } else if (content.rfind(doorName, 0) == 0) {
        storeDoorState(content.substr(doorName.size()));
    } else if (content.rfind(setpointName, 0) == 0) {
        latestSetpoint = std::atoi(content.substr(setpointName.size()).c_str());
    } else if (content == "HEATER ON") {
        // 자동 온도 조절 중에 장비가 스스로 켜고 끈 것이다.
        heaterOn = true;
    } else if (content == "HEATER OFF") {
        heaterOn = false;
    }
}

// 기다리던 대답이 아닌 줄을 처리한다.
// EVENT는 장비가 알아서 보낸 소식이고, 그 밖의 것은 지금은 쓰지 않는 줄이다.
void handleOtherLine(ReceivedLine received) {
    if (received.kind == "EVENT") {
        storeEventValue(received.content);
        std::cout << "  event: " << received.content << std::endl;
    } else {
        std::cout << "  ignored: kind=" << received.kind << std::endl;
    }
}

// requestId번 명령의 대답(OK 또는 ERROR)을 REPLY_TIMEOUT_MS 동안 기다렸다가 돌려준다.
// 대답은 EVENT와 섞여서 오므로, 번호가 같은 대답만 골라낸다.
// 시간 안에 대답이 안 오면 kind가 "TIMEOUT"인 결과를 돌려준다.
ReceivedLine waitForReply(int requestId) {
    long long startTimeMs = currentTimeMs();
    while (currentTimeMs() - startTimeMs < REPLY_TIMEOUT_MS) {
        std::string line;
        if (!readSerialLine(line)) {
            // 아직 한 줄이 안 됐다. 시간이 남았는지 다시 보러 간다.
            continue;
        }
        ReceivedLine received = parseLine(line);
        bool isReply = received.kind == "OK" || received.kind == "ERROR";
        if (isReply && received.requestId == requestId) {
            return received;
        }
        handleOtherLine(received);
    }
    ReceivedLine timedOut;
    timedOut.kind = "TIMEOUT";
    timedOut.requestId = requestId;
    timedOut.content = "";
    return timedOut;
}

// 지금 연결돼 있는지. 연결을 지키는 스레드가 적고, 화면 스레드가 읽는다.
// atomic: 두 스레드가 동시에 읽고 써도 값이 꼬이지 않는 변수.
std::atomic<bool> connected = false;
// 포트를 연 횟수. 늘었으면 장비가 다시 시작해서 램프 등이 모두 꺼졌다는 뜻이다.
std::atomic<int> connectionCount = 0;
// 포트를 한 번에 한 스레드만 쓰게 하는 잠금.
// 두 스레드가 함께 읽으면 한쪽이 다른 쪽의 대답을 가져가 버린다.
std::mutex portMutex;
// 마지막 PING이 끝난 시각.
long long lastPingTimeMs = 0;
// 다음 명령에 붙일 번호. 명령을 보낼 때마다 1씩 올려서 같은 번호가 두 번 쓰이지 않게 한다.
int nextRequestId = 1;

bool connectEquipment() {
    if (!openSerialPort(PORT_NAME, BAUD_RATE)) {
        std::cout << "cannot open " << PORT_NAME << std::endl;
        return false;
    }
    std::cout << PORT_NAME << " opened" << std::endl;
    lastPingTimeMs = currentTimeMs();
    connectionCount++;
    connected = true;
    return true;
}

// 명령을 보내고 대답을 기다린다. portMutex를 잠근 상태에서만 부른다.
ReceivedLine sendAndWaitForReply(std::string command) {
    int requestId = nextRequestId;
    nextRequestId = nextRequestId + 1;

    std::string commandLine = buildCommandLine(requestId, command);
    ReceivedLine reply;
    // 다시 보낼 때도 번호는 그대로 쓴다. 같은 부탁을 한 번 더 말하는 것이기 때문이다.
    for (int sendCount = 1; sendCount <= MAX_SEND_COUNT; sendCount++) {
        std::cout << "send: " << commandLine << " (try " << sendCount << ")" << std::endl;
        writeSerialLine(commandLine);

        reply = waitForReply(requestId);
        std::cout << "reply to " << requestId << ": " << reply.kind << " [" << reply.content
                  << "]" << std::endl;
        if (reply.kind != "TIMEOUT") {
            return reply;
        }
    }
    return reply;
}

// 장비가 받아들인 명령 때문에 히터나 목표 온도가 바뀌었으면 적어 둔다.
void storeStateAfterCommand(std::string command) {
    const std::string setpointCommand = "SETPOINT ";
    if (command == "HEATER ON") {
        heaterOn = true;
    } else if (command == "HEATER OFF" || command == "AUTO OFF") {
        // 펌웨어는 자동 온도 조절을 끌 때 히터도 끄지만, 그때는 EVENT를 보내지 않는다.
        heaterOn = false;
    } else if (command.rfind(setpointCommand, 0) == 0) {
        latestSetpoint = std::atoi(command.substr(setpointCommand.size()).c_str());
    }
}

ReceivedLine sendCommand(std::string command) {
    // 다른 스레드가 포트를 쓰고 있으면 여기서 기다린다. 함수가 끝나면 잠금이 저절로 풀린다.
    std::lock_guard<std::mutex> lock(portMutex);
    if (!connected) {
        // 끊긴 동안 누른 명령을 모아 두었다가 나중에 보내지 않는다. 뒤늦게 움직이면 위험하다.
        ReceivedLine disconnected;
        disconnected.kind = "DISCONNECTED";
        disconnected.requestId = 0;
        disconnected.content = "";
        return disconnected;
    }
    ReceivedLine reply = sendAndWaitForReply(command);
    if (reply.kind == "OK") {
        storeStateAfterCommand(command);
    }
    return reply;
}

// 끊긴 포트를 닫고, 다시 열릴 때까지 RECONNECT_INTERVAL_MS마다 열어 본다.
// 램프나 히터를 끊기기 전 상태로 되돌리지는 않는다. 저절로 다시 켜지면 위험하기 때문이다.
void reconnect() {
    std::cout << "connection lost, reconnecting..." << std::endl;
    closeSerialPort();
    while (!openSerialPort(PORT_NAME, BAUD_RATE)) {
        // 쉬지 않고 열어 보면 컴퓨터만 바쁘므로 잠깐 쉰다. Arduino의 delay()와 같다.
        std::this_thread::sleep_for(std::chrono::milliseconds(RECONNECT_INTERVAL_MS));
    }
    std::cout << PORT_NAME << " opened again" << std::endl;
    // 다시 연결하면 장비도 다시 시작해서 히터가 꺼져 있다.
    heaterOn = false;
    connectionCount++;
    connected = true;
}

bool isEquipmentConnected() {
    return connected;
}

double getTemperature() {
    return latestTemperature;
}

int getDoorState() {
    return latestDoorState;
}

bool isHeaterOn() {
    return heaterOn;
}

int getSetpoint() {
    return latestSetpoint;
}

int getConnectionCount() {
    return connectionCount;
}

void updateEquipmentLink() {
    // 이 중괄호를 벗어나면 잠금이 풀린다.
    {
        std::lock_guard<std::mutex> lock(portMutex);
        std::string line;
        if (readSerialLine(line)) {
            handleOtherLine(parseLine(line));
        }
        if (currentTimeMs() - lastPingTimeMs >= PING_INTERVAL_MS) {
            ReceivedLine reply = sendAndWaitForReply("PING");
            // 여러 번 불러도 대답이 없으면 연결이 끊긴 것으로 본다.
            if (reply.kind == "TIMEOUT") {
                connected = false;
                // 옛 값을 남겨 두면 지금 값으로 착각하므로 모르는 값으로 되돌린다.
                latestTemperature = NAN;
                latestDoorState = DOOR_UNKNOWN;
                latestSetpoint = SETPOINT_UNKNOWN;
            } else {
                // 문과 목표 온도의 소식은 바뀔 때만 오므로, 한 번 놓치면 계속 틀린 채로 남는다. 그래서 가끔 직접 묻는다.
                ReceivedLine doorReply = sendAndWaitForReply("DOOR?");
                if (doorReply.kind == "OK") {
                    storeDoorState(doorReply.content);
                }
                ReceivedLine setpointReply = sendAndWaitForReply("SETPOINT?");
                if (setpointReply.kind == "OK") {
                    latestSetpoint = std::atoi(setpointReply.content.c_str());
                }
            }
            lastPingTimeMs = currentTimeMs();
        }
    }

    if (!connected) {
        reconnect();
        lastPingTimeMs = currentTimeMs();
    }
    // 쉬지 않고 바로 다시 잠그면, 기다리던 다른 스레드가 들어올 틈이 없다.
    std::this_thread::sleep_for(std::chrono::milliseconds(PORT_YIELD_MS));
}
