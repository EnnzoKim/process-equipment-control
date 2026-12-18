// 조작 버튼: 작업자가 누르는 시작·정지·비상정지·초기화 버튼.
// 배선(네 버튼 모두 같음): 핀 → 버튼 → GND. 저항은 Uno 안의 풀업 저항을 쓴다.

// 이 파일을 여러 곳에서 불러도 한 번만 읽히게 한다.
#pragma once

// 네 버튼의 핀을 입력으로 준비한다. setup에서 한 번 부른다.
void setupButtons();

// 네 버튼을 읽고, 직전과 달라진 것이 있으면 PC에 알린다. loop에서 매번 부른다.
void reportButtonChanges();

// 시작 버튼이 지금 눌려 있으면 true를 돌려준다.
bool isStartButtonPressed();
