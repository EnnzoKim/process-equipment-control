// 설정 온도 손잡이(가변저항): 작업자가 돌려서 목표 온도를 정한다.
// 0V~5V 사이의 전압을 내므로 A로 시작하는 핀으로 읽는다.
// 배선: 바깥 다리 하나 → 5V, 반대쪽 바깥 다리 → GND, 가운데 다리 → A2

// 이 파일을 여러 곳에서 불러도 한 번만 읽히게 한다.
#pragma once

// 켜진 순간의 손잡이 위치를 읽어 둔다. setup에서 한 번 부른다.
void setupSetpointKnob();

// 손잡이를 읽어 설정 온도(섭씨)로 돌려준다.
int readSetpointCelsius();

// 지금 설정 온도를 PC에 알린다.
void reportSetpoint();

// 설정 온도가 직전에 알린 값과 달라졌으면 PC에 알린다. loop에서 매번 부른다.
void reportSetpointChange();
