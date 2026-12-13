#include <Arduino.h>

// 타워 램프 초록 등. 배선: 4번 핀 → 200Ω 저항 → LED 긴 다리, LED 짧은 다리 → GND
const int GREEN_LAMP_PIN = 4;

void setup() { 
    pinMode(GREEN_LAMP_PIN, OUTPUT);
    Serial.begin(115200);
    Serial.println("READY");
}

void loop() { 
    if (Serial.available() > 0) { 
        char command = Serial.read();

        if (command == '1') { 
            digitalWrite(GREEN_LAMP_PIN, HIGH);
            Serial.println("GREEN ON");
        } else if (command == '0') { 
            digitalWrite(GREEN_LAMP_PIN, LOW);
            Serial.println("GREEN OFF");
        } else { 
            Serial.println("UNKNOWN");
        }
    }
}