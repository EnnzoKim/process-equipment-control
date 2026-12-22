// 시리얼 포트: USB로 연결된 장비(Uno)와 글자를 주고받는 통로.
// 시리얼 모니터(pio device monitor)가 하던 일을 이 프로그램이 직접 한다.
// 포트는 한 번에 프로그램 하나만 열 수 있다. 시리얼 모니터가 열려 있으면 여기서 열지 못한다.

// 이 파일을 여러 곳에서 불러도 한 번만 읽히게 한다.
#pragma once

#include <string>

// 포트를 연다. 열었으면 true, 못 열었으면 false를 돌려준다.
// 예: openSerialPort("COM3", 115200). 속도는 펌웨어의 Serial.begin 값과 같아야 한다.
bool openSerialPort(std::string portName, int baudRate);

// 장비가 보낸 한 줄이 다 도착했으면 line에 담고 true를 돌려준다(엔터는 뺀다).
// 아직 한 줄이 안 됐으면 잠깐 기다려 보고 false를 돌려준다. 반복해서 부르며 쓴다.
bool readSerialLine(std::string& line);

// 한 줄을 장비로 보낸다. 줄 끝의 엔터는 이 함수가 붙인다.
// 다 보냈으면 true, 못 보냈으면 false를 돌려준다.
bool writeSerialLine(std::string line);

// 포트를 닫는다.
void closeSerialPort();
