#pragma once

#include "aht20.h"

void mqttInit();
void mqttMaintain();
bool mqttConnected();
void mqttPublishReading(const Aht20Reading& r);