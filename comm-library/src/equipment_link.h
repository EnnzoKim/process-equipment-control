#pragma once

#include <string>

#include "message.h"

bool connectEquipment();

ReceivedLine sendCommand(std::string command);

void updateEquipmentLink();

bool isEquipmentConnected();

int getConnectionCount();

double getTemperature();

const int DOOR_UNKNOWN = 0;
const int DOOR_OPEN = 1;
const int DOOR_CLOSED = 2;

int getDoorState();

bool isHeaterOn();

const int SETPOINT_UNKNOWN = -1;

int getSetpoint();
