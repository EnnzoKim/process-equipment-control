#include <Arduino.h>
#include "door_sensor.h"

const int DOOR_SENSOR_PIN = A3;
// 읽은 값이 이보다 크면 문이 열린 것으로 본다.
// 재 보니 열었을 때 약 661, 덮었을 때 약 290이어서 그 가운데로 잡았다. 방 밝기가 달라지면 다시 재야 한다.
const int DOOR_OPEN_THRESHOLD = 475;
// 직전에 알린 문 상태. 바뀐 순간에만 알리려고 기억한다.
bool previousDoorOpen = false;

// 넘겨받은 문 상태를 PC에 보낸다.
void sendDoorState(bool doorOpen) {
    if (doorOpen) {
        Serial.println("DOOR OPEN");
    } else {
        Serial.println("DOOR CLOSED");
    }
}

void setupDoorSensor() {
    previousDoorOpen = isDoorOpen();
    // 시켜서 한 답이 아니라 장비가 스스로 알리는 것이라 앞에 EVENT를 붙인다.
    Serial.print("EVENT ");
    sendDoorState(previousDoorOpen);
}

// 조도센서가 기준보다 밝으면 문이 열린 것이다.
bool isDoorOpen() {
    return analogRead(DOOR_SENSOR_PIN) > DOOR_OPEN_THRESHOLD;
}

void reportDoor() {
    sendDoorState(isDoorOpen());
}

void reportDoorChange() {
    bool currentDoorOpen = isDoorOpen();
    if (currentDoorOpen != previousDoorOpen) {
        Serial.print("EVENT ");
        sendDoorState(currentDoorOpen);
        previousDoorOpen = currentDoorOpen;
    }
}
