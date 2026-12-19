/*---------------------------------------------------------*\
| GigabyteAorusMonitorControllerDetect.cpp                  |
|                                                           |
|   Detector for the light bar on Gigabyte AORUS FO-series  |
|   monitors                                                |
|                                                           |
|   SAMPLE, written with an AI assistant. Not part of       |
|   OpenRGB and not for submission as it is: read           |
|   openrgb-sample/README.md first.             19 Dec 2026 |
|                                                           |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#include <hidapi.h>
#include "DetectionManager.h"
#include "GigabyteAorusMonitorController.h"
#include "LogManager.h"
#include "RGBController_GigabyteAorusMonitor.h"

/*---------------------------------------------------------*\
| Vendor ID                                                 |
\*---------------------------------------------------------*/
#define AORUS_MONITOR_VID                   0x048D

/*---------------------------------------------------------*\
| Controller product ids                                    |
\*---------------------------------------------------------*/
#define AORUS_MONITOR_PID                   0x8295

/*---------------------------------------------------------*\
| The device has two HID collections.  The lighting one is  |
| this usage page and usage.                                |
\*---------------------------------------------------------*/
#define AORUS_MONITOR_USAGE_PAGE            0xFF89
#define AORUS_MONITOR_USAGE                 0xCC

DetectedControllers DetectGigabyteAorusMonitorControllers(hid_device_info* info, const std::string& name)
{
    DetectedControllers detected_controllers;
    hid_device*         dev;

    dev = hid_open_path(info->path);

    if(dev)
    {
        GigabyteAorusMonitorController* controller = new GigabyteAorusMonitorController(dev, info->path, name);

        /*-------------------------------------------------*\
        | Monitors with older lighting firmware take other  |
        | commands.  Leave those alone.                     |
        \*-------------------------------------------------*/
        if(controller->IsSupported())
        {
            RGBController_GigabyteAorusMonitor* rgb_controller = new RGBController_GigabyteAorusMonitor(controller);

            detected_controllers.push_back(rgb_controller);
        }
        else
        {
            LOG_INFO("[%s] Lighting firmware %s is not supported, skipping", name.c_str(), controller->GetFirmwareVersion().c_str());

            delete controller;
        }
    }

    return(detected_controllers);
}

REGISTER_HID_DETECTOR_PU("Gigabyte AORUS Monitor", DetectGigabyteAorusMonitorControllers, AORUS_MONITOR_VID, AORUS_MONITOR_PID, AORUS_MONITOR_USAGE_PAGE, AORUS_MONITOR_USAGE);
