#include <Arduino.h>

// ── 타워 램프 ──
// 배선(세 등 모두 같음): 핀 → 200Ω 저항 → LED 긴 다리, LED 짧은 다리 → GND
const int GREEN_LAMP_PIN = 4;
const int YELLOW_LAMP_PIN = 7;
const int RED_LAMP_PIN = 8;

// ── 조작 버튼 ──
// 배선(네 버튼 모두 같음): 핀 → 버튼 → GND. 저항은 Uno 안의 풀업 저항을 쓴다.
// A0, A1은 센서용 핀이지만 숫자 핀이 모자라서 버튼에 쓴다.
const int START_BUTTON_PIN = 2;
const int STOP_BUTTON_PIN = 12;
const int EMERGENCY_BUTTON_PIN = A0;
const int RESET_BUTTON_PIN = A1;

// 바뀐 순간에만 알리려고 직전 상태를 기억한다. 풀업이라 떼고 있을 때가 HIGH다.
int previousStartButtonState = HIGH;
int previousStopButtonState = HIGH;
int previousEmergencyButtonState = HIGH;
int previousResetButtonState = HIGH;

// ── 알람 부저 ──
// 켜 두기만 하면 "틱" 소리만 나고, 빠르게 켰다 껐다 해야 울리는 종류다.
// 핀이 낼 수 있는 것보다 전류를 많이 써서 트랜지스터(PN2222A)를 거쳐 켠다.
// 배선: 3번 핀 → 1kΩ 저항 → 트랜지스터 가운데 다리
//       5V → 부저 (+), 부저 (−) → 트랜지스터 오른쪽 다리, 왼쪽 다리 → GND
//       (다리 위치는 트랜지스터의 평평한 면을 마주 본 기준)
const int BUZZER_PIN = 3;
// 1초에 켰다 껐다 하는 횟수. 소리의 높낮이가 된다.
const int BUZZER_FREQUENCY_HZ = 2000;

// ── 설정 온도 손잡이(가변저항) ──
// 0V~5V 사이의 전압을 내므로 A로 시작하는 핀으로 읽는다.
// 배선: 바깥 다리 하나 → 5V, 반대쪽 바깥 다리 → GND, 가운데 다리 → A2
const int POTENTIOMETER_PIN = A2;
// analogRead가 돌려주는 가장 큰 값(핀이 5V일 때).
const int ANALOG_READ_MAX = 1023;
// 손잡이 양 끝의 설정 온도(섭씨).
const int SETPOINT_MIN_CELSIUS = 20;
const int SETPOINT_MAX_CELSIUS = 60;
// 읽은 값은 가만히 둬도 한두 칸씩 흔들린다. 이 폭 이상 움직여야 손잡이를 돌린 것으로 본다.
const int POTENTIOMETER_DEADBAND = 8;
// 흔들림을 걸러 내고 받아들인 손잡이 위치(0~1023).
int steadyPotentiometerValue = 0;
// 직전에 알린 설정 온도. 나올 수 없는 값에서 시작해, 켜진 직후 한 번 알리게 한다.
int previousSetpointCelsius = -1;

// ── 문 센서(조도센서) ──
// 조도센서는 밝으면 저항이 작아지고 어두우면 커진다. 문을 닫으면 어두워지는 것으로 문 상태를 안다.
// 배선: 5V → 조도센서 → A3 → 10kΩ 저항 → GND (밝을수록 읽은 값이 커진다)
const int DOOR_SENSOR_PIN = A3;
// 읽은 값이 이보다 크면 문이 열린 것으로 본다.
// 재 보니 열었을 때 약 661, 덮었을 때 약 290이어서 그 가운데로 잡았다. 방 밝기가 달라지면 다시 재야 한다.
const int DOOR_OPEN_THRESHOLD = 475;
// 직전에 알린 문 상태. 바뀐 순간에만 알리려고 기억한다.
bool previousDoorOpen = false;

// 조도센서가 기준보다 밝으면 문이 열린 것이다.
bool isDoorOpen() {
    return analogRead(DOOR_SENSOR_PIN) > DOOR_OPEN_THRESHOLD;
}

// 문 상태를 PC에 알린다.
void reportDoor(bool doorOpen) {
    if (doorOpen) {
        Serial.println("DOOR OPEN");
    } else {
        Serial.println("DOOR CLOSED");
    }
}

// ── 챔버 온도 센서 ──
// 온도에 따라 저항이 바뀌는 부품이다. 뜨거우면 저항이 작아지고 차가우면 커진다.
// 배선: 5V → 온도 센서 → A4 → 10kΩ 저항 → GND (뜨거울수록 읽은 값이 커진다)
const int TEMPERATURE_SENSOR_PIN = A4;

// 손잡이를 읽어 설정 온도로 돌려준다.
int readSetpointCelsius() {
    int rawValue = analogRead(POTENTIOMETER_PIN);
    if (abs(rawValue - steadyPotentiometerValue) >= POTENTIOMETER_DEADBAND) {
        steadyPotentiometerValue = rawValue;
    }
    // 끝 값에 1씩 더해야 최고 온도도 다른 온도와 같은 폭을 차지한다.
    // (map은 소수점을 버려서, 더하지 않으면 최고 온도는 1023 한 칸에서만 나온다)
    return map(steadyPotentiometerValue, 0, ANALOG_READ_MAX + 1, SETPOINT_MIN_CELSIUS, SETPOINT_MAX_CELSIUS + 1);
}

// 등 하나를 켜거나 끄고 PC에 알린다.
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

// 버튼을 읽고, 직전과 달라졌으면 PC에 알린다.
// &는 넘겨받은 변수 자체를 고친다는 표시다. 없으면 복사본만 바뀌어 직전 값이 남는다.
void reportButtonChange(int buttonPin, const char buttonName[], int &previousState) {
    int currentState = digitalRead(buttonPin);
    if (currentState != previousState) {
        Serial.print(buttonName);
        // 풀업이라 누르면 LOW다.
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
    // 켜진 직후의 문 상태를 한 번 알리고, 그 상태에서 시작한다.
    previousDoorOpen = isDoorOpen();
    reportDoor(previousDoorOpen);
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
        } else if (command == 'T') {
            Serial.print("TEMP_RAW ");
            Serial.println(analogRead(TEMPERATURE_SENSOR_PIN));
        } else if (command == 'D') {
            reportDoor(isDoorOpen());
        } else if (command == 'B') {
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

    bool currentDoorOpen = isDoorOpen();
    if (currentDoorOpen != previousDoorOpen) {
        reportDoor(currentDoorOpen);
        previousDoorOpen = currentDoorOpen;
    }

    int currentSetpointCelsius = readSetpointCelsius();
    if (currentSetpointCelsius != previousSetpointCelsius) {
        Serial.print("SETPOINT ");
        Serial.println(currentSetpointCelsius);
        previousSetpointCelsius = currentSetpointCelsius;
    }
}