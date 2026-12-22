#include "equipment_link.h"

// PC에서 도는 프로그램은 main 함수에서 시작해서, main이 끝나면 프로그램도 끝난다.
// (Arduino의 setup과 loop는 없다)
int main() {
    if (!connectEquipment()) {
        // 0이 아닌 값을 돌려주면 "문제가 있어서 끝났다"는 뜻이다.
        return 1;
    }

    // 포트를 열면 Uno가 다시 시작해서 처음 몇 번은 듣지 못한다.
    // sendCommand가 다시 보내 주므로, 장비가 깨어나면 대답이 온다.
    sendCommand("GREEN ON");
    sendCommand("TEMP?");
    sendCommand("YELLOW ON");

    // 연결을 유지한다. 창을 닫으면 끝난다.
    while (true) {
        updateEquipmentLink();
    }
}
