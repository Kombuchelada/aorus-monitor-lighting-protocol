// Checks the reports the sample driver builds against vectors/protocol-vectors.txt, the
// bytes Glowbar sends to a real FO32U2P. No device and no OpenRGB are involved: hidapi is
// replaced by the recorder below.
//
//   test/run.sh        builds this and runs it
//
// For every effect line in the vectors it makes a fresh driver over a fake controller,
// asks for that effect, and expects exactly: info query, reset, apply, strip control off,
// the effect report, apply. Asking again must send only the effect report and apply.

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "GigabyteAorusMonitorController.h"

typedef std::vector<unsigned char> Report;

struct hid_device_
{
    std::vector<Report> sent;
    Report              info_reply;
    bool                closed = false;
};

int hid_send_feature_report(hid_device* dev, const unsigned char* data, size_t length)
{
    dev->sent.push_back(Report(data, data + length));
    return (int)length;
}

int hid_get_feature_report(hid_device* dev, unsigned char* data, size_t length)
{
    size_t count = dev->info_reply.size() < length ? dev->info_reply.size() : length;
    memcpy(data, dev->info_reply.data(), count);
    return (int)count;
}

void hid_close(hid_device* dev)
{
    dev->closed = true;
}

static int failures = 0;

static void expect(bool ok, const std::string& what)
{
    if(!ok)
    {
        printf("FAIL  %s\n", what.c_str());
        failures++;
    }
}

static Report from_hex(const std::string& hex)
{
    Report bytes;
    for(size_t i = 0; i + 1 < hex.size(); i += 2)
    {
        bytes.push_back((unsigned char)strtoul(hex.substr(i, 2).c_str(), nullptr, 16));
    }
    return bytes;
}

// The info reply of an FO32U2P as far as it's known: firmware bytes 00 00 04 00.
static Report info_reply(unsigned char fw0, unsigned char fw1, unsigned char fw2, unsigned char fw3)
{
    Report reply(64, 0x00);
    reply[0] = 0xCC;
    reply[4] = fw0;
    reply[5] = fw1;
    reply[6] = fw2;
    reply[7] = fw3;
    return reply;
}

int main(int argc, char** argv)
{
    if(argc != 2)
    {
        printf("usage: check-reports <protocol-vectors.txt>\n");
        return 2;
    }

    const std::map<std::string, unsigned char> modes =
    {
        { "staticColor",  AORUS_MONITOR_MODE_STATIC        }, { "pulse",       AORUS_MONITOR_MODE_PULSE       },
        { "flash",        AORUS_MONITOR_MODE_FLASH         }, { "doubleFlash", AORUS_MONITOR_MODE_DOUBLE_FLASH },
        { "colorCycle",   AORUS_MONITOR_MODE_COLOR_CYCLE   }, { "scanner",     AORUS_MONITOR_MODE_SCANNER     },
        { "expand",       AORUS_MONITOR_MODE_EXPAND        }, { "rainbowWave", AORUS_MONITOR_MODE_WAVE        },
        { "starSlide",    AORUS_MONITOR_MODE_STAR_SLIDE    }, { "meteor",      AORUS_MONITOR_MODE_METEOR      },
        { "shaking",      AORUS_MONITOR_MODE_SHAKING       }, { "recover",     AORUS_MONITOR_MODE_RECOVER     },
        { "doubleMeteor", AORUS_MONITOR_MODE_DOUBLE_METEOR }, { "colorStack",  AORUS_MONITOR_MODE_COLOR_STACK },
        { "colorRain",    AORUS_MONITOR_MODE_COLOR_RAIN    }, { "off",         AORUS_MONITOR_MODE_OFF         },
    };

    std::ifstream               file(argv[1]);
    std::string                 line;
    std::map<std::string, Report> control;
    int                         effects_checked = 0;
    std::map<std::string, int>  seen;

    if(!file)
    {
        printf("can't read %s\n", argv[1]);
        return 2;
    }

    while(std::getline(file, line))
    {
        if(line.empty() || line[0] == '#')
        {
            continue;
        }

        std::istringstream  fields(line);
        std::string         kind;
        fields >> kind;

        if(kind == "control")
        {
            std::string name, hex;
            fields >> name >> hex;
            control[name] = from_hex(hex);
            continue;
        }

        std::string name, color, hex;
        int         speed, brightness;
        fields >> name >> speed >> brightness >> color >> hex;

        const Report    wanted  = from_hex(hex);
        const Report    rgb     = from_hex(color);
        std::string     what    = name + " speed " + std::to_string(speed) + " brightness " + std::to_string(brightness) + " color " + color;

        expect(modes.count(name) == 1, "the vectors name an effect the driver has no mode for: " + name);
        if(modes.count(name) != 1)
        {
            continue;
        }
        seen[name]++;

        hid_device device;
        device.info_reply = info_reply(0x00, 0x00, 0x04, 0x00);
        {
            GigabyteAorusMonitorController controller(&device, "fake", "Gigabyte AORUS Monitor");

            expect(controller.IsSupported(), what + ": firmware 00 00 04 00 is supported");
            expect(device.sent.size() == 1 && device.sent[0] == control["queryInfo"], what + ": finding the device sends only the info query");

            controller.SetMode(modes.at(name), (unsigned char)speed, (unsigned char)brightness, rgb[0], rgb[1], rgb[2]);

            expect(device.sent.size() == 6, what + ": the first effect is six reports, got " + std::to_string(device.sent.size()));
            if(device.sent.size() == 6)
            {
                expect(device.sent[1] == control["reset"], what + ": reset comes second");
                expect(device.sent[2] == control["apply"], what + ": apply follows the reset");
                expect(device.sent[3] == control["disableStripStreaming"], what + ": then strip control off");
                expect(device.sent[4] == wanted, what + ": the effect report matches the vector");
                expect(device.sent[5] == control["apply"], what + ": apply follows the effect");
            }

            controller.SetMode(modes.at(name), (unsigned char)speed, (unsigned char)brightness, rgb[0], rgb[1], rgb[2]);

            expect(device.sent.size() == 8, what + ": a second effect adds two reports");
            if(device.sent.size() == 8)
            {
                expect(device.sent[6] == wanted, what + ": the second effect report matches the vector");
                expect(device.sent[7] == control["apply"], what + ": apply follows the second effect");
            }
        }
        expect(device.closed, what + ": the device is closed when the driver goes away");
        effects_checked++;
    }

    expect(control.size() == 4, "the vectors have the four control reports");
    expect(seen.size() == AORUS_MONITOR_MODE_COUNT, "the vectors cover all 16 effects, got " + std::to_string(seen.size()));

    // Firmware the command set doesn't apply to gets the info query and nothing else.
    {
        hid_device device;
        device.info_reply = info_reply(0x02, 0x00, 0x03, 0x00);
        GigabyteAorusMonitorController controller(&device, "fake", "Gigabyte AORUS Monitor");

        expect(!controller.IsSupported(), "firmware 02 00 03 00 is not supported");
        expect(controller.GetFirmwareVersion() == "2.0.3.0", "the firmware version is the four bytes in order, got " + controller.GetFirmwareVersion());
        controller.SetMode(AORUS_MONITOR_MODE_STATIC, 3, 10, 0xFF, 0x00, 0x00);
        expect(device.sent.size() == 1, "nothing but the info query goes to unsupported firmware");
    }

    // The other half of the check: first firmware byte 1.
    {
        hid_device device;
        device.info_reply = info_reply(0x01, 0x00, 0x00, 0x00);
        GigabyteAorusMonitorController controller(&device, "fake", "Gigabyte AORUS Monitor");

        expect(controller.IsSupported(), "firmware 01 00 00 00 is supported");
    }

    // A reply that is cut short is no reply.
    {
        hid_device device;
        device.info_reply = Report(8, 0x00);
        device.info_reply[6] = 0x04;
        GigabyteAorusMonitorController controller(&device, "fake", "Gigabyte AORUS Monitor");

        expect(!controller.IsSupported(), "a short info reply is not supported");
        controller.SetMode(AORUS_MONITOR_MODE_STATIC, 3, 10, 0xFF, 0x00, 0x00);
        expect(device.sent.size() == 1, "nothing but the info query follows a short reply");
    }

    // A mode number past the last one sends nothing.
    {
        hid_device device;
        device.info_reply = info_reply(0x00, 0x00, 0x04, 0x00);
        GigabyteAorusMonitorController controller(&device, "fake", "Gigabyte AORUS Monitor");

        controller.SetMode(AORUS_MONITOR_MODE_COUNT, 3, 10, 0xFF, 0x00, 0x00);
        expect(device.sent.size() == 1, "an unknown mode sends nothing");
    }

    if(failures > 0)
    {
        printf("%d checks failed\n", failures);
        return 1;
    }

    printf("ok: %d effect reports and the setup sequence match the vectors\n", effects_checked);
    return 0;
}
