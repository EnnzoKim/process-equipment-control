#include <Arduino.h>
#include "link_watchdog.h"
#include "heater.h"
#include "heater_control.h"
#include "fan.h"
#include "pc_link.h"

// 이 시간 동안 명령이 없으면 연결이 끊긴 것으로 본다.
// 실제 장비는 1~2초로 짧게 잡는다. 지금은 손으로 명령을 치며 확인하려고 길게 잡았다.
const unsigned long LINK_TIMEOUT_MS = 10000;
// 마지막으로 정상 명령을 받은 시각.
unsigned long lastCommandMs = 0;
// PC와 연결되어 있다고 보고 있는지. 켜진 직후에는 아직 명령을 받은 적이 없으므로 false다.
bool linkAlive = false;

void noteCommandReceived() {
    lastCommandMs = millis();
    linkAlive = true;
}

void updateLinkWatchdog() {
    // 이미 끊긴 것으로 처리했으면 다시 명령이 올 때까지 할 일이 없다.
    if (!linkAlive) {
        return;
    }
    if (millis() - lastCommandMs >= LINK_TIMEOUT_MS) {
        linkAlive = false;
        // 끄라고 말해 줄 PC가 없으므로, 켜 둔 채로 두면 위험한 것을 스스로 끈다.
        setHeaterControl(false);
        setHeater(false);
        setFan(false);
        sendText("EVENT LINK LOST");
        endLine();
    }
}
