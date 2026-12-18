// PC로 보내는 줄: 장비가 PC에 보내는 모든 줄(OK, ERROR, EVENT)은 여기를 거친다.
// 줄 끝에 검사 값("*4A")을 붙여서, PC가 가는 도중에 깨진 줄을 알아챌 수 있게 한다.
// 쓰는 법: sendText / sendNumber / sendDecimal로 줄의 내용을 이어 보내고, endLine으로 끝낸다.

// 이 파일을 여러 곳에서 불러도 한 번만 읽히게 한다.
#pragma once

// 글자 묶음을 줄에 이어 보낸다.
void sendText(const char text[]);

// 정수를 줄에 이어 보낸다.
void sendNumber(int number);

// 소수를 소수점 아래 한 자리까지 줄에 이어 보낸다.
void sendDecimal(float number);

// 지금까지 보낸 글자의 검사 값을 붙이고 줄을 끝낸다.
void endLine();
