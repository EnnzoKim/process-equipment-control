// 문 센서(조도센서): 챔버 문이 열렸는지 알아낸다.
// 조도센서는 밝으면 저항이 작아지고 어두우면 커진다. 문을 닫으면 어두워지는 것으로 문 상태를 안다.
// 배선: 5V → 조도센서 → A3 → 10kΩ 저항 → GND (밝을수록 읽은 값이 커진다)

// 이 파일을 여러 곳에서 불러도 한 번만 읽히게 한다.
#pragma once

// 켜진 직후의 문 상태를 PC에 한 번 알리고, 그 상태에서 시작한다.
// PC에 글자를 보내므로 setup에서 Serial.begin 뒤에 부른다.
void setupDoorSensor();

// 문이 열려 있으면 true를 돌려준다.
bool isDoorOpen();

// 지금 문 상태를 PC에 알린다.
void reportDoor();

// 문 상태가 직전에 알린 것과 달라졌으면 PC에 알린다. loop에서 매번 부른다.
void reportDoorChange();
