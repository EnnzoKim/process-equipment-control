// 상태 표시창(글자 표시창, 16글자 x 2줄): 장비 앞에서 상태를 글자로 보여 준다.
// 윗줄에 챔버 온도, 아랫줄에 설정 온도를 띄운다.
// 뒤에 붙은 검은 판 덕분에 신호 선 두 개(SDA, SCL)만으로 글자를 보낸다.
// 이 방식의 통신은 Uno에서 A4와 A5만 할 수 있다.
// 배선: 표시창 GND → GND, VCC → 5V, SDA → A4, SCL → A5

// 이 파일을 여러 곳에서 불러도 한 번만 읽히게 한다.
#pragma once

// 표시창을 켠다. setup에서 한 번 부른다.
void setupStatusDisplay();

// 정해진 간격이 지났으면 화면의 온도와 설정 온도를 새로 쓴다. loop에서 매번 부른다.
void updateStatusDisplay();
