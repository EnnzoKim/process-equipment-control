#pragma once

const int GREEN_LAMP_PIN = 4;
const int YELLOW_LAMP_PIN = 7;
const int RED_LAMP_PIN = 8;

void setupTowerLamp();

void setLamp(int lampPin, bool turnOn);
