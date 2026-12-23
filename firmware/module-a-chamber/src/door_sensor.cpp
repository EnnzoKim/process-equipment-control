#include <Arduino.h>
#include "door_sensor.h"
#include "pc_link.h"

const int DOOR_SENSOR_PIN = A3;
const int DOOR_OPEN_THRESHOLD = 475;
bool previousDoorOpen = false;

void sendDoorEvent(bool doorOpen) {
    if (doorOpen) {
        sendText("EVENT DOOR OPEN");
    } else {
        sendText("EVENT DOOR CLOSED");
    }
    endLine();
}

void setupDoorSensor() {
    previousDoorOpen = isDoorOpen();
    sendDoorEvent(previousDoorOpen);
}

bool isDoorOpen() {
    return analogRead(DOOR_SENSOR_PIN) > DOOR_OPEN_THRESHOLD;
}

void reportDoorChange() {
    bool currentDoorOpen = isDoorOpen();
    if (currentDoorOpen != previousDoorOpen) {
        sendDoorEvent(currentDoorOpen);
        previousDoorOpen = currentDoorOpen;
    }
}
