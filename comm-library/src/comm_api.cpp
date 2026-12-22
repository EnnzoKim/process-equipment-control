// C# 화면 프로그램이 부르는 창구. 이 파일의 함수만 DLL 밖에서 보인다.
// extern "C": 함수 이름을 적은 그대로 내보낸다. 없으면 C++가 이름을 바꿔서 C#이 찾지 못한다.
// __declspec(dllexport): 이 함수를 DLL 밖에서 쓸 수 있게 한다.

#include "equipment_link.h"

// 장비와 연결한다. 연결했으면 1, 못 했으면 0을 돌려준다.
// C++와 C#은 bool의 크기가 달라서, 크기가 같은 int로 주고받는다.
extern "C" __declspec(dllexport) int ConnectEquipment() {
    if (connectEquipment()) {
        return 1;
    }
    return 0;
}

// 소식을 받고, 때가 되면 PING을 보내고, 끊겼으면 다시 연결한다.
// 연결한 뒤에는 쉬지 않고 반복해서 불러야 한다.
extern "C" __declspec(dllexport) void UpdateEquipmentLink() {
    updateEquipmentLink();
}

// 지금 연결돼 있으면 1, 끊겨서 다시 연결하는 중이면 0을 돌려준다.
extern "C" __declspec(dllexport) int IsEquipmentConnected() {
    if (isEquipmentConnected()) {
        return 1;
    }
    return 0;
}
