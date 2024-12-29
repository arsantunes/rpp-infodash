/* Sensor manager for rpp-infodash.
 *
 * Original work:
 * Copyright (C) 2024-2025 Arthur Antunes
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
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