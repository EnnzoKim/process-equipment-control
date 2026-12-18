#include <Arduino.h>
#include <LiquidCrystal_I2C.h>
#include "setpoint_knob.h"
#include "status_display.h"
#include "temperature_sensor.h"

// 표시창이 통신에서 쓰는 번호(주소). 같은 선에 여러 부품을 달 수 있어서 부품마다 번호가 있다.
// 이 종류는 대부분 0x27이고, 아무것도 안 나오면 0x3F인 경우가 있다.
const int DISPLAY_ADDRESS = 0x27;
const int DISPLAY_COLUMNS = 16;
const int DISPLAY_ROWS = 2;

// 화면을 새로 쓰는 간격. 단위는 밀리초(1000분의 1초)다.
// 화면에 글자를 보내는 데 시간이 걸려서, 매번 쓰면 버튼과 문을 읽는 것이 늦어진다.
const unsigned long DISPLAY_REFRESH_INTERVAL_MS = 500;
// 마지막으로 화면을 새로 쓴 시각(켜진 뒤 지난 밀리초).
unsigned long lastDisplayRefreshMs = 0;

// 표시창을 다루는 도구. 남이 만들어 둔 코드 묶음(라이브러리)에서 가져왔다.
LiquidCrystal_I2C display(DISPLAY_ADDRESS, DISPLAY_COLUMNS, DISPLAY_ROWS);

void setupStatusDisplay() {
    display.init();
    // 화면 뒤의 불을 켠다. 꺼져 있으면 글자가 거의 안 보인다.
    display.backlight();
}

void updateStatusDisplay() {
    if (millis() - lastDisplayRefreshMs >= DISPLAY_REFRESH_INTERVAL_MS) {
        lastDisplayRefreshMs = millis();

        // setCursor(칸, 줄)은 글자를 쓰기 시작할 자리다. 둘 다 0부터 센다.
        display.setCursor(0, 0);
        display.print("TEMP ");
        display.print(readTemperatureCelsius(), 1);
        // 화면은 새로 쓴 칸만 바뀐다. 숫자가 짧아졌을 때 전의 글자가 남지 않게 빈칸으로 덮는다.
        display.print(" C   ");

        display.setCursor(0, 1);
        display.print("SET  ");
        display.print(readSetpointCelsius());
        display.print(" C   ");
    }
}
