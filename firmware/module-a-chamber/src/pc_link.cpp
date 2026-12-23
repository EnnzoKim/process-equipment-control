#include <Arduino.h>
#include "pc_link.h"

const int NUMBER_TEXT_SIZE = 12;
byte lineChecksum = 0;

void sendText(const char text[]) {
    for (int i = 0; text[i] != '\0'; i++) {
        Serial.print(text[i]);
        lineChecksum ^= text[i];
    }
}

void sendNumber(int number) {
    char numberText[NUMBER_TEXT_SIZE];
    itoa(number, numberText, 10);
    sendText(numberText);
}

void sendDecimal(float number) {
    char numberText[NUMBER_TEXT_SIZE];
    dtostrf(number, 0, 1, numberText);
    sendText(numberText);
}

void endLine() {
    char checksumText[3];
    sprintf(checksumText, "%02X", lineChecksum);
    Serial.print("*");
    Serial.println(checksumText);
    lineChecksum = 0;
}
