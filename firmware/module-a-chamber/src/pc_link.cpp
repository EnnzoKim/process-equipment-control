#include <Arduino.h>
#include "pc_link.h"

// 숫자를 글자로 바꿔 담아 둘 칸 수. "-32768"이나 "-123.4"가 끝 표시와 함께 들어가는 크기다.
const int NUMBER_TEXT_SIZE = 12;
// 이번 줄에서 지금까지 보낸 글자를 모두 XOR 한 값. 받는 쪽(PC)도 같은 계산을 해서 비교한다.
byte lineChecksum = 0;

void sendText(const char text[]) {
    for (int i = 0; text[i] != '\0'; i++) {
        Serial.print(text[i]);
        lineChecksum ^= text[i];
    }
}

void sendNumber(int number) {
    // 검사 값은 글자로 계산하므로, 숫자를 먼저 글자로 바꾼 뒤 보낸다.
    char numberText[NUMBER_TEXT_SIZE];
    itoa(number, numberText, 10);
    sendText(numberText);
}

void sendDecimal(float number) {
    char numberText[NUMBER_TEXT_SIZE];
    // 소수를 글자로 바꾼다. 뒤의 1이 소수점 아래 자릿수다.
    dtostrf(number, 0, 1, numberText);
    sendText(numberText);
}

void endLine() {
    char checksumText[3];
    sprintf(checksumText, "%02X", lineChecksum);
    Serial.print("*");
    Serial.println(checksumText);
    // 다음 줄은 처음부터 다시 계산한다.
    lineChecksum = 0;
}
