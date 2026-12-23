#pragma once

#include <string>

bool openSerialPort(std::string portName, int baudRate);

bool readSerialLine(std::string& line);

bool writeSerialLine(std::string line);

void closeSerialPort();
