#include <iostream>

#include "message.h"

// PC에서 도는 프로그램은 main 함수에서 시작해서, main이 끝나면 프로그램도 끝난다.
// (Arduino의 setup과 loop는 없다)
int main() {
    // 만든 줄을 화면에 찍어 본다. 장비가 실제로 받아들였던 값과 같아야 한다.
    std::cout << buildCommandLine(2, "GREEN ON") << std::endl;
    std::cout << buildCommandLine(1, "REPORT OFF") << std::endl;
    std::cout << buildCommandLine(1, "PING") << std::endl;
    std::cout << buildCommandLine(5, "SETPOINT 25") << std::endl;
    // 0을 돌려주면 "문제없이 끝났다"는 뜻이다.
    return 0;
}
