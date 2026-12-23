#include "equipment_link.h"

extern "C" __declspec(dllexport) int ConnectEquipment() {
    if (connectEquipment()) {
        return 1;
    }
    return 0;
}

extern "C" __declspec(dllexport) void UpdateEquipmentLink() {
    updateEquipmentLink();
}

extern "C" __declspec(dllexport) int IsEquipmentConnected() {
    if (isEquipmentConnected()) {
        return 1;
    }
    return 0;
}

extern "C" __declspec(dllexport) int GetConnectionCount() {
    return getConnectionCount();
}

extern "C" __declspec(dllexport) double GetTemperature() {
    return getTemperature();
}

extern "C" __declspec(dllexport) int GetDoorState() {
    return getDoorState();
}

extern "C" __declspec(dllexport) int IsHeaterOn() {
    if (isHeaterOn()) {
        return 1;
    }
    return 0;
}

extern "C" __declspec(dllexport) int GetSetpoint() {
    return getSetpoint();
}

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
