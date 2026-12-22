#include "serial_port.h"

// 윈도우가 제공하는 기능(포트 열기, 읽기 등)을 쓰기 위해 불러온다.
#include <windows.h>

// 글자가 오기를 한 번에 기다리는 최대 시간. 이 시간 안에 아무것도 안 오면 빈손으로 돌아온다.
const int READ_WAIT_MS = 50;
// 한 번에 읽어 올 수 있는 최대 글자 수.
const int READ_BUFFER_SIZE = 64;

// 열어 둔 포트를 가리키는 손잡이. 윈도우는 열린 포트나 파일을 이 값으로 구분한다.
HANDLE portHandle = INVALID_HANDLE_VALUE;
// 도착했지만 아직 한 줄이 되지 못한 글자들을 모아 두는 곳.
std::string receivedText;

bool openSerialPort(std::string portName, int baudRate) {
    // 윈도우에서 포트의 정식 이름은 앞에 \\.\ 가 붙는다. (코드에서는 \를 \\로 적는다)
    std::string portPath = "\\\\.\\" + portName;
    portHandle = CreateFileA(portPath.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr,
                             OPEN_EXISTING, 0, nullptr);
    if (portHandle == INVALID_HANDLE_VALUE) {
        return false;
    }

    // 통신 설정을 장비와 맞춘다: 속도, 글자 하나에 8비트, 패리티 없음, 정지 비트 1개.
    DCB settings = {};
    settings.DCBlength = sizeof(settings);
    GetCommState(portHandle, &settings);
    settings.BaudRate = baudRate;
    settings.ByteSize = 8;
    settings.Parity = NOPARITY;
    settings.StopBits = ONESTOPBIT;
    // DTR 신호를 켠다. Uno는 이 신호가 켜지는 순간 다시 시작해서 READY를 보낸다.
    settings.fDtrControl = DTR_CONTROL_ENABLE;
    if (!SetCommState(portHandle, &settings)) {
        // 설정을 못 맞추면 글자가 깨져서 들어오므로, 열지 못한 것으로 친다.
        closeSerialPort();
        return false;
    }

    // 읽을 때 글자가 있으면 바로 돌아오고, 없으면 READ_WAIT_MS까지만 기다리게 한다.
    // 이렇게 하지 않으면 글자가 올 때까지 프로그램이 멈춰 있게 된다.
    COMMTIMEOUTS timeouts = {};
    timeouts.ReadIntervalTimeout = MAXDWORD;
    timeouts.ReadTotalTimeoutMultiplier = MAXDWORD;
    timeouts.ReadTotalTimeoutConstant = READ_WAIT_MS;
    SetCommTimeouts(portHandle, &timeouts);

    // 포트를 열기 전에 장비가 보내서 윈도우가 쌓아 둔 옛 글자를 버린다.
    // 버리지 않으면 예전 줄과 중간이 잘린 줄이 먼저 쏟아져 나온다.
    PurgeComm(portHandle, PURGE_RXCLEAR);

    receivedText = "";
    return true;
}

// 모아 둔 글자에 한 줄(엔터까지)이 들어 있으면 떼어 내 line에 담고 true를 돌려준다.
bool takeLineFromReceivedText(std::string& line) {
    size_t lineEndPosition = receivedText.find('\n');
    if (lineEndPosition == std::string::npos) {
        return false;
    }
    line = receivedText.substr(0, lineEndPosition);
    receivedText = receivedText.substr(lineEndPosition + 1);
    // 장비는 줄 끝에 '\r'과 '\n'을 함께 보낸다. 남아 있는 '\r'을 떼어 낸다.
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    return true;
}

bool readSerialLine(std::string& line) {
    // 이미 받아 둔 글자에 한 줄이 있으면 그것부터 돌려준다.
    if (takeLineFromReceivedText(line)) {
        return true;
    }
    // 새로 도착한 글자를 읽어 와서 뒤에 이어 붙인다. 글자는 줄 단위가 아니라 조각조각 도착한다.
    char readBuffer[READ_BUFFER_SIZE];
    DWORD readCount = 0;
    if (ReadFile(portHandle, readBuffer, READ_BUFFER_SIZE, &readCount, nullptr)) {
        receivedText.append(readBuffer, readCount);
    }
    return takeLineFromReceivedText(line);
}

bool writeSerialLine(std::string line) {
    // 장비는 엔터를 만나야 한 줄이 끝났다고 보고 명령을 처리한다.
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
