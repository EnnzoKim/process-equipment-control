#include <iostream>

#include "message.h"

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
    // 장비가 실제로 보냈던 줄들.
    printParsedLine("READY*4B");
    printParsedLine("OK 2*16");
    printParsedLine("OK 4 25.3*2A");
    printParsedLine("ERROR 5 RANGE*32");
    printParsedLine("EVENT DOOR OPEN*4E");
    // 받아들이면 안 되는 줄들: 검사 값이 틀림, 검사 값이 없음, 번호 자리에 글자, 답이 아닌 줄.
    printParsedLine("OK 2*99");
    printParsedLine("OK 2");
    printParsedLine("OK AB*27");
    printParsedLine(buildCommandLine(2, "GREEN ON"));
    // 0을 돌려주면 "문제없이 끝났다"는 뜻이다.
    return 0;
}
