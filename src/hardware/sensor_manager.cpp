/*
 * Copyright (C) 2024-2026 Arthur Antunes
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "hardware/sensor_manager.h"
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

    if (!dataReady)
    {
        return SensorStatus::readinessTimeout;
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

String SensorManager::getPmDescription(float massConcentrationPm2p5)
{
    if (massConcentrationPm2p5 < 55)
    {
        return "Good";
    }
    else if (massConcentrationPm2p5 < 155)
    {
        return "Poor";
    }
    else
    {
        return "Bad";
    }
}
