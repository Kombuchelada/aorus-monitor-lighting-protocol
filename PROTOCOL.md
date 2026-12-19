# Lighting protocol of AORUS FO-series monitors

How to drive the RGB light bar on the back of a GIGABYTE AORUS FO-series monitor over USB.
Everything here has been sent to a real AORUS FO32U2P by [Glowbar](https://github.com/Kombuchelada/glowbar),
from macOS and from Linux. What hasn't been tried is listed under
[What isn't known](#what-isnt-known).

## The device

| | |
| --- | --- |
| Bus | USB, full speed, behind the monitor's built-in hub |
| Vendor ID | `0x048D` (Integrated Technology Express) |
| Product ID | `0x8295` |
| Product string | `ITE Device(8595)` (it says 8595; the ID is 8295) |
| Interface | 0, HID |
| HID usage page / usage | `0xFF89` / `0xCC` |
| Report | feature report, ID `0xCC`, 64 bytes with the ID |

- The controller is only on the bus when the monitor's USB upstream cable (USB-C or USB-B)
  goes to the computer. A video cable alone doesn't bring it up. With the monitor's KVM, the
  active upstream port has to be this computer's.
- The interface has a second top-level collection (usage `0x10`, feature report `0x5A`, 16
  bytes). Nothing here uses it.
- Motherboard lighting controllers from the same vendor use the same usage page, usage and
  report ID under other product IDs, with a different set of effects. Match the product ID
  too, and check the firmware (below) before sending an effect.

[device/](device/) has the raw USB and HID report descriptors.

## Reports

Every transfer is a 64-byte HID **feature** report:

- byte 0: report ID, `0xCC`
- byte 1: command
- bytes 2–63: the command's payload, zero-filled

Send with SetFeature (`hid_send_feature_report`, `HIDIOCSFEATURE`, `IOHIDDeviceSetReport`
with the feature type). The one reply, to the info query, is read with GetFeature for report
`0xCC`. Glowbar sends the reports back to back with no delay between them.

### Commands

| Byte 1 | Meaning | Payload |
| --- | --- | --- |
| `0x60` | Query info | none. Then GetFeature returns the 64-byte info reply |
| `0x20` | Effect for zone 0 | 32-byte effect block from byte 2 |
| `0x21` | Effect for zone 1 | 32-byte effect block from byte 2 |
| `0x28` | Apply the effects that were sent | byte 2 = zone bit mask |
| `0x32` | Host-streamed strip control | byte 2 = enable bits; `0` turns it off |

An effect report only latches the effect. Nothing changes on the light bar until the apply
report follows it.

### Info reply

| Offset | Size | Field |
| --- | --- | --- |
| 0 | 1 | report ID (`0xCC`) |
| 1 | 1 | product |
| 2 | 1 | device number |
| 3 | 1 | strip detect |
| 4 | 4 | firmware version, one byte per part |
| 12 | 28 | product string, NUL-padded |
| 40 | 16 | calibration |
| 56 | 4 | chip ID, little-endian |

The controller takes the command set described here when

```
reply[6] == 4  ||  reply[4] == 1
```

that is, when the third firmware byte is 4 or the first is 1. Glowbar sends nothing but the
query to a controller that fails this check. On the FO32U2P the firmware bytes are
`00 00 04 00`, the product string is empty and the chip ID is 0
([device/info-reply.txt](device/info-reply.txt)).

### Effect block

32 bytes at report bytes 2–33, little-endian. Offsets are within the block; add 2 for the
offset in the report.

| Offset | Size | Field | Value on FO-series monitors |
| --- | --- | --- | --- |
| 0 | 4 | zone select 0 | always `0xFFFFFFFE` |
| 4 | 4 | zone select 1 | always `0x000001FF` |
| 8 | 1 | reserved | 0 |
| 9 | 1 | mode | the effect, see below |
| 10 | 1 | max brightness | percent, 0–100 |
| 11 | 1 | min brightness | 0 |
| 12 | 4 | color 0 | `0x00RRGGBB`, so the bytes go blue, green, red, 0 |
| 16 | 4 | color 1 | 0, except Wave |
| 20 | 2 | time 0 | milliseconds |
| 22 | 2 | time 1 | milliseconds |
| 24 | 2 | time 2 | milliseconds |
| 26 | 2 | time 3 | milliseconds |
| 28 | 1 | parameter 0 | 7 on the effects that cycle through the rainbow |
| 29 | 1 | parameter 1 | |
| 30 | 1 | parameter 2 | the number of flashes on Flash and Double Flash |
| 31 | 1 | parameter 3 | 0 |

The effect report for these monitors always uses command `0x21`. A whole effect report
looks like this (Static, 40 % brightness, color `12AB34`):

```
CC 21 FE FF FF FF FF 01 00 00 00 01 28 00 34 AB 12 00 00 00 ... 00
      └─ zone 0 ─┘ └─ zone 1 ─┘ │  │  │  │  └─ color 0 ┘
                                │  │  │  └ min brightness
                                │  │  └ max brightness (0x28 = 40)
                                │  └ mode (1 = Static)
                                └ reserved
```

## Sequence

Once, when the controller is opened:

1. `CC 60`, then GetFeature. Check the firmware as above and stop if it doesn't match.
2. `CC 20 01` (an effect report for zone 0 whose block is all zeros but its first byte),
   then `CC 28 03`.
3. `CC 32 00`: turn off host-streamed strip control.

Then for every change:

4. `CC 21 <effect block>`, then `CC 28 03`.

The apply report's zone mask is always `03`.

## Effects

The firmware has 16 lighting effects, and each is one effect block. Three user settings go
into it:

- **Color**: 24-bit RGB, into color 0.
- **Brightness**: 10 levels, sent as a percentage in max brightness:
  `15, 20, 30, 40, 50, 60, 70, 80, 90, 100`.
- **Speed**: 6 levels, slowest to fastest, each selecting a set of times.

Not every effect uses all three. The firmware draws some in its own colors, some at one
speed and some at full brightness.

| Effect | Mode | Uses color | Uses speed | Uses brightness | What it looks like |
| --- | --- | --- | --- | --- | --- |
| Static | 1 | yes | no | yes | solid color |
| Pulse | 2 | yes | yes | no | fades in and out |
| Flash | 3 | yes | yes | yes | blinks once per cycle |
| Double Flash | 3 | yes | yes | yes | blinks twice per cycle |
| Color Cycle | 4 | no | yes | yes | steps through the rainbow |
| Star Slide | 5 | yes | yes | yes | a single light runs along the strip |
| Wave | 6 | no | no | no | rainbow colors flow left and right while the brightness rises and falls |
| Meteor | 11 | yes | yes | yes | a light with a fading tail sweeps along the strip |
| Shaking | 12 | yes | yes | yes | a block of light bounces back and forth |
| Recover | 13 | no | yes | yes | rainbow colors wipe across and fill the strip |
| Double Meteor | 14 | yes | yes | yes | two meteors start at the ends and cross in the middle |
| Color Stack | 15 | no | yes | yes | rainbow lights drop in and pile up |
| Color Rain | 16 | no | yes | yes | rainbow dots scroll along the strip |
| Expand | 18 | no | no | no | a block grows from the center to fill the bar, then shrinks; colors change |
| Scanner | 19 | no | no | no | a block slides back and forth over a solid bar; colors change each pass |
| Off | 1 | no | no | no | lights off |

The last column is how Glowbar describes each one in its own panel. Flash and Double Flash
share mode 3 and differ in parameter 2 (1 or 2 flashes). Off is Static with color 0 at
`0x000000`.

The fixed values:

| Effect | max brightness | color 0 | color 1 | parameters 0, 1, 2 |
| --- | --- | --- | --- | --- |
| Static | level | chosen | 0 | 0, 0, 0 |
| Pulse | 100 | chosen | 0 | 0, 1, 0 |
| Flash | level | chosen | 0 | 0, 1, 1 |
| Double Flash | level | chosen | 0 | 0, 1, 2 |
| Color Cycle | level | chosen (ignored) | 0 | 7, 0, 0 |
| Star Slide | level | chosen | 0 | 0, 1, 0 |
| Wave | 100 | chosen (ignored) | `0x0000F000` | 7, 1, 0 |
| Meteor | level | chosen | 0 | 0, 1, 0 |
| Shaking | level | chosen | 0 | 0, 1, 1 |
| Recover | level | chosen (ignored) | 0 | 0, 1, 1 |
| Double Meteor | level | chosen | 0 | 0, 1, 0 |
| Color Stack | level | chosen (ignored) | 0 | 0, 1, 2 |
| Color Rain | level | chosen (ignored) | 0 | 7, 1, 1 |
| Expand | 100 | chosen (ignored) | 0 | 0, 0, 0 |
| Scanner | 100 | `0x00FFFFFF` | 0 | 0, 0, 0 |
| Off | 100 | `0x00000000` | 0 | 0, 0, 0 |

"Chosen (ignored)" means Glowbar puts the chosen color there and the firmware doesn't show
it.

The times, in milliseconds, as `time 0, time 1, time 2, time 3`, by speed level:

| Effect | 1 (slowest) | 2 | 3 | 4 | 5 | 6 (fastest) |
| --- | --- | --- | --- | --- | --- | --- |
| Static, Off | 0, 0, 0, 0 | same | same | same | same | same |
| Pulse | 800, 220, 1090, 0 | 700, 220, 940, 0 | 600, 220, 790, 0 | 500, 220, 640, 0 | 450, 220, 565, 0 | 400, 220, 490, 0 |
| Flash | 100, 100, 2400, 0 | 100, 100, 2200, 0 | 100, 100, 2000, 0 | 100, 100, 1800, 0 | 100, 100, 1600, 0 | 100, 100, 1400, 0 |
| Double Flash | 100, 100, 2600, 0 | 100, 100, 2400, 0 | 100, 100, 2200, 0 | 100, 100, 2000, 0 | 100, 100, 1800, 0 | 100, 100, 1600, 0 |
| Color Cycle | 2500, 2400, 0, 0 | 1200, 1100, 0, 0 | 1100, 1000, 0, 0 | 1000, 900, 0, 0 | 900, 800, 0, 0 | 800, 700, 0, 0 |
| Star Slide | 240, 0, 0, 0 | 176, 0, 0, 0 | 150, 0, 0, 0 | 128, 0, 0, 0 | 101, 0, 0, 0 | 64, 0, 0, 0 |
| Wave | 123, 1600, 3200, 512 | same | same | same | same | same |
| Meteor | 204, 704, 20, 512 | 172, 544, 20, 512 | 188, 380, 20, 512 | 108, 348, 20, 512 | 76, 256, 20, 512 | 44, 128, 20, 512 |
| Shaking | 160, 150, 100, 100 | 120, 150, 100, 100 | 80, 150, 100, 100 | 60, 150, 100, 100 | 40, 150, 100, 100 | 20, 150, 100, 100 |
| Recover | 288, 150, 100, 100 | 130, 150, 100, 100 | 100, 150, 100, 100 | 80, 150, 100, 100 | 60, 150, 100, 100 | 40, 150, 100, 100 |
| Double Meteor | 192, 0, 0, 492 | 160, 0, 0, 460 | 128, 0, 0, 300 | 96, 0, 0, 256 | 64, 0, 0, 192 | 48, 0, 0, 96 |
| Color Stack | 112, 0, 0, 0 | 96, 0, 0, 0 | 80, 0, 0, 0 | 64, 0, 0, 0 | 48, 0, 0, 0 | 32, 0, 0, 0 |
| Color Rain | 160, 64, 0, 0 | 144, 64, 0, 0 | 128, 64, 0, 0 | 112, 64, 0, 0 | 96, 64, 0, 0 | 80, 64, 0, 0 |
| Expand | 64, 0, 384, 300 | same | same | same | same | same |
| Scanner | 48, 0, 0, 0 | same | same | same | same | same |

[effect-reports.md](effect-reports.md) has the same values decoded from the test vectors,
one row per effect and speed, and [vectors/protocol-vectors.txt](vectors/protocol-vectors.txt)
has the complete 64-byte reports. `tools/check-tables.py` checks the tables above against
the vectors.

## What the monitor does on its own

- **It forgets.** The light bar keeps the effect only while its controller has power. When
  the monitor is switched to another computer, unplugged, or cuts power to its USB section
  while the display sleeps, the controller comes back showing its factory effect. A program
  that wants its setting to stick has to send it again each time the controller reappears
  on the bus. [This write-up](https://kombuchelada.github.io/glowbar/posts/standby-usb-power-cycle/)
  has the details of the standby case.
- **Pulling only the USB cable doesn't reset it**, as long as the monitor keeps the
  controller powered: the bar goes on showing what it showed.
- Nothing described here saves a setting in the monitor.

## What isn't known

- **Per-LED control.** Command `0x32` turns "host-streamed strip control" off, which
  suggests the bar's LEDs can be driven individually. How to send the LED data, and how many
  LEDs the bar has, isn't known here.
- **The second zone.** Zone 0 only ever gets the reset report. What the two zones are on
  monitors with more than one light (the FI27Q-P has two) isn't known.
- **Other monitors.** Only the FO32U2P has been tried. The FO32U2 and FO27Q3 share its user
  manual, which lists the same light bar settings. Monitors with older lighting firmware fail
  the firmware check and haven't been sent anything.
- **Report `0x5A`** and the info reply's product, device number, strip detect and calibration
  bytes.
- **Windows.** The reports are the same on every system, but nothing here has been run on
  Windows.
