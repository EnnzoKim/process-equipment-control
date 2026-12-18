// 설정 온도: 챔버를 몇 도로 맞출지 정한 목표 온도.
// 작업자가 손잡이(가변저항)를 돌려서 정하거나, PC가 숫자를 보내서 정한다.
// 둘 중 마지막으로 바꾼 쪽의 값을 따른다.
// 손잡이는 0V~5V 사이의 전압을 내므로 A로 시작하는 핀으로 읽는다.
// 배선: 바깥 다리 하나 → 5V, 반대쪽 바깥 다리 → GND, 가운데 다리 → A2

// 이 파일을 여러 곳에서 불러도 한 번만 읽히게 한다.
#pragma once

// 켜진 순간의 손잡이 위치를 설정 온도로 삼는다. setup에서 한 번 부른다.
void setupSetpointKnob();

// 지금의 설정 온도(섭씨)를 돌려준다. 손잡이를 돌렸으면 그 값으로 바꾼 뒤 돌려준다.
int readSetpointCelsius();

// PC가 보낸 값으로 설정 온도를 바꾼다.
// 범위 안이라 바꿨으면 true, 범위를 벗어나 바꾸지 않았으면 false를 돌려준다.
bool setSetpointCelsius(int celsius);

// 지금 설정 온도를 PC에 알린다.
void reportSetpoint();

// 설정 온도가 직전에 알린 값과 달라졌으면 PC에 알린다. loop에서 매번 부른다.
void reportSetpointChange();
