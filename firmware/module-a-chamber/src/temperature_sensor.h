// 챔버 온도 센서: 챔버 안의 온도를 잰다.
// 온도에 따라 저항이 바뀌는 부품이다. 뜨거우면 저항이 작아지고 차가우면 커진다.
// 배선: 5V → 온도 센서 → A0 → 10kΩ 저항 → GND (뜨거울수록 읽은 값이 커진다)
// 핀을 준비할 것이 없어서 setup 함수는 두지 않았다.

// 이 파일을 여러 곳에서 불러도 한 번만 읽히게 한다.
#pragma once

// 온도 센서를 읽어 섭씨 온도로 돌려준다.
float readTemperatureCelsius();

// 지금 온도를 PC에 알린다.
void reportTemperature();

// 정해진 간격마다 온도를 보내는 것을 켜거나 끄고 PC에 알린다. 켜진 직후에는 켜져 있다.
void setTemperatureReport(bool turnOn);

// 마지막으로 보낸 뒤 정해진 간격이 지났으면 온도를 PC에 알린다. loop에서 매번 부른다.
void reportTemperatureIfDue();
