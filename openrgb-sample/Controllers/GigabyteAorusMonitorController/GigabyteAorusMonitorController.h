/*---------------------------------------------------------*\
| GigabyteAorusMonitorController.h                          |
|                                                           |
|   Driver for the light bar on Gigabyte AORUS FO-series    |
|   monitors                                                |
|                                                           |
|   SAMPLE, written with an AI assistant. Not part of       |
|   OpenRGB and not for submission as it is: read           |
|   openrgb-sample/README.md first.             19 Dec 2026 |
|                                                           |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#pragma once

#include <string>
#include <hidapi.h>

/*---------------------------------------------------------*\
| Every transfer is a 64 byte feature report with this ID   |
\*---------------------------------------------------------*/
#define AORUS_MONITOR_REPORT_SIZE           64
#define AORUS_MONITOR_REPORT_ID             0xCC

/*---------------------------------------------------------*\
| Commands (report byte 1)                                  |
\*---------------------------------------------------------*/
#define AORUS_MONITOR_CMD_EFFECT_ZONE_0     0x20
#define AORUS_MONITOR_CMD_EFFECT_ZONE_1     0x21
#define AORUS_MONITOR_CMD_APPLY             0x28
#define AORUS_MONITOR_CMD_STRIP_CONTROL     0x32
#define AORUS_MONITOR_CMD_QUERY_INFO        0x60

/*---------------------------------------------------------*\
| Zone mask sent with every apply                           |
\*---------------------------------------------------------*/
#define AORUS_MONITOR_APPLY_ZONE_MASK       0x03

/*---------------------------------------------------------*\
| Offsets into the info reply                               |
\*---------------------------------------------------------*/
#define AORUS_MONITOR_INFO_FIRMWARE         4

/*---------------------------------------------------------*\
| Speed is 1 (slowest) to 6 (fastest).  Brightness is 1 to  |
| 10, which the monitor takes as 15 % to 100 %.             |
\*---------------------------------------------------------*/
#define AORUS_MONITOR_SPEED_MIN             1
#define AORUS_MONITOR_SPEED_DEFAULT         3
#define AORUS_MONITOR_SPEED_MAX             6
#define AORUS_MONITOR_SPEED_COUNT           6

#define AORUS_MONITOR_BRIGHTNESS_MIN        1
#define AORUS_MONITOR_BRIGHTNESS_MAX        10
#define AORUS_MONITOR_BRIGHTNESS_COUNT      10
#define AORUS_MONITOR_BRIGHTNESS_FULL       100

/*---------------------------------------------------------*\
| The monitor's effects.  These are this driver's own       |
| numbers, not the firmware's: Flash and Double Flash share |
| a firmware mode, and so do Static and Off.                |
\*---------------------------------------------------------*/
enum
{
    AORUS_MONITOR_MODE_STATIC               = 0,
    AORUS_MONITOR_MODE_PULSE                = 1,
    AORUS_MONITOR_MODE_FLASH                = 2,
    AORUS_MONITOR_MODE_DOUBLE_FLASH         = 3,
    AORUS_MONITOR_MODE_COLOR_CYCLE          = 4,
    AORUS_MONITOR_MODE_SCANNER              = 5,
    AORUS_MONITOR_MODE_EXPAND               = 6,
    AORUS_MONITOR_MODE_WAVE                 = 7,
    AORUS_MONITOR_MODE_STAR_SLIDE           = 8,
    AORUS_MONITOR_MODE_METEOR               = 9,
    AORUS_MONITOR_MODE_SHAKING              = 10,
    AORUS_MONITOR_MODE_RECOVER              = 11,
    AORUS_MONITOR_MODE_DOUBLE_METEOR        = 12,
    AORUS_MONITOR_MODE_COLOR_STACK          = 13,
    AORUS_MONITOR_MODE_COLOR_RAIN           = 14,
    AORUS_MONITOR_MODE_OFF                  = 15,
    AORUS_MONITOR_MODE_COUNT                = 16,
};

/*---------------------------------------------------------*\
| Where an effect's first color comes from                  |
\*---------------------------------------------------------*/
enum
{
    AORUS_MONITOR_COLOR_CHOSEN              = 0,
    AORUS_MONITOR_COLOR_WHITE               = 1,
    AORUS_MONITOR_COLOR_BLACK               = 2,
};

/*---------------------------------------------------------*\
| What goes into the effect report for one effect           |
\*---------------------------------------------------------*/
struct aorus_monitor_effect
{
    unsigned char   firmware_mode;
    unsigned char   uses_brightness;
    unsigned char   color_source;
    unsigned int    color_1;
    unsigned char   params[3];
    unsigned short  times[AORUS_MONITOR_SPEED_COUNT][4];
};

class GigabyteAorusMonitorController
{
public:
    GigabyteAorusMonitorController(hid_device* dev_handle, const char* path, std::string dev_name);
    ~GigabyteAorusMonitorController();

    std::string     GetDeviceLocation();
    std::string     GetNameString();
    std::string     GetFirmwareVersion();
    bool            IsSupported();

    void            SetMode(unsigned char mode, unsigned char speed, unsigned char brightness, unsigned char red, unsigned char green, unsigned char blue);

private:
    void            ReadInfo();
    void            Initialize();
    void            SendCommand(unsigned char command, unsigned char value);

    hid_device*     dev;
    std::string     location;
    std::string     name;
    std::string     version;
    bool            supported;
    bool            initialized;
};
