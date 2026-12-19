/*---------------------------------------------------------*\
| RGBController_GigabyteAorusMonitor.cpp                    |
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

#include "RGBController_GigabyteAorusMonitor.h"

/*---------------------------------------------------------*\
| The color a mode starts with, and the one sent along with |
| the modes that draw in the firmware's own colors: the     |
| orange Glowbar starts with.                               |
\*---------------------------------------------------------*/
#define AORUS_MONITOR_DEFAULT_COLOR         ToRGBColor(0xFF, 0x42, 0x00)

/**------------------------------------------------------------------*\
    @name Gigabyte AORUS Monitor
    @category Monitor
    @type USB
    @save :x:
    @direct :o:
    @effects :white_check_mark:
    @detectors DetectGigabyteAorusMonitorControllers
    @comment The light bar on AORUS FO-series monitors (FO32U2P tested).
    It needs the monitor's USB upstream cable connected to the computer.
    The monitor forgets the effect whenever it cuts power to its USB
    section, which it does while the display sleeps.
\*-------------------------------------------------------------------*/

RGBController_GigabyteAorusMonitor::RGBController_GigabyteAorusMonitor(GigabyteAorusMonitorController* controller_ptr)
{
    controller                      = controller_ptr;

    name                            = controller->GetNameString();
    vendor                          = "Gigabyte";
    description                     = "Gigabyte AORUS Monitor Light Bar";
    type                            = DEVICE_TYPE_MONITOR;
    location                        = controller->GetDeviceLocation();
    version                         = controller->GetFirmwareVersion();

    mode Static;
    Static.name                     = "Static";
    Static.value                    = AORUS_MONITOR_MODE_STATIC;
    Static.flags                    = MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_MODE_SPECIFIC_COLOR;
    Static.color_mode               = MODE_COLORS_MODE_SPECIFIC;
    Static.colors_min               = 1;
    Static.colors_max               = 1;
    Static.colors.resize(1);
    Static.colors[0]                = AORUS_MONITOR_DEFAULT_COLOR;
    Static.brightness_min           = AORUS_MONITOR_BRIGHTNESS_MIN;
    Static.brightness_max           = AORUS_MONITOR_BRIGHTNESS_MAX;
    Static.brightness               = AORUS_MONITOR_BRIGHTNESS_MAX;
    modes.push_back(Static);

    mode Breathing;
    Breathing.name                  = "Breathing";
    Breathing.value                 = AORUS_MONITOR_MODE_PULSE;
    Breathing.flags                 = MODE_FLAG_HAS_SPEED | MODE_FLAG_HAS_MODE_SPECIFIC_COLOR;
    Breathing.color_mode            = MODE_COLORS_MODE_SPECIFIC;
    Breathing.colors_min            = 1;
    Breathing.colors_max            = 1;
    Breathing.colors.resize(1);
    Breathing.colors[0]             = AORUS_MONITOR_DEFAULT_COLOR;
    Breathing.speed_min             = AORUS_MONITOR_SPEED_MIN;
    Breathing.speed_max             = AORUS_MONITOR_SPEED_MAX;
    Breathing.speed                 = AORUS_MONITOR_SPEED_DEFAULT;
    modes.push_back(Breathing);

    mode Flashing;
    Flashing.name                   = "Flashing";
    Flashing.value                  = AORUS_MONITOR_MODE_FLASH;
    Flashing.flags                  = MODE_FLAG_HAS_SPEED | MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_MODE_SPECIFIC_COLOR;
    Flashing.color_mode             = MODE_COLORS_MODE_SPECIFIC;
    Flashing.colors_min             = 1;
    Flashing.colors_max             = 1;
    Flashing.colors.resize(1);
    Flashing.colors[0]              = AORUS_MONITOR_DEFAULT_COLOR;
    Flashing.speed_min              = AORUS_MONITOR_SPEED_MIN;
    Flashing.speed_max              = AORUS_MONITOR_SPEED_MAX;
    Flashing.speed                  = AORUS_MONITOR_SPEED_DEFAULT;
    Flashing.brightness_min         = AORUS_MONITOR_BRIGHTNESS_MIN;
    Flashing.brightness_max         = AORUS_MONITOR_BRIGHTNESS_MAX;
    Flashing.brightness             = AORUS_MONITOR_BRIGHTNESS_MAX;
    modes.push_back(Flashing);

    mode DoubleFlashing;
    DoubleFlashing.name             = "Double Flashing";
    DoubleFlashing.value            = AORUS_MONITOR_MODE_DOUBLE_FLASH;
    DoubleFlashing.flags            = MODE_FLAG_HAS_SPEED | MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_MODE_SPECIFIC_COLOR;
    DoubleFlashing.color_mode       = MODE_COLORS_MODE_SPECIFIC;
    DoubleFlashing.colors_min       = 1;
    DoubleFlashing.colors_max       = 1;
    DoubleFlashing.colors.resize(1);
    DoubleFlashing.colors[0]        = AORUS_MONITOR_DEFAULT_COLOR;
    DoubleFlashing.speed_min        = AORUS_MONITOR_SPEED_MIN;
    DoubleFlashing.speed_max        = AORUS_MONITOR_SPEED_MAX;
    DoubleFlashing.speed            = AORUS_MONITOR_SPEED_DEFAULT;
    DoubleFlashing.brightness_min   = AORUS_MONITOR_BRIGHTNESS_MIN;
    DoubleFlashing.brightness_max   = AORUS_MONITOR_BRIGHTNESS_MAX;
    DoubleFlashing.brightness       = AORUS_MONITOR_BRIGHTNESS_MAX;
    modes.push_back(DoubleFlashing);

    mode SpectrumCycle;
    SpectrumCycle.name              = "Spectrum Cycle";
    SpectrumCycle.value             = AORUS_MONITOR_MODE_COLOR_CYCLE;
    SpectrumCycle.flags             = MODE_FLAG_HAS_SPEED | MODE_FLAG_HAS_BRIGHTNESS;
    SpectrumCycle.color_mode        = MODE_COLORS_NONE;
    SpectrumCycle.speed_min         = AORUS_MONITOR_SPEED_MIN;
    SpectrumCycle.speed_max         = AORUS_MONITOR_SPEED_MAX;
    SpectrumCycle.speed             = AORUS_MONITOR_SPEED_DEFAULT;
    SpectrumCycle.brightness_min    = AORUS_MONITOR_BRIGHTNESS_MIN;
    SpectrumCycle.brightness_max    = AORUS_MONITOR_BRIGHTNESS_MAX;
    SpectrumCycle.brightness        = AORUS_MONITOR_BRIGHTNESS_MAX;
    modes.push_back(SpectrumCycle);

    mode Scanner;
    Scanner.name                    = "Scanner";
    Scanner.value                   = AORUS_MONITOR_MODE_SCANNER;
    Scanner.flags                   = 0;
    Scanner.color_mode              = MODE_COLORS_NONE;
    modes.push_back(Scanner);

    mode Expand;
    Expand.name                     = "Expand";
    Expand.value                    = AORUS_MONITOR_MODE_EXPAND;
    Expand.flags                    = 0;
    Expand.color_mode               = MODE_COLORS_NONE;
    modes.push_back(Expand);

    mode RainbowWave;
    RainbowWave.name                = "Rainbow Wave";
    RainbowWave.value               = AORUS_MONITOR_MODE_WAVE;
    RainbowWave.flags               = 0;
    RainbowWave.color_mode          = MODE_COLORS_NONE;
    modes.push_back(RainbowWave);

    mode StarSlide;
    StarSlide.name                  = "Star Slide";
    StarSlide.value                 = AORUS_MONITOR_MODE_STAR_SLIDE;
    StarSlide.flags                 = MODE_FLAG_HAS_SPEED | MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_MODE_SPECIFIC_COLOR;
    StarSlide.color_mode            = MODE_COLORS_MODE_SPECIFIC;
    StarSlide.colors_min            = 1;
    StarSlide.colors_max            = 1;
    StarSlide.colors.resize(1);
    StarSlide.colors[0]             = AORUS_MONITOR_DEFAULT_COLOR;
    StarSlide.speed_min             = AORUS_MONITOR_SPEED_MIN;
    StarSlide.speed_max             = AORUS_MONITOR_SPEED_MAX;
    StarSlide.speed                 = AORUS_MONITOR_SPEED_DEFAULT;
    StarSlide.brightness_min        = AORUS_MONITOR_BRIGHTNESS_MIN;
    StarSlide.brightness_max        = AORUS_MONITOR_BRIGHTNESS_MAX;
    StarSlide.brightness            = AORUS_MONITOR_BRIGHTNESS_MAX;
    modes.push_back(StarSlide);

    mode Meteor;
    Meteor.name                     = "Meteor";
    Meteor.value                    = AORUS_MONITOR_MODE_METEOR;
    Meteor.flags                    = MODE_FLAG_HAS_SPEED | MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_MODE_SPECIFIC_COLOR;
    Meteor.color_mode               = MODE_COLORS_MODE_SPECIFIC;
    Meteor.colors_min               = 1;
    Meteor.colors_max               = 1;
    Meteor.colors.resize(1);
    Meteor.colors[0]                = AORUS_MONITOR_DEFAULT_COLOR;
    Meteor.speed_min                = AORUS_MONITOR_SPEED_MIN;
    Meteor.speed_max                = AORUS_MONITOR_SPEED_MAX;
    Meteor.speed                    = AORUS_MONITOR_SPEED_DEFAULT;
    Meteor.brightness_min           = AORUS_MONITOR_BRIGHTNESS_MIN;
    Meteor.brightness_max           = AORUS_MONITOR_BRIGHTNESS_MAX;
    Meteor.brightness               = AORUS_MONITOR_BRIGHTNESS_MAX;
    modes.push_back(Meteor);

    mode Shaking;
    Shaking.name                    = "Shaking";
    Shaking.value                   = AORUS_MONITOR_MODE_SHAKING;
    Shaking.flags                   = MODE_FLAG_HAS_SPEED | MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_MODE_SPECIFIC_COLOR;
    Shaking.color_mode              = MODE_COLORS_MODE_SPECIFIC;
    Shaking.colors_min              = 1;
    Shaking.colors_max              = 1;
    Shaking.colors.resize(1);
    Shaking.colors[0]               = AORUS_MONITOR_DEFAULT_COLOR;
    Shaking.speed_min               = AORUS_MONITOR_SPEED_MIN;
    Shaking.speed_max               = AORUS_MONITOR_SPEED_MAX;
    Shaking.speed                   = AORUS_MONITOR_SPEED_DEFAULT;
    Shaking.brightness_min          = AORUS_MONITOR_BRIGHTNESS_MIN;
    Shaking.brightness_max          = AORUS_MONITOR_BRIGHTNESS_MAX;
    Shaking.brightness              = AORUS_MONITOR_BRIGHTNESS_MAX;
    modes.push_back(Shaking);

    mode Recover;
    Recover.name                    = "Recover";
    Recover.value                   = AORUS_MONITOR_MODE_RECOVER;
    Recover.flags                   = MODE_FLAG_HAS_SPEED | MODE_FLAG_HAS_BRIGHTNESS;
    Recover.color_mode              = MODE_COLORS_NONE;
    Recover.speed_min               = AORUS_MONITOR_SPEED_MIN;
    Recover.speed_max               = AORUS_MONITOR_SPEED_MAX;
    Recover.speed                   = AORUS_MONITOR_SPEED_DEFAULT;
    Recover.brightness_min          = AORUS_MONITOR_BRIGHTNESS_MIN;
    Recover.brightness_max          = AORUS_MONITOR_BRIGHTNESS_MAX;
    Recover.brightness              = AORUS_MONITOR_BRIGHTNESS_MAX;
    modes.push_back(Recover);

    mode DoubleMeteor;
    DoubleMeteor.name               = "Double Meteor";
    DoubleMeteor.value              = AORUS_MONITOR_MODE_DOUBLE_METEOR;
    DoubleMeteor.flags              = MODE_FLAG_HAS_SPEED | MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_MODE_SPECIFIC_COLOR;
    DoubleMeteor.color_mode         = MODE_COLORS_MODE_SPECIFIC;
    DoubleMeteor.colors_min         = 1;
    DoubleMeteor.colors_max         = 1;
    DoubleMeteor.colors.resize(1);
    DoubleMeteor.colors[0]          = AORUS_MONITOR_DEFAULT_COLOR;
    DoubleMeteor.speed_min          = AORUS_MONITOR_SPEED_MIN;
    DoubleMeteor.speed_max          = AORUS_MONITOR_SPEED_MAX;
    DoubleMeteor.speed              = AORUS_MONITOR_SPEED_DEFAULT;
    DoubleMeteor.brightness_min     = AORUS_MONITOR_BRIGHTNESS_MIN;
    DoubleMeteor.brightness_max     = AORUS_MONITOR_BRIGHTNESS_MAX;
    DoubleMeteor.brightness         = AORUS_MONITOR_BRIGHTNESS_MAX;
    modes.push_back(DoubleMeteor);

    mode ColorStack;
    ColorStack.name                 = "Color Stack";
    ColorStack.value                = AORUS_MONITOR_MODE_COLOR_STACK;
    ColorStack.flags                = MODE_FLAG_HAS_SPEED | MODE_FLAG_HAS_BRIGHTNESS;
    ColorStack.color_mode           = MODE_COLORS_NONE;
    ColorStack.speed_min            = AORUS_MONITOR_SPEED_MIN;
    ColorStack.speed_max            = AORUS_MONITOR_SPEED_MAX;
    ColorStack.speed                = AORUS_MONITOR_SPEED_DEFAULT;
    ColorStack.brightness_min       = AORUS_MONITOR_BRIGHTNESS_MIN;
    ColorStack.brightness_max       = AORUS_MONITOR_BRIGHTNESS_MAX;
    ColorStack.brightness           = AORUS_MONITOR_BRIGHTNESS_MAX;
    modes.push_back(ColorStack);

    mode ColorRain;
    ColorRain.name                  = "Color Rain";
    ColorRain.value                 = AORUS_MONITOR_MODE_COLOR_RAIN;
    ColorRain.flags                 = MODE_FLAG_HAS_SPEED | MODE_FLAG_HAS_BRIGHTNESS;
    ColorRain.color_mode            = MODE_COLORS_NONE;
    ColorRain.speed_min             = AORUS_MONITOR_SPEED_MIN;
    ColorRain.speed_max             = AORUS_MONITOR_SPEED_MAX;
    ColorRain.speed                 = AORUS_MONITOR_SPEED_DEFAULT;
    ColorRain.brightness_min        = AORUS_MONITOR_BRIGHTNESS_MIN;
    ColorRain.brightness_max        = AORUS_MONITOR_BRIGHTNESS_MAX;
    ColorRain.brightness            = AORUS_MONITOR_BRIGHTNESS_MAX;
    modes.push_back(ColorRain);

    mode Off;
    Off.name                        = "Off";
    Off.value                       = AORUS_MONITOR_MODE_OFF;
    Off.flags                       = 0;
    Off.color_mode                  = MODE_COLORS_NONE;
    modes.push_back(Off);

    SetupZones();
}

RGBController_GigabyteAorusMonitor::~RGBController_GigabyteAorusMonitor()
{
    Shutdown();

    delete controller;
}

void RGBController_GigabyteAorusMonitor::SetupZones()
{
    /*---------------------------------------------------------*\
    | The effects run on the whole bar, so it's one zone with   |
    | one LED until per-LED control is worked out               |
    \*---------------------------------------------------------*/
    zone light_bar_zone;
    light_bar_zone.name         = "Light Bar";
    light_bar_zone.type         = ZONE_TYPE_SINGLE;
    light_bar_zone.leds_min     = 1;
    light_bar_zone.leds_max     = 1;
    light_bar_zone.leds_count   = 1;
    zones.push_back(light_bar_zone);

    led light_bar_led;
    light_bar_led.name          = "Light Bar";
    leds.push_back(light_bar_led);

    SetupColors();
}

void RGBController_GigabyteAorusMonitor::DeviceUpdateLEDs()
{
    /*---------------------------------------------------------*\
    | This device has no per-LED modes                          |
    \*---------------------------------------------------------*/
}

void RGBController_GigabyteAorusMonitor::DeviceUpdateZoneLEDs(int /*zone*/)
{
    /*---------------------------------------------------------*\
    | This device has no per-LED modes                          |
    \*---------------------------------------------------------*/
}

void RGBController_GigabyteAorusMonitor::DeviceUpdateSingleLED(int /*led*/)
{
    /*---------------------------------------------------------*\
    | This device has no per-LED modes                          |
    \*---------------------------------------------------------*/
}

void RGBController_GigabyteAorusMonitor::DeviceUpdateMode()
{
    RGBColor        color       = AORUS_MONITOR_DEFAULT_COLOR;
    unsigned char   speed       = AORUS_MONITOR_SPEED_DEFAULT;
    unsigned char   brightness  = AORUS_MONITOR_BRIGHTNESS_MAX;

    if(modes[active_mode].color_mode == MODE_COLORS_MODE_SPECIFIC)
    {
        color                   = modes[active_mode].colors[0];
    }

    if(modes[active_mode].flags & MODE_FLAG_HAS_SPEED)
    {
        speed                   = (unsigned char)modes[active_mode].speed;
    }

    if(modes[active_mode].flags & MODE_FLAG_HAS_BRIGHTNESS)
    {
        brightness              = (unsigned char)modes[active_mode].brightness;
    }

    controller->SetMode((unsigned char)modes[active_mode].value, speed, brightness, RGBGetRValue(color), RGBGetGValue(color), RGBGetBValue(color));
}
