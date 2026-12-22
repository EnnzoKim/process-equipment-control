#include <chrono>
#include <iostream>

#include "message.h"
#include "serial_port.h"

// 장비가 연결된 포트와 통신 속도. 속도는 펌웨어의 Serial.begin(115200)과 같아야 한다.
const std::string PORT_NAME = "COM3";
const int BAUD_RATE = 115200;
// 명령을 보낸 뒤 대답을 기다리는 최대 시간. 이 시간이 지나면 대답이 안 온 것으로 친다.
const int REPLY_TIMEOUT_MS = 1000;

// 지금 시각을 1000분의 1초 단위 숫자로 돌려준다. Arduino의 millis()와 같은 역할이다.
// 두 번 불러서 뺀 값이 그 사이에 흐른 시간이다.
long long currentTimeMs() {
    auto now = std::chrono::steady_clock::now().time_since_epoch();
    return std::chrono::duration_cast<std::chrono::milliseconds>(now).count();
}

// 장비가 보낸 줄 하나가 다 도착할 때까지 기다렸다가, 해석한 결과를 돌려준다.
ReceivedLine receiveLine() {
    std::string line;
    while (!readSerialLine(line)) {
    }
    return parseLine(line);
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

// 장비가 READY를 보낼 때까지 기다린다.
// 포트를 열면 Uno가 다시 시작하고, 그 전에 보낸 명령은 장비가 받지 못한다.
void waitForReady() {
    while (true) {
        ReceivedLine received = receiveLine();
        if (received.kind == "READY") {
            return;
        }
        printOtherLine(received);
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
ReceivedLine sendCommand(std::string command) {
    int requestId = nextRequestId;
    nextRequestId = nextRequestId + 1;

    std::string commandLine = buildCommandLine(requestId, command);
    std::cout << "send: " << commandLine << std::endl;
    writeSerialLine(commandLine);

    ReceivedLine reply = waitForReply(requestId);
    std::cout << "reply to " << requestId << ": " << reply.kind << " [" << reply.content << "]"
              << std::endl;
    return reply;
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

    // 시간 초과를 눈으로 보려고 일부러 READY 전에 보낸다.
    // 장비가 아직 시작하는 중이라 이 명령은 받지 못하고, 대답도 오지 않는다.
    sendCommand("GREEN ON");

    waitForReady();
    std::cout << "equipment ready" << std::endl;

    sendCommand("GREEN ON");
    sendCommand("TEMP?");
    sendCommand("YELLOW ON");

    // 그 뒤로는 장비가 보내는 소식을 계속 받아서 찍는다. 창을 닫으면 끝난다.
    while (true) {
        printOtherLine(receiveLine());
    }
}
