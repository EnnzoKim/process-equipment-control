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

// 지금까지 포트를 연 횟수. 값이 늘었으면 그 사이에 장비가 다시 시작한 것이다.
extern "C" __declspec(dllexport) int GetConnectionCount() {
    return getConnectionCount();
}

// 장비가 마지막으로 알려 준 온도(섭씨). 아직 모르거나 끊겨 있으면 NAN이다.
extern "C" __declspec(dllexport) double GetTemperature() {
    return getTemperature();
}

// 장비가 마지막으로 알려 준 문 상태. 0: 모름, 1: 열림, 2: 닫힘
extern "C" __declspec(dllexport) int GetDoorState() {
    return getDoorState();
}

// 히터가 켜져 있으면 1, 꺼져 있으면 0. 장비가 스스로 켜고 끈 것도 반영된다.
extern "C" __declspec(dllexport) int IsHeaterOn() {
    if (isHeaterOn()) {
        return 1;
    }
    return 0;
}

// 지금 목표 온도(섭씨). 아직 모르거나 끊겨 있으면 -1이다.
extern "C" __declspec(dllexport) int GetSetpoint() {
    return getSetpoint();
}

// 명령 하나를 보내고 결과를 숫자로 돌려준다. 숫자의 뜻은 C#의 CommandResult와 같아야 한다.
// 0: 성공(OK), 1: 장비가 거절(ERROR), 2: 대답 없음(TIMEOUT), 3: 끊겨 있어서 보내지 않음
extern "C" __declspec(dllexport) int SendCommand(const char* command) {
    ReceivedLine reply = sendCommand(command);
    if (reply.kind == "OK") {
        return 0;
    }
    if (reply.kind == "ERROR") {
        return 1;
    }
    if (reply.kind == "TIMEOUT") {
        return 2;
    }
    return 3;
}
