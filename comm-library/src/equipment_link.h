// 장비와의 연결: 명령을 보내 대답을 받고, 연결이 살아 있는지 지켜본다.
// 메시지 형식(message)과 포트(serial_port)는 이 안에서 쓰므로, 부르는 쪽은 몰라도 된다.

#pragma once

#include <string>

#include "message.h"

// 장비와 연결한다. 연결했으면 true, 못 했으면 false를 돌려준다.
bool connectEquipment();

// 명령 하나를 장비로 보내고, 그 명령의 대답을 받아서 돌려준다.
// 번호와 검사값은 안에서 붙이므로 "GREEN ON" 같은 명령만 주면 된다.
// 대답이 없으면 몇 번 다시 보내고, 끝까지 없으면 kind가 "TIMEOUT"인 결과를 돌려준다.
// 끊겨 있으면 보내지 않고 kind가 "DISCONNECTED"인 결과를 돌려준다.
ReceivedLine sendCommand(std::string command);

// 장비가 보낸 소식을 받고, 때가 되면 PING을 보내고, 끊겼으면 다시 연결한다.
// 연결을 유지하려면 쉬지 않고 반복해서 불러야 한다.
void updateEquipmentLink();

// 지금 연결돼 있으면 true, 끊겨서 다시 연결하는 중이면 false를 돌려준다.
bool isEquipmentConnected();

// 지금까지 포트를 연 횟수를 돌려준다. 값이 늘었으면 그 사이에 장비가 다시 시작한 것이다.
int getConnectionCount();

// 장비가 마지막으로 알려 준 온도(섭씨)를 돌려준다. 아직 모르거나 끊겨 있으면 NAN이다.
double getTemperature();

// 문 상태를 나타내는 숫자. C#의 DoorState와 같아야 한다.
const int DOOR_UNKNOWN = 0;
const int DOOR_OPEN = 1;
const int DOOR_CLOSED = 2;

// 장비가 마지막으로 알려 준 문 상태를 돌려준다. 아직 모르거나 끊겨 있으면 DOOR_UNKNOWN이다.
int getDoorState();

// 히터가 켜져 있으면 true. 장비가 스스로 켜고 끈 것도 반영된다.
// 끊겨 있는 동안의 값은 믿을 수 없으므로 isEquipmentConnected()와 함께 본다.
bool isHeaterOn();

// 목표 온도를 아직 모른다는 뜻의 값. 목표 온도는 20~60이라 겹치지 않는다.
const int SETPOINT_UNKNOWN = -1;

// 지금 목표 온도(섭씨)를 돌려준다. 아직 모르거나 끊겨 있으면 SETPOINT_UNKNOWN이다.
int getSetpoint();
