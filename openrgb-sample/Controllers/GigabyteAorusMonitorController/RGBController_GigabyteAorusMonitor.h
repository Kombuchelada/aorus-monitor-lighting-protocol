/*---------------------------------------------------------*\
| RGBController_GigabyteAorusMonitor.h                      |
|                                                           |
|   RGBController for the light bar on Gigabyte AORUS       |
|   FO-series monitors                                      |
|                                                           |
|   SAMPLE, written with an AI assistant. Not part of       |
|   OpenRGB and not for submission as it is: read           |
|   openrgb-sample/README.md first.             19 Dec 2026 |
|                                                           |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#pragma once

#include "RGBController.h"
#include "GigabyteAorusMonitorController.h"

class RGBController_GigabyteAorusMonitor : public RGBController
{
public:
    RGBController_GigabyteAorusMonitor(GigabyteAorusMonitorController* controller_ptr);
    ~RGBController_GigabyteAorusMonitor();

    void        SetupZones();

    void        DeviceUpdateLEDs();
    void        DeviceUpdateZoneLEDs(int zone);
    void        DeviceUpdateSingleLED(int led);

    void        DeviceUpdateMode();

private:
    GigabyteAorusMonitorController* controller;
};
