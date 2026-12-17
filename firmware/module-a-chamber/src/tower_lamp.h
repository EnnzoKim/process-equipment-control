// 타워 램프: 장비 상태를 초록·노랑·빨강 등으로 보여 준다.
// 배선(세 등 모두 같음): 핀 → 200Ω 저항 → LED 긴 다리, LED 짧은 다리 → GND

// 이 파일을 여러 곳에서 불러도 한 번만 읽히게 한다.
#pragma once

const int GREEN_LAMP_PIN = 4;
const int YELLOW_LAMP_PIN = 7;
const int RED_LAMP_PIN = 8;

// 세 등의 핀을 출력으로 준비한다. setup에서 한 번 부른다.
void setupTowerLamp();

// 등 하나를 켜거나 끄고 PC에 알린다.
void setLamp(int lampPin, const char lampName[], bool turnOn);
