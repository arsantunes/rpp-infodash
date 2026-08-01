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

#include "sensor_manager.h"
#include <SensirionI2CSen5x.h>
#include <Wire.h>

#include "config.h"

SensorManager::SensorManager() {}

void SensorManager::initSensor()
{
    Wire.begin();
    sen5x.begin(Wire);
    sen5x.deviceReset();
    const float tempOffset = SEN5X_TEMP_OFFSET_FAHRENHEIT * 5.0f / 9.0f;
    sen5x.setTemperatureOffsetSimple(tempOffset);
    sen5x.startMeasurement();
}

uint16_t SensorManager::readMeasuredValues(SensorData &data)
{
    bool dataReady = false;
    const uint32_t measurementStartedAt = millis();

    sen5x.startMeasurement();
    while (!dataReady && millis() - measurementStartedAt < 5000UL)
    {
        const uint16_t dataReadyError = sen5x.readDataReady(dataReady);
        if (dataReadyError != 0)
        {
            return dataReadyError;
        }
        delay(100);
    }

    uint16_t error = sen5x.readMeasuredValues(data.massConcentrationPm1p0, data.massConcentrationPm2p5,
                                              data.massConcentrationPm4p0, data.massConcentrationPm10p0,
                                              data.ambientHumidity, data.ambientTemperature, data.vocIndex, data.noxIndex);
    data.vocIndexDescription = getVocIndexDescription(data.vocIndex);
    data.pmDescription = getPmDescription(data.massConcentrationPm2p5);
    
    return error;
}

void SensorManager::stopMeasurement()
{
    sen5x.stopMeasurement();
}

String SensorManager::getVocIndexDescription(float vocIndex)
{
    if (vocIndex < 150)
    {
        return "Clean";
    }
    else if (vocIndex < 300)
    {
        return "Good";
    }
    else
    {
        return "High";
    }
}

String SensorManager::getPmDescription(float massConcentrationPm10p0)
{
    if (massConcentrationPm10p0 < 55)
    {
        return "Good";
    }
    else if (massConcentrationPm10p0 < 155)
    {
        return "Poor";
    }
    else
    {
        return "Bad";
    }
}
