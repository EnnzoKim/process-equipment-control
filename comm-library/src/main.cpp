#include <iostream>

#include "message.h"
#include "serial_port.h"

// 장비가 연결된 포트와 통신 속도. 속도는 펌웨어의 Serial.begin(115200)과 같아야 한다.
const std::string PORT_NAME = "COM3";
const int BAUD_RATE = 115200;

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

// requestId번 명령의 대답(OK 또는 ERROR)이 올 때까지 기다렸다가 돌려준다.
// 대답은 EVENT와 섞여서 오므로, 번호가 같은 대답만 골라낸다.
ReceivedLine waitForReply(int requestId) {
    while (true) {
        ReceivedLine received = receiveLine();
        bool isReply = received.kind == "OK" || received.kind == "ERROR";
        if (isReply && received.requestId == requestId) {
            return received;
        }
        printOtherLine(received);
    }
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

    waitForReady();
    std::cout << "equipment ready" << std::endl;

    std::string commandLine = buildCommandLine(1, "GREEN ON");
    std::cout << "send: " << commandLine << std::endl;
    writeSerialLine(commandLine);

    ReceivedLine reply = waitForReply(1);
    std::cout << "reply to 1: " << reply.kind << " [" << reply.content << "]" << std::endl;

    // 그 뒤로는 장비가 보내는 소식을 계속 받아서 찍는다. 창을 닫으면 끝난다.
    while (true) {
        printOtherLine(receiveLine());
    }
}
