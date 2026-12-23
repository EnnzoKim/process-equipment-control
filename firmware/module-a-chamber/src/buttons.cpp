#include <Arduino.h>
#include "buttons.h"
#include "pc_link.h"

const int START_BUTTON_PIN = 2;
const int STOP_BUTTON_PIN = 12;
const int EMERGENCY_BUTTON_PIN = 6;
const int RESET_BUTTON_PIN = A1;

int previousStartButtonState = HIGH;
int previousStopButtonState = HIGH;
int previousEmergencyButtonState = HIGH;
int previousResetButtonState = HIGH;

void reportButtonChange(int buttonPin, const char buttonName[], int &previousState) {
    int currentState = digitalRead(buttonPin);
    if (currentState != previousState) {
        sendText("EVENT ");
        sendText(buttonName);
        if (currentState == LOW) {
            sendText(" PRESSED");
        } else {
            sendText(" RELEASED");
        }
        endLine();
        previousState = currentState;
    }
}

void setupButtons() {
    pinMode(START_BUTTON_PIN, INPUT_PULLUP);
    pinMode(STOP_BUTTON_PIN, INPUT_PULLUP);
    pinMode(EMERGENCY_BUTTON_PIN, INPUT_PULLUP);
    pinMode(RESET_BUTTON_PIN, INPUT_PULLUP);
}

void reportButtonChanges() {
    reportButtonChange(START_BUTTON_PIN, "START", previousStartButtonState);
    reportButtonChange(STOP_BUTTON_PIN, "STOP", previousStopButtonState);
    reportButtonChange(EMERGENCY_BUTTON_PIN, "EMERGENCY", previousEmergencyButtonState);
    reportButtonChange(RESET_BUTTON_PIN, "RESET", previousResetButtonState);
}

bool isStartButtonPressed() {
    return digitalRead(START_BUTTON_PIN) == LOW;
}
