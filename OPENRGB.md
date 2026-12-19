# Notes for adding these monitors to OpenRGB

For whoever writes the OpenRGB controller. This page lines the monitor's protocol
([PROTOCOL.md](PROTOCOL.md)) up against what OpenRGB already has, so you can see how much is
shared and what's different.

**This page and the sample are not a submission.** OpenRGB's
[contributing guide](https://gitlab.com/CalcProgrammer1/OpenRGB/-/blob/master/CONTRIBUTING.md)
doesn't accept AI-generated submissions, and this repository was written with an AI
assistant ([README](README.md#how-this-was-made)). This page gives the facts about the
device, and [openrgb-sample/](openrgb-sample/) has a sample controller built from them. The
controller that goes to OpenRGB has to be written, understood and tested by a person.

OpenRGB references are to `master` at commit `b387c49f` (2026-12-18).

## Where it stands in OpenRGB

- Not supported. No detector lists product ID `0x8295`.
- [Issue #260](https://gitlab.com/CalcProgrammer1/OpenRGB/-/issues/260) (2020, open, "Step 2:
  Preliminary Analysis") asks for the AORUS FI27Q-P, which has the same `048d:8295` ID. It
  has no code. In its comments a developer asked for a monitor controller beside the
  motherboard one, in the same folder.

## It's the RGB Fusion 2 USB family

`Controllers/GigabyteRGBFusion2USBController/` drives ITE controllers on GIGABYTE
motherboards. Its detectors match vendor `0x048D`, usage page `0xFF89` and usage `0xCC` for
product IDs `0x8297`, `0x8950`, `0x5702` and `0x5711`. The monitor's controller has the same
vendor, usage page, usage and report ID, and its reports have the same layouts:

| This repository | In `GigabyteRGBFusion2USBController.h` |
| --- | --- |
| Effect block: zone select 0, zone select 1, reserved, mode, max brightness, min brightness, color 0, color 1, time 0–3, parameter 0–3 | `PktEffect`: `zone0`, `zone1`, `reserved0`, `effect_type`, `max_brightness`, `min_brightness`, `color0`, `color1`, `period0`–`period3`, `effect_param0`–`effect_param3` |
| Effect command, `0x20` / `0x21` | `PktEffect::header`, `0x20 + led` |
| Apply, `CC 28 <mask>` | `PktEffectApply` (`zone_sel0`) |
| Info query `CC 60` and its reply | `RefreshHardwareInfo()` and `IT8297Report` |
| `CC 32 00`, host-streamed strip control off | `SetStripBuiltinEffectState()`, which sends `CC 32 <mask>` |
| Color as `0x00RRGGBB` | `RGBToBGRColor()` on the way into `color0` |

So the transport, the packet structs and the info query can be shared or copied. The effects
can't.

## What's different on the monitor

**1. Zones.** The motherboard controller sends one effect report per LED header, with
`header = 0x20 + led` and `zone0 = 1 << led`, then applies with the mask of the zones it
changed. The monitor takes one effect report: command `0x21`, zone select 0 `0xFFFFFFFE`,
zone select 1 `0x1FF`, then apply with mask `03`. Those two zone values are constants.

**2. Brightness is a percentage.** The motherboard modes run `max_brightness` from 0 to 255.
The monitor takes 0 to 100, and its own menu only offers ten steps:
15, 20, 30, 40, 50, 60, 70, 80, 90, 100. Pulse, Wave, Expand, Scanner and Off are always
sent 100.

**3. The modes.** Modes 1, 2, 3, 4 and 6 mean the same thing in both (static, pulse, flash,
color cycle, wave), though with other times. The rest of the monitor's are its own:

| Mode | Monitor effect | Same number in `EffectType` |
| --- | --- | --- |
| 5 | Star Slide | not listed |
| 11 | Meteor | `EFFECT_WAVE3` |
| 12 | Shaking | `EFFECT_WAVE4` |
| 13 | Recover | not listed |
| 14 | Double Meteor | not listed |
| 15 | Color Stack | `EFFECT_DFLASH` (a label there; it's sent as mode 3) |
| 16 | Color Rain | not listed |
| 18 | Expand | not listed |
| 19 | Scanner | not listed |

Double Flash is done the same way in both: mode 3 with `effect_param2` = 2.

**4. Speed is a table, not a formula.** `SetLEDEffect()` computes periods from a speed
number. The monitor has six speeds per effect, and each is a fixed set of four times.
[PROTOCOL.md](PROTOCOL.md#effects) has every one.

**5. The firmware check.** The motherboard controller reads the info reply and carries on.
For the monitor, check it first: the command set here applies when the third firmware byte is
4 or the first is 1 (`fw_ver` bytes, so `(fw_ver >> 16) & 0xFF == 4 || (fw_ver & 0xFF) == 1`).
AORUS monitors with older lighting firmware take a different command set, which isn't
documented here.

**6. Setup.** The motherboard controller's constructor sends more than the monitor has ever
been sent: zero reports to `0x20`–`0x27`, apply with `CC 28 FF`, `CC 31 00`, and `CC 48 00`
when a flag in the info reply is set. Glowbar sends the monitor only this, in this order:
`CC 60` and GetFeature, `CC 20 01`, `CC 28 03`, `CC 32 00`. What the monitor does with the
other commands hasn't been tried. Adding `0x8295` to the existing detector as it is would
send them.

## What a monitor controller would expose

| | |
| --- | --- |
| Name | by model if you can tell them apart; the info reply's product string is empty on the FO32U2P, and the USB product string is `ITE Device(8595)` |
| Type | a monitor's light bar: one zone |
| Modes | the 16 effects, with color, speed and brightness offered as in [PROTOCOL.md](PROTOCOL.md#effects) |
| Speed | 6 steps (1 slowest to 6 fastest) |
| Brightness | 10 steps, sent as 15–100 % |
| Colors | one color per mode, for the 8 modes that use it; the others draw in the firmware's own colors |
| Direct (per-LED) mode | not known how; see below |
| Saving | the monitor doesn't keep the setting through a power cycle of its controller, and no save command is known |

Which modes take which settings:

| Effect | Color | Speed | Brightness |
| --- | --- | --- | --- |
| Static | yes | no | yes |
| Pulse | yes | yes | no |
| Flash | yes | yes | yes |
| Double Flash | yes | yes | yes |
| Color Cycle | no | yes | yes |
| Star Slide | yes | yes | yes |
| Wave | no | no | no |
| Meteor | yes | yes | yes |
| Shaking | yes | yes | yes |
| Recover | no | yes | yes |
| Double Meteor | yes | yes | yes |
| Color Stack | no | yes | yes |
| Color Rain | no | yes | yes |
| Expand | no | no | no |
| Scanner | no | no | no |
| Off | no | no | no |

## Things to settle while writing it

- **Direct mode.** OpenRGB's software effects work through a per-LED Direct mode. The motherboard
  controller streams LED data with `PktRGB` after turning the built-in strip effect off with
  `CC 32`. The monitor accepts `CC 32 00`, so it may take the same stream, but that hasn't
  been tried: not the header byte, not the LED count, not the color order. This is the main
  open question, and it needs someone at a monitor with a USB capture or patience.
- **The FI27Q-P and other models.** Issue #260's monitor has two lights. Whether its
  firmware passes the check above, and how its zones map, isn't known here.
- **It forgets on its own.** The controller loses the effect whenever the monitor cuts its
  power, including over and over while the display sleeps, and comes back with its factory
  effect. OpenRGB would need to send the mode again after the device reappears for the
  setting to hold.
- **Windows.** The device has two top-level HID collections, so Windows shows two device
  paths; the lighting one is usage `0xCC`, which is what `REGISTER_HID_DETECTOR_PU` matches
  on. Nothing here was run on Windows, and the new-device checklist asks for Windows and
  Linux.
- **Linux permissions.** The device node is root-only until a udev rule grants it. OpenRGB
  generates its rules from the detector metadata.

## Checking your work

- [vectors/protocol-vectors.txt](vectors/protocol-vectors.txt) has the exact 64 bytes for
  every effect at every speed, and for Static at every brightness. A controller that builds
  the same bytes for the same settings is sending what has been proven on the FO32U2P.
- The control reports are in the same file: `CC 60`, `CC 20 01`, `CC 28 03`, `CC 32 00`.
- [openrgb-sample/test/](openrgb-sample/test/) shows one way to do that check with no
  device: it swaps hidapi for a recorder and compares what the sample driver sends with the
  vectors.
- To see the reports on a real monitor before writing anything,
  [Glowbar](https://github.com/Kombuchelada/glowbar) has a command-line tool for macOS and
  Linux: `glowbar info` only reads, and `glowbar set <effect>` sends one effect.
- The owner of this repository has an FO32U2P and can try a build on Linux or macOS. Open an
  issue here.
