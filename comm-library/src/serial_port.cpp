#include "serial_port.h"

#include <windows.h>

const int READ_WAIT_MS = 50;
const int READ_BUFFER_SIZE = 64;

HANDLE portHandle = INVALID_HANDLE_VALUE;
std::string receivedText;

bool openSerialPort(std::string portName, int baudRate) {
    std::string portPath = "\\\\.\\" + portName;
    portHandle = CreateFileA(portPath.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr,
                             OPEN_EXISTING, 0, nullptr);
    if (portHandle == INVALID_HANDLE_VALUE) {
        return false;
    }

    DCB settings = {};
    settings.DCBlength = sizeof(settings);
    GetCommState(portHandle, &settings);
    settings.BaudRate = baudRate;
    settings.ByteSize = 8;
    settings.Parity = NOPARITY;
    settings.StopBits = ONESTOPBIT;
    settings.fDtrControl = DTR_CONTROL_ENABLE;
    if (!SetCommState(portHandle, &settings)) {
        closeSerialPort();
        return false;
    }

    COMMTIMEOUTS timeouts = {};
    timeouts.ReadIntervalTimeout = MAXDWORD;
    timeouts.ReadTotalTimeoutMultiplier = MAXDWORD;
    timeouts.ReadTotalTimeoutConstant = READ_WAIT_MS;
    SetCommTimeouts(portHandle, &timeouts);

    PurgeComm(portHandle, PURGE_RXCLEAR);

    receivedText = "";
    return true;
}

bool takeLineFromReceivedText(std::string& line) {
    size_t lineEndPosition = receivedText.find('\n');
    if (lineEndPosition == std::string::npos) {
        return false;
    }
    line = receivedText.substr(0, lineEndPosition);
    receivedText = receivedText.substr(lineEndPosition + 1);
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    return true;
}

bool readSerialLine(std::string& line) {
    if (takeLineFromReceivedText(line)) {
        return true;
    }
    char readBuffer[READ_BUFFER_SIZE];
    DWORD readCount = 0;
    if (ReadFile(portHandle, readBuffer, READ_BUFFER_SIZE, &readCount, nullptr)) {
        receivedText.append(readBuffer, readCount);
    }
    return takeLineFromReceivedText(line);
}

bool writeSerialLine(std::string line) {
    std::string textToSend = line + "\n";
    DWORD writtenCount = 0;
    if (!WriteFile(portHandle, textToSend.c_str(), (DWORD)textToSend.size(), &writtenCount,
                   nullptr)) {
        return false;
    }
    return writtenCount == textToSend.size();
}

void closeSerialPort() {
    if (portHandle != INVALID_HANDLE_VALUE) {
        CloseHandle(portHandle);
        portHandle = INVALID_HANDLE_VALUE;
    }
}
