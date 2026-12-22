#include <chrono>
#include <iostream>
#include <thread>

#include "message.h"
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
// 연결이 끊긴 뒤 포트를 다시 열어 보는 간격.
const int RECONNECT_INTERVAL_MS = 1000;

// 지금 시각을 1000분의 1초 단위 숫자로 돌려준다. Arduino의 millis()와 같은 역할이다.
// 두 번 불러서 뺀 값이 그 사이에 흐른 시간이다.
long long currentTimeMs() {
    auto now = std::chrono::steady_clock::now().time_since_epoch();
    return std::chrono::duration_cast<std::chrono::milliseconds>(now).count();
}

// 기다리던 대답이 아닌 줄을 화면에 찍는다.
// EVENT는 장비가 알아서 보낸 소식이고, 그 밖의 것은 지금은 쓰지 않는 줄이다.
void printOtherLine(ReceivedLine received) {
    if (received.kind == "EVENT") {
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
        printOtherLine(received);
    }
    ReceivedLine timedOut;
    timedOut.kind = "TIMEOUT";
    timedOut.requestId = requestId;
    timedOut.content = "";
    return timedOut;
}

// 다음 명령에 붙일 번호. 명령을 보낼 때마다 1씩 올려서 같은 번호가 두 번 쓰이지 않게 한다.
int nextRequestId = 1;

// 명령 하나를 장비로 보내고, 그 명령의 대답을 받아서 돌려준다.
// 번호와 검사값은 여기서 붙이므로, 부르는 쪽은 "GREEN ON" 같은 명령만 주면 된다.
// 대답이 없으면 MAX_SEND_COUNT번까지 다시 보내고, 끝까지 없으면 "TIMEOUT"을 돌려준다.
ReceivedLine sendCommand(std::string command) {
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
}

// PC에서 도는 프로그램은 main 함수에서 시작해서, main이 끝나면 프로그램도 끝난다.
// (Arduino의 setup과 loop는 없다)
int main() {
    if (!openSerialPort(PORT_NAME, BAUD_RATE)) {
        std::cout << "cannot open " << PORT_NAME << std::endl;
        // 0이 아닌 값을 돌려주면 "문제가 있어서 끝났다"는 뜻이다.
        return 1;
    }
    std::cout << PORT_NAME << " opened" << std::endl;

    // 포트를 열면 Uno가 다시 시작해서 처음 몇 번은 듣지 못한다.
    // sendCommand가 다시 보내 주므로, 장비가 깨어나면 대답이 온다.
    sendCommand("GREEN ON");
    sendCommand("TEMP?");
    sendCommand("YELLOW ON");

    // 그 뒤로는 소식을 받아서 찍고, 때가 되면 PING을 보낸다. 창을 닫으면 끝난다.
    long long lastPingTimeMs = currentTimeMs();
    while (true) {
        std::string line;
        if (readSerialLine(line)) {
            printOtherLine(parseLine(line));
        }
        if (currentTimeMs() - lastPingTimeMs >= PING_INTERVAL_MS) {
            ReceivedLine reply = sendCommand("PING");
            // 여러 번 불러도 대답이 없으면 연결이 끊긴 것으로 본다.
            if (reply.kind == "TIMEOUT") {
                reconnect();
            }
            lastPingTimeMs = currentTimeMs();
        }
    }
}
