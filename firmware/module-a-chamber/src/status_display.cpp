#include <Arduino.h>
#include <LiquidCrystal_I2C.h>
#include "status_display.h"

// 표시창이 통신에서 쓰는 번호(주소). 같은 선에 여러 부품을 달 수 있어서 부품마다 번호가 있다.
// 이 종류는 대부분 0x27이고, 아무것도 안 나오면 0x3F인 경우가 있다.
const int DISPLAY_ADDRESS = 0x27;
const int DISPLAY_COLUMNS = 16;
const int DISPLAY_ROWS = 2;

// 표시창을 다루는 도구. 남이 만들어 둔 코드 묶음(라이브러리)에서 가져왔다.
LiquidCrystal_I2C display(DISPLAY_ADDRESS, DISPLAY_COLUMNS, DISPLAY_ROWS);

void setupStatusDisplay() {
    display.init();
    // 화면 뒤의 불을 켠다. 꺼져 있으면 글자가 거의 안 보인다.
    display.backlight();
    display.print("CHAMBER A");
}
