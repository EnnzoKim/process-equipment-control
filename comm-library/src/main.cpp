#include <iostream>

// PC에서 도는 프로그램은 main 함수에서 시작해서, main이 끝나면 프로그램도 끝난다.
// (Arduino의 setup과 loop는 없다)
int main() {
    // std::cout은 화면(콘솔 창)에 글자를 내보낸다. Arduino의 Serial.println과 같은 자리다.
    std::cout << "comm_console started" << std::endl;
    // 0을 돌려주면 "문제없이 끝났다"는 뜻이다.
    return 0;
}
