#include <iostream>

#include "message.h"
#include "serial_port.h"

// 장비가 연결된 포트와 통신 속도. 속도는 펌웨어의 Serial.begin(115200)과 같아야 한다.
const std::string PORT_NAME = "COM3";
const int BAUD_RATE = 115200;

// 장비가 보낸 줄 하나를 해석해서, 알아낸 내용을 화면에 찍는다.
void printParsedLine(std::string line) {
    ReceivedLine received = parseLine(line);
    // 묶음 안의 값은 점(.)으로 꺼낸다.
    std::cout << line << "  ->  kind=" << received.kind
              << ", requestId=" << received.requestId
              << ", content=[" << received.content << "]" << std::endl;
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

    // 장비가 보내는 줄을 계속 받아서 찍는다. 창을 닫으면 끝난다.
    while (true) {
        std::string line;
        if (readSerialLine(line)) {
            printParsedLine(line);
            // 포트를 열면 Uno가 다시 시작하고, 준비가 끝나면 READY를 보낸다.
            // 그 전에 보낸 명령은 장비가 받지 못하므로 READY를 본 뒤에 보낸다.
            if (parseLine(line).kind == "READY") {
                std::string commandLine = buildCommandLine(1, "GREEN ON");
                std::cout << "send: " << commandLine << std::endl;
                writeSerialLine(commandLine);
            }
        }
    }
}
