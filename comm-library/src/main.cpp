#include "equipment_link.h"

int main() {
    if (!connectEquipment()) {
        return 1;
    }

    sendCommand("GREEN ON");
    sendCommand("TEMP?");
    sendCommand("YELLOW ON");

    while (true) {
        updateEquipmentLink();
    }
}
