/*---------------------------------------------------------*\
| GigabyteAorusMonitorController.cpp                        |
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

#include <cstdio>
#include <cstring>
#include "GigabyteAorusMonitorController.h"

/*---------------------------------------------------------*\
| Brightness levels 1 to 10, in percent                     |
\*---------------------------------------------------------*/
static const unsigned char aorus_monitor_brightness_percent[AORUS_MONITOR_BRIGHTNESS_COUNT] =
{
    15, 20, 30, 40, 50, 60, 70, 80, 90, 100
};

/*---------------------------------------------------------*\
| One entry per AORUS_MONITOR_MODE value, in that order.    |
|                                                           |
| Fields: firmware mode, whether the chosen brightness is   |
| sent (otherwise 100 %), where color 0 comes from,         |
| color 1, parameters 0 to 2, and times 0 to 3 in           |
| milliseconds for speeds 1 (slowest) to 6 (fastest).       |
| An effect with the same times at every speed ignores      |
| speed.                                                    |
\*---------------------------------------------------------*/
static const aorus_monitor_effect aorus_monitor_effects[AORUS_MONITOR_MODE_COUNT] =
{
    /*-----------------------------------------------------*\
    | Static                                                |
    \*-----------------------------------------------------*/
    {
        1, 1, AORUS_MONITOR_COLOR_CHOSEN, 0x00000000, { 0, 0, 0 },
        {
            {    0,    0,    0,    0 },
            {    0,    0,    0,    0 },
            {    0,    0,    0,    0 },
            {    0,    0,    0,    0 },
            {    0,    0,    0,    0 },
            {    0,    0,    0,    0 },
        }
    },
    /*-----------------------------------------------------*\
    | Pulse                                                 |
    \*-----------------------------------------------------*/
    {
        2, 0, AORUS_MONITOR_COLOR_CHOSEN, 0x00000000, { 0, 1, 0 },
        {
            {  800,  220, 1090,    0 },
            {  700,  220,  940,    0 },
            {  600,  220,  790,    0 },
            {  500,  220,  640,    0 },
            {  450,  220,  565,    0 },
            {  400,  220,  490,    0 },
        }
    },
    /*-----------------------------------------------------*\
    | Flash                                                 |
    \*-----------------------------------------------------*/
    {
        3, 1, AORUS_MONITOR_COLOR_CHOSEN, 0x00000000, { 0, 1, 1 },
        {
            {  100,  100, 2400,    0 },
            {  100,  100, 2200,    0 },
            {  100,  100, 2000,    0 },
            {  100,  100, 1800,    0 },
            {  100,  100, 1600,    0 },
            {  100,  100, 1400,    0 },
        }
    },
    /*-----------------------------------------------------*\
    | Double Flash                                          |
    \*-----------------------------------------------------*/
    {
        3, 1, AORUS_MONITOR_COLOR_CHOSEN, 0x00000000, { 0, 1, 2 },
        {
            {  100,  100, 2600,    0 },
            {  100,  100, 2400,    0 },
            {  100,  100, 2200,    0 },
            {  100,  100, 2000,    0 },
            {  100,  100, 1800,    0 },
            {  100,  100, 1600,    0 },
        }
    },
    /*-----------------------------------------------------*\
    | Color Cycle                                           |
    \*-----------------------------------------------------*/
    {
        4, 1, AORUS_MONITOR_COLOR_CHOSEN, 0x00000000, { 7, 0, 0 },
        {
            { 2500, 2400,    0,    0 },
            { 1200, 1100,    0,    0 },
            { 1100, 1000,    0,    0 },
            { 1000,  900,    0,    0 },
            {  900,  800,    0,    0 },
            {  800,  700,    0,    0 },
        }
    },
    /*-----------------------------------------------------*\
    | Scanner                                               |
    \*-----------------------------------------------------*/
    {
        19, 0, AORUS_MONITOR_COLOR_WHITE, 0x00000000, { 0, 0, 0 },
        {
            {   48,    0,    0,    0 },
            {   48,    0,    0,    0 },
            {   48,    0,    0,    0 },
            {   48,    0,    0,    0 },
            {   48,    0,    0,    0 },
            {   48,    0,    0,    0 },
        }
    },
    /*-----------------------------------------------------*\
    | Expand                                                |
    \*-----------------------------------------------------*/
    {
        18, 0, AORUS_MONITOR_COLOR_CHOSEN, 0x00000000, { 0, 0, 0 },
        {
            {   64,    0,  384,  300 },
            {   64,    0,  384,  300 },
            {   64,    0,  384,  300 },
            {   64,    0,  384,  300 },
            {   64,    0,  384,  300 },
            {   64,    0,  384,  300 },
        }
    },
    /*-----------------------------------------------------*\
    | Wave                                                  |
    \*-----------------------------------------------------*/
    {
        6, 0, AORUS_MONITOR_COLOR_CHOSEN, 0x0000F000, { 7, 1, 0 },
        {
            {  123, 1600, 3200,  512 },
            {  123, 1600, 3200,  512 },
            {  123, 1600, 3200,  512 },
            {  123, 1600, 3200,  512 },
            {  123, 1600, 3200,  512 },
            {  123, 1600, 3200,  512 },
        }
    },
    /*-----------------------------------------------------*\
    | Star Slide                                            |
    \*-----------------------------------------------------*/
    {
        5, 1, AORUS_MONITOR_COLOR_CHOSEN, 0x00000000, { 0, 1, 0 },
        {
            {  240,    0,    0,    0 },
            {  176,    0,    0,    0 },
            {  150,    0,    0,    0 },
            {  128,    0,    0,    0 },
            {  101,    0,    0,    0 },
            {   64,    0,    0,    0 },
        }
    },
    /*-----------------------------------------------------*\
    | Meteor                                                |
    \*-----------------------------------------------------*/
    {
        11, 1, AORUS_MONITOR_COLOR_CHOSEN, 0x00000000, { 0, 1, 0 },
        {
            {  204,  704,   20,  512 },
            {  172,  544,   20,  512 },
            {  188,  380,   20,  512 },
            {  108,  348,   20,  512 },
            {   76,  256,   20,  512 },
            {   44,  128,   20,  512 },
        }
    },
    /*-----------------------------------------------------*\
    | Shaking                                               |
    \*-----------------------------------------------------*/
    {
        12, 1, AORUS_MONITOR_COLOR_CHOSEN, 0x00000000, { 0, 1, 1 },
        {
            {  160,  150,  100,  100 },
            {  120,  150,  100,  100 },
            {   80,  150,  100,  100 },
            {   60,  150,  100,  100 },
            {   40,  150,  100,  100 },
            {   20,  150,  100,  100 },
        }
    },
    /*-----------------------------------------------------*\
    | Recover                                               |
    \*-----------------------------------------------------*/
    {
        13, 1, AORUS_MONITOR_COLOR_CHOSEN, 0x00000000, { 0, 1, 1 },
        {
            {  288,  150,  100,  100 },
            {  130,  150,  100,  100 },
            {  100,  150,  100,  100 },
            {   80,  150,  100,  100 },
            {   60,  150,  100,  100 },
            {   40,  150,  100,  100 },
        }
    },
    /*-----------------------------------------------------*\
    | Double Meteor                                         |
    \*-----------------------------------------------------*/
    {
        14, 1, AORUS_MONITOR_COLOR_CHOSEN, 0x00000000, { 0, 1, 0 },
        {
            {  192,    0,    0,  492 },
            {  160,    0,    0,  460 },
            {  128,    0,    0,  300 },
            {   96,    0,    0,  256 },
            {   64,    0,    0,  192 },
            {   48,    0,    0,   96 },
        }
    },
    /*-----------------------------------------------------*\
    | Color Stack                                           |
    \*-----------------------------------------------------*/
    {
        15, 1, AORUS_MONITOR_COLOR_CHOSEN, 0x00000000, { 0, 1, 2 },
        {
            {  112,    0,    0,    0 },
            {   96,    0,    0,    0 },
            {   80,    0,    0,    0 },
            {   64,    0,    0,    0 },
            {   48,    0,    0,    0 },
            {   32,    0,    0,    0 },
        }
    },
    /*-----------------------------------------------------*\
    | Color Rain                                            |
    \*-----------------------------------------------------*/
    {
        16, 1, AORUS_MONITOR_COLOR_CHOSEN, 0x00000000, { 7, 1, 1 },
        {
            {  160,   64,    0,    0 },
            {  144,   64,    0,    0 },
            {  128,   64,    0,    0 },
            {  112,   64,    0,    0 },
            {   96,   64,    0,    0 },
            {   80,   64,    0,    0 },
        }
    },
    /*-----------------------------------------------------*\
    | Off                                                   |
    \*-----------------------------------------------------*/
    {
        1, 0, AORUS_MONITOR_COLOR_BLACK, 0x00000000, { 0, 0, 0 },
        {
            {    0,    0,    0,    0 },
            {    0,    0,    0,    0 },
            {    0,    0,    0,    0 },
            {    0,    0,    0,    0 },
            {    0,    0,    0,    0 },
            {    0,    0,    0,    0 },
        }
    },
};

GigabyteAorusMonitorController::GigabyteAorusMonitorController(hid_device* dev_handle, const char* path, std::string dev_name)
{
    dev         = dev_handle;
    location    = path;
    name        = dev_name;
    supported   = false;
    initialized = false;

    ReadInfo();
}

GigabyteAorusMonitorController::~GigabyteAorusMonitorController()
{
    hid_close(dev);
}

std::string GigabyteAorusMonitorController::GetDeviceLocation()
{
    return("HID: " + location);
}

std::string GigabyteAorusMonitorController::GetNameString()
{
    return(name);
}

std::string GigabyteAorusMonitorController::GetFirmwareVersion()
{
    return(version);
}

/*---------------------------------------------------------*\
| Whether the firmware takes the commands this driver       |
| sends.  Nothing but the info query goes to one that       |
| doesn't.                                                  |
\*---------------------------------------------------------*/
bool GigabyteAorusMonitorController::IsSupported()
{
    return(supported);
}

/*---------------------------------------------------------*\
| Ask the controller who it is.  This only reads.           |
\*---------------------------------------------------------*/
void GigabyteAorusMonitorController::ReadInfo()
{
    unsigned char   usb_buf[AORUS_MONITOR_REPORT_SIZE];
    char            text[16];
    int             bytes_read;

    SendCommand(AORUS_MONITOR_CMD_QUERY_INFO, 0x00);

    memset(usb_buf, 0x00, sizeof(usb_buf));
    usb_buf[0]  = AORUS_MONITOR_REPORT_ID;

    bytes_read  = hid_get_feature_report(dev, usb_buf, sizeof(usb_buf));

    if(bytes_read < AORUS_MONITOR_REPORT_SIZE)
    {
        return;
    }

    /*-----------------------------------------------------*\
    | The four firmware bytes, in the order the RGB Fusion  |
    | 2 USB controller prints the same field                |
    \*-----------------------------------------------------*/
    snprintf(text, sizeof(text), "%u.%u.%u.%u",
             usb_buf[AORUS_MONITOR_INFO_FIRMWARE + 0],
             usb_buf[AORUS_MONITOR_INFO_FIRMWARE + 1],
             usb_buf[AORUS_MONITOR_INFO_FIRMWARE + 2],
             usb_buf[AORUS_MONITOR_INFO_FIRMWARE + 3]);
    version     = text;

    /*-----------------------------------------------------*\
    | The command set in this file applies when the third   |
    | firmware byte is 4 or the first is 1                  |
    \*-----------------------------------------------------*/
    supported   = (usb_buf[AORUS_MONITOR_INFO_FIRMWARE + 2] == 4)
               || (usb_buf[AORUS_MONITOR_INFO_FIRMWARE + 0] == 1);
}

/*---------------------------------------------------------*\
| One-time setup: a zero effect for zone 0, apply, then     |
| host-streamed strip control off.  It is sent just before  |
| the first effect rather than when the device is found,    |
| so that finding the monitor doesn't change its light bar. |
\*---------------------------------------------------------*/
void GigabyteAorusMonitorController::Initialize()
{
    SendCommand(AORUS_MONITOR_CMD_EFFECT_ZONE_0, 0x01);
    SendCommand(AORUS_MONITOR_CMD_APPLY, AORUS_MONITOR_APPLY_ZONE_MASK);
    SendCommand(AORUS_MONITOR_CMD_STRIP_CONTROL, 0x00);

    initialized = true;
}

/*---------------------------------------------------------*\
| A report that is a command byte and one value byte        |
\*---------------------------------------------------------*/
void GigabyteAorusMonitorController::SendCommand(unsigned char command, unsigned char value)
{
    unsigned char usb_buf[AORUS_MONITOR_REPORT_SIZE];

    memset(usb_buf, 0x00, sizeof(usb_buf));

    usb_buf[0]  = AORUS_MONITOR_REPORT_ID;
    usb_buf[1]  = command;
    usb_buf[2]  = value;

    hid_send_feature_report(dev, usb_buf, sizeof(usb_buf));
}

/*---------------------------------------------------------*\
| Show an effect.  mode is an AORUS_MONITOR_MODE value,     |
| speed is 1 to 6 and brightness is 1 to 10; values outside |
| those are brought into range.                             |
\*---------------------------------------------------------*/
void GigabyteAorusMonitorController::SetMode(unsigned char mode, unsigned char speed, unsigned char brightness, unsigned char red, unsigned char green, unsigned char blue)
{
    unsigned char               usb_buf[AORUS_MONITOR_REPORT_SIZE];
    const aorus_monitor_effect* effect;
    const unsigned short*       times;

    if(!supported || mode >= AORUS_MONITOR_MODE_COUNT)
    {
        return;
    }

    if(speed < AORUS_MONITOR_SPEED_MIN)
    {
        speed       = AORUS_MONITOR_SPEED_MIN;
    }
    if(speed > AORUS_MONITOR_SPEED_MAX)
    {
        speed       = AORUS_MONITOR_SPEED_MAX;
    }
    if(brightness < AORUS_MONITOR_BRIGHTNESS_MIN)
    {
        brightness  = AORUS_MONITOR_BRIGHTNESS_MIN;
    }
    if(brightness > AORUS_MONITOR_BRIGHTNESS_MAX)
    {
        brightness  = AORUS_MONITOR_BRIGHTNESS_MAX;
    }

    if(!initialized)
    {
        Initialize();
    }

    effect  = &aorus_monitor_effects[mode];
    times   = effect->times[speed - AORUS_MONITOR_SPEED_MIN];

    if(effect->color_source == AORUS_MONITOR_COLOR_WHITE)
    {
        red     = 0xFF;
        green   = 0xFF;
        blue    = 0xFF;
    }
    else if(effect->color_source == AORUS_MONITOR_COLOR_BLACK)
    {
        red     = 0x00;
        green   = 0x00;
        blue    = 0x00;
    }

    memset(usb_buf, 0x00, sizeof(usb_buf));

    usb_buf[0]  = AORUS_MONITOR_REPORT_ID;
    usb_buf[1]  = AORUS_MONITOR_CMD_EFFECT_ZONE_1;

    /*-----------------------------------------------------*\
    | Zone select 0 (0xFFFFFFFE) and zone select 1          |
    | (0x000001FF), little-endian.  These never change.     |
    \*-----------------------------------------------------*/
    usb_buf[2]  = 0xFE;
    usb_buf[3]  = 0xFF;
    usb_buf[4]  = 0xFF;
    usb_buf[5]  = 0xFF;
    usb_buf[6]  = 0xFF;
    usb_buf[7]  = 0x01;
    usb_buf[8]  = 0x00;
    usb_buf[9]  = 0x00;

    /*-----------------------------------------------------*\
    | Byte 10 is reserved.  Then mode, max brightness in    |
    | percent, and min brightness.                          |
    \*-----------------------------------------------------*/
    usb_buf[11] = effect->firmware_mode;
    usb_buf[12] = effect->uses_brightness ? aorus_monitor_brightness_percent[brightness - AORUS_MONITOR_BRIGHTNESS_MIN] : AORUS_MONITOR_BRIGHTNESS_FULL;
    usb_buf[13] = 0x00;

    /*-----------------------------------------------------*\
    | Color 0 as blue, green, red, 0                        |
    \*-----------------------------------------------------*/
    usb_buf[14] = blue;
    usb_buf[15] = green;
    usb_buf[16] = red;
    usb_buf[17] = 0x00;

    /*-----------------------------------------------------*\
    | Color 1, little-endian                                |
    \*-----------------------------------------------------*/
    usb_buf[18] = (unsigned char)(effect->color_1 & 0xFF);
    usb_buf[19] = (unsigned char)((effect->color_1 >> 8) & 0xFF);
    usb_buf[20] = (unsigned char)((effect->color_1 >> 16) & 0xFF);
    usb_buf[21] = (unsigned char)((effect->color_1 >> 24) & 0xFF);

    /*-----------------------------------------------------*\
    | Times 0 to 3 in milliseconds, little-endian           |
    \*-----------------------------------------------------*/
    for(int time_idx = 0; time_idx < 4; time_idx++)
    {
        usb_buf[22 + (time_idx * 2)]    = (unsigned char)(times[time_idx] & 0xFF);
        usb_buf[23 + (time_idx * 2)]    = (unsigned char)(times[time_idx] >> 8);
    }

    /*-----------------------------------------------------*\
    | Parameters 0 to 2.  Parameter 3 (byte 33) stays 0.    |
    \*-----------------------------------------------------*/
    usb_buf[30] = effect->params[0];
    usb_buf[31] = effect->params[1];
    usb_buf[32] = effect->params[2];

    hid_send_feature_report(dev, usb_buf, sizeof(usb_buf));

    /*-----------------------------------------------------*\
    | Nothing changes on the light bar until the apply      |
    \*-----------------------------------------------------*/
    SendCommand(AORUS_MONITOR_CMD_APPLY, AORUS_MONITOR_APPLY_ZONE_MASK);
}
