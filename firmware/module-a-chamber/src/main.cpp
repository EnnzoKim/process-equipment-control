#include <Arduino.h>

// 타워 램프 초록 등. 배선: 4번 핀 → 200Ω 저항 → LED 긴 다리, LED 짧은 다리 → GND
const int GREEN_LAMP_PIN = 4;
// 타워 램프 노랑 등. 배선은 초록과 같은 방식: 7번 핀 → 200Ω 저항 → LED 긴 다리, LED 짧은 다리 → GND
const int YELLOW_LAMP_PIN = 7;
// 타워 램프 빨강 등. 배선은 초록과 같은 방식: 8번 핀 → 200Ω 저항 → LED 긴 다리, LED 짧은 다리 → GND
const int RED_LAMP_PIN = 8;
// 시작 버튼. 배선: 2번 핀 → 버튼 → GND. 저항은 따로 달지 않고 Uno 안에 있는 풀업 저항을 쓴다.
const int START_BUTTON_PIN = 2;

// 버튼이 바뀐 순간에만 알리려고 직전에 읽은 상태를 기억해 둔다.
// 풀업 배선이라 떼고 있을 때가 HIGH이므로 HIGH에서 시작한다.
int previousStartButtonState = HIGH;

// 정지 버튼. 배선은 시작 버튼과 같은 방식: 12번 핀 → 버튼 → GND
const int STOP_BUTTON_PIN = 12;
int previousStopButtonState = HIGH;

// 비상정지 버튼. 배선은 시작 버튼과 같은 방식: A0 핀 → 버튼 → GND
// A0은 센서 값을 읽는 구역의 핀이지만 버튼 입력으로도 쓸 수 있다. 평범한 숫자 핀을 다 써서 여기를 쓴다.
const int EMERGENCY_BUTTON_PIN = A0;
int previousEmergencyButtonState = HIGH;

// 초기화 버튼. 배선은 시작 버튼과 같은 방식: A1 핀 → 버튼 → GND
const int RESET_BUTTON_PIN = A1;
int previousResetButtonState = HIGH;

// 알람 부저. 전기를 주기만 해서는 "틱" 소리만 나고, 빠르게 켰다 껐다를 반복해 줘야 울리는 종류다.
// 부저는 핀 하나가 낼 수 있는 것보다 전기를 많이 써서, 핀이 직접 켜지 않고 트랜지스터(PN2222A)를 거쳐 켠다.
// 배선: 3번 핀 → 1kΩ 저항 → 트랜지스터 가운데 다리
//       5V → 부저 + 다리, 부저 반대쪽 다리 → 트랜지스터 오른쪽 다리, 트랜지스터 왼쪽 다리 → GND
//       (트랜지스터는 평평한 면을 내 쪽으로 놓고 본 기준)
const int BUZZER_PIN = 3;
// 부저를 울릴 때 1초에 켜고 끄기를 반복하는 횟수. 이 값이 소리의 높낮이가 된다.
const int BUZZER_FREQUENCY_HZ = 2000;

// 가변저항(손으로 돌리는 손잡이). 켜짐/꺼짐이 아니라 0V와 5V 사이의 전압을 내므로 A로 시작하는 핀으로 읽는다.
// 배선: 가변저항 바깥 다리 하나 → 5V, 반대쪽 바깥 다리 → GND, 가운데 다리 → A2 핀
const int POTENTIOMETER_PIN = A2;
// analogRead가 돌려주는 가장 큰 숫자(핀이 5V일 때).
const int ANALOG_READ_MAX = 1023;
// 손잡이를 끝에서 끝까지 돌렸을 때의 설정 온도 범위(섭씨).
const int SETPOINT_MIN_CELSIUS = 20;
const int SETPOINT_MAX_CELSIUS = 60;
// 설정 온도가 바뀐 순간에만 알리려고 직전에 알린 값을 기억해 둔다.
// 나올 수 없는 값(-1)에서 시작해서, 켜진 직후에 지금 설정을 한 번 알리게 한다.
int previousSetpointCelsius = -1;
// 읽은 값은 가만히 둬도 한두 칸씩 흔들린다. 이 폭 이상 움직여야 손잡이를 돌린 것으로 본다.
const int POTENTIOMETER_DEADBAND = 8;
// 흔들림을 걸러 내고 받아들인 손잡이 위치(0~1023).
int steadyPotentiometerValue = 0;

// 손잡이 위치를 읽어 설정 온도로 바꿔 돌려준다.
// 명령으로 물을 때와 바뀌었는지 살필 때 두 곳에서 쓰여서 한 곳에 모았다.
int readSetpointCelsius() {
    // analogRead는 핀의 전압 0V~5V를 숫자 0~1023으로 바꿔 준다.
    int rawValue = analogRead(POTENTIOMETER_PIN);
    if (abs(rawValue - steadyPotentiometerValue) >= POTENTIOMETER_DEADBAND) {
        steadyPotentiometerValue = rawValue;
    }
    // 끝 값에 1씩 더해야 최고 온도도 다른 온도와 같은 폭을 차지한다.
    // (map은 소수점을 버려서, 더하지 않으면 최고 온도는 1023 한 칸에서만 나온다)
    return map(steadyPotentiometerValue, 0, ANALOG_READ_MAX + 1, SETPOINT_MIN_CELSIUS, SETPOINT_MAX_CELSIUS + 1);
}

// 등 하나를 켜거나 끄고, 무엇을 했는지 PC에 알린다.
// 세 등의 처리가 핀과 이름만 다르고 같아서 한 곳에 모았다.
void setLamp(int lampPin, const char lampName[], bool turnOn) {
    if (turnOn) {
        digitalWrite(lampPin, HIGH);
        Serial.print(lampName);
        Serial.println(" ON");
    } else {
        digitalWrite(lampPin, LOW);
        Serial.print(lampName);
        Serial.println(" OFF");
    }
}

// 버튼 하나를 읽고, 직전과 달라졌으면 PC에 알린 뒤 새 상태를 기억한다.
// previousState 앞의 &는 넘겨받은 변수 자체를 고쳐 쓰겠다는 표시다.
// &가 없으면 복사본만 바뀌어서 다음 바퀴에도 직전 값이 그대로 남는다.
void reportButtonChange(int buttonPin, const char buttonName[], int &previousState) {
    int currentState = digitalRead(buttonPin);
    if (currentState != previousState) {
        Serial.print(buttonName);
        // 풀업 배선이라 버튼을 누르면 LOW로 읽힌다.
        if (currentState == LOW) {
            Serial.println(" PRESSED");
        } else {
            Serial.println(" RELEASED");
        }
        previousState = currentState;
    }
}

void setup() {
    pinMode(GREEN_LAMP_PIN, OUTPUT);
    pinMode(YELLOW_LAMP_PIN, OUTPUT);
    pinMode(RED_LAMP_PIN, OUTPUT);
    pinMode(BUZZER_PIN, OUTPUT);
    pinMode(START_BUTTON_PIN, INPUT_PULLUP);
    pinMode(STOP_BUTTON_PIN, INPUT_PULLUP);
    pinMode(EMERGENCY_BUTTON_PIN, INPUT_PULLUP);
    pinMode(RESET_BUTTON_PIN, INPUT_PULLUP);
    // 켜진 순간의 손잡이 위치에서 시작한다.
    steadyPotentiometerValue = analogRead(POTENTIOMETER_PIN);
    Serial.begin(115200);
    Serial.println("READY");
}

void loop() { 
    if (Serial.available() > 0) { 
        char command = Serial.read();

        if (command == 'G') { 
            setLamp(GREEN_LAMP_PIN, "GREEN", true);
        } else if (command == 'g') { 
            setLamp(GREEN_LAMP_PIN, "GREEN", false);
        } else if (command == 'Y') {
            setLamp(YELLOW_LAMP_PIN, "YELLOW", true);
        } else if (command == 'y') {
            setLamp(YELLOW_LAMP_PIN, "YELLOW", false);
        } else if (command == 'R') {
            setLamp(RED_LAMP_PIN, "RED", true);
        } else if (command == 'r') {
            setLamp(RED_LAMP_PIN, "RED", false);
        } else if (command == 'Z') {
            tone(BUZZER_PIN, BUZZER_FREQUENCY_HZ);
            Serial.println("BUZZER ON");
        } else if (command == 'z') {
            noTone(BUZZER_PIN);
            Serial.println("BUZZER OFF");
        } else if (command == 'P') {
            Serial.print("SETPOINT ");
            Serial.println(readSetpointCelsius());
        } else if (command == 'B') {
            // 풀업 배선이라 버튼을 누르면 핀이 GND에 이어져 LOW로 읽힌다.
            if (digitalRead(START_BUTTON_PIN) == LOW) {
                Serial.println("START PRESSED");
            } else {
                Serial.println("START RELEASED");
            }
        } else { 
            Serial.println("UNKNOWN");
        }
    }

    reportButtonChange(START_BUTTON_PIN, "START", previousStartButtonState);
    reportButtonChange(STOP_BUTTON_PIN, "STOP", previousStopButtonState);
    reportButtonChange(EMERGENCY_BUTTON_PIN, "EMERGENCY", previousEmergencyButtonState);
    reportButtonChange(RESET_BUTTON_PIN, "RESET", previousResetButtonState);

    int currentSetpointCelsius = readSetpointCelsius();
    if (currentSetpointCelsius != previousSetpointCelsius) {
        Serial.print("SETPOINT ");
        Serial.println(currentSetpointCelsius);
        previousSetpointCelsius = currentSetpointCelsius;
    }
}