#pragma once

#include "api/ArduinoAPI.h"
using namespace arduino;

#include "Serial.h"
#include "pins.h"

#define STM32H7

void setup();
void loop();

void analogWriteResolution(int res);
void analogWriteFrequency(uint32_t freq);
