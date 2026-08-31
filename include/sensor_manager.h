/*
 * Copyright (C) 2024-2026 Arthur Antunes
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef SENSOR_MANAGER_H
#define SENSOR_MANAGER_H

#include <Wire.h>
#include "SensirionI2CSen5x.h"

struct SensorData {
    float massConcentrationPm1p0;
    float massConcentrationPm2p5;
    float massConcentrationPm4p0;
    float massConcentrationPm10p0;
    float ambientHumidity;
    float ambientTemperature;
    float vocIndex;
    float noxIndex;
    String vocIndexDescription;
    String pmDescription;
};

class SensorManager {
public:
    SensorManager();
    void initSensor();
    uint16_t readMeasuredValues(SensorData& data);
    void stopMeasurement();

private:
    SensirionI2CSen5x sen5x;

    String getVocIndexDescription(float vocIndex);
    String getPmDescription(float massConcentrationPm2p5);
};

#endif // SENSOR_MANAGER_H
