#include <Arduino.h>
#include "link_watchdog.h"
#include "heater.h"
#include "heater_control.h"
#include "fan.h"
#include "pc_link.h"

const unsigned long LINK_TIMEOUT_MS = 10000;
unsigned long lastCommandMs = 0;
bool linkAlive = false;

void noteCommandReceived() {
    lastCommandMs = millis();
    linkAlive = true;
}

void updateLinkWatchdog() {
    if (!linkAlive) {
        return;
    }
    if (millis() - lastCommandMs >= LINK_TIMEOUT_MS) {
        linkAlive = false;
        setHeaterControl(false);
        setHeater(false);
        setFan(false);
        sendText("EVENT LINK LOST");
        endLine();
    }
}
