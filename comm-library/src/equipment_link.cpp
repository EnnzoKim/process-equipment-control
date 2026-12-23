#include "equipment_link.h"

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <mutex>
#include <thread>

#include "serial_port.h"

const std::string PORT_NAME = "COM3";
const int BAUD_RATE = 115200;
const int REPLY_TIMEOUT_MS = 1000;
const int MAX_SEND_COUNT = 5;
const int PING_INTERVAL_MS = 3000;
const int PORT_YIELD_MS = 5;
const int RECONNECT_INTERVAL_MS = 1000;

long long currentTimeMs() {
    auto now = std::chrono::steady_clock::now().time_since_epoch();
    return std::chrono::duration_cast<std::chrono::milliseconds>(now).count();
}

std::atomic<double> latestTemperature = NAN;

std::atomic<int> latestDoorState = DOOR_UNKNOWN;

void storeDoorState(std::string doorText) {
    if (doorText == "OPEN") {
        latestDoorState = DOOR_OPEN;
    } else if (doorText == "CLOSED") {
        latestDoorState = DOOR_CLOSED;
    }
}

std::atomic<bool> heaterOn = false;

std::atomic<int> latestSetpoint = SETPOINT_UNKNOWN;

void storeEventValue(std::string content) {
    const std::string temperatureName = "TEMP ";
    const std::string doorName = "DOOR ";
    const std::string setpointName = "SETPOINT ";
    if (content.rfind(temperatureName, 0) == 0) {
        std::string valueText = content.substr(temperatureName.size());
        latestTemperature = std::atof(valueText.c_str());
    } else if (content.rfind(doorName, 0) == 0) {
        storeDoorState(content.substr(doorName.size()));
    } else if (content.rfind(setpointName, 0) == 0) {
        latestSetpoint = std::atoi(content.substr(setpointName.size()).c_str());
    } else if (content == "HEATER ON") {
        heaterOn = true;
    } else if (content == "HEATER OFF") {
        heaterOn = false;
    }
}

void handleOtherLine(ReceivedLine received) {
    if (received.kind == "EVENT") {
        storeEventValue(received.content);
        std::cout << "  event: " << received.content << std::endl;
    } else {
        std::cout << "  ignored: kind=" << received.kind << std::endl;
    }
}

ReceivedLine waitForReply(int requestId) {
    long long startTimeMs = currentTimeMs();
    while (currentTimeMs() - startTimeMs < REPLY_TIMEOUT_MS) {
        std::string line;
        if (!readSerialLine(line)) {
            continue;
        }
        ReceivedLine received = parseLine(line);
        bool isReply = received.kind == "OK" || received.kind == "ERROR";
        if (isReply && received.requestId == requestId) {
            return received;
        }
        handleOtherLine(received);
    }
    ReceivedLine timedOut;
    timedOut.kind = "TIMEOUT";
    timedOut.requestId = requestId;
    timedOut.content = "";
    return timedOut;
}

std::atomic<bool> connected = false;
std::atomic<int> connectionCount = 0;
std::mutex portMutex;
long long lastPingTimeMs = 0;
int nextRequestId = 1;

bool connectEquipment() {
    if (!openSerialPort(PORT_NAME, BAUD_RATE)) {
        std::cout << "cannot open " << PORT_NAME << std::endl;
        return false;
    }
    std::cout << PORT_NAME << " opened" << std::endl;
    lastPingTimeMs = currentTimeMs();
    connectionCount++;
    connected = true;
    return true;
}

ReceivedLine sendAndWaitForReply(std::string command) {
    int requestId = nextRequestId;
    nextRequestId = nextRequestId + 1;

    std::string commandLine = buildCommandLine(requestId, command);
    ReceivedLine reply;
    for (int sendCount = 1; sendCount <= MAX_SEND_COUNT; sendCount++) {
        std::cout << "send: " << commandLine << " (try " << sendCount << ")" << std::endl;
        writeSerialLine(commandLine);

        reply = waitForReply(requestId);
        std::cout << "reply to " << requestId << ": " << reply.kind << " [" << reply.content
                  << "]" << std::endl;
        if (reply.kind != "TIMEOUT") {
            return reply;
        }
    }
    return reply;
}

void storeStateAfterCommand(std::string command) {
    const std::string setpointCommand = "SETPOINT ";
    if (command == "HEATER ON") {
        heaterOn = true;
    } else if (command == "HEATER OFF" || command == "AUTO OFF") {
        heaterOn = false;
    } else if (command.rfind(setpointCommand, 0) == 0) {
        latestSetpoint = std::atoi(command.substr(setpointCommand.size()).c_str());
    }
}

ReceivedLine sendCommand(std::string command) {
    std::lock_guard<std::mutex> lock(portMutex);
    if (!connected) {
        ReceivedLine disconnected;
        disconnected.kind = "DISCONNECTED";
        disconnected.requestId = 0;
        disconnected.content = "";
        return disconnected;
    }
    ReceivedLine reply = sendAndWaitForReply(command);
    if (reply.kind == "OK") {
        storeStateAfterCommand(command);
    }
    return reply;
}

void reconnect() {
    std::cout << "connection lost, reconnecting..." << std::endl;
    closeSerialPort();
    while (!openSerialPort(PORT_NAME, BAUD_RATE)) {
        std::this_thread::sleep_for(std::chrono::milliseconds(RECONNECT_INTERVAL_MS));
    }
    std::cout << PORT_NAME << " opened again" << std::endl;
    heaterOn = false;
    connectionCount++;
    connected = true;
}

bool isEquipmentConnected() {
    return connected;
}

double getTemperature() {
    return latestTemperature;
}

int getDoorState() {
    return latestDoorState;
}

bool isHeaterOn() {
    return heaterOn;
}

int getSetpoint() {
    return latestSetpoint;
}

int getConnectionCount() {
    return connectionCount;
}

void updateEquipmentLink() {
    {
        std::lock_guard<std::mutex> lock(portMutex);
        std::string line;
        if (readSerialLine(line)) {
            handleOtherLine(parseLine(line));
        }
        if (currentTimeMs() - lastPingTimeMs >= PING_INTERVAL_MS) {
            ReceivedLine reply = sendAndWaitForReply("PING");
            if (reply.kind == "TIMEOUT") {
                connected = false;
                latestTemperature = NAN;
                latestDoorState = DOOR_UNKNOWN;
                latestSetpoint = SETPOINT_UNKNOWN;
            } else {
                ReceivedLine doorReply = sendAndWaitForReply("DOOR?");
                if (doorReply.kind == "OK") {
                    storeDoorState(doorReply.content);
                }
                ReceivedLine setpointReply = sendAndWaitForReply("SETPOINT?");
                if (setpointReply.kind == "OK") {
                    latestSetpoint = std::atoi(setpointReply.content.c_str());
                }
            }
            lastPingTimeMs = currentTimeMs();
        }
    }

    if (!connected) {
        reconnect();
        lastPingTimeMs = currentTimeMs();
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(PORT_YIELD_MS));
}
