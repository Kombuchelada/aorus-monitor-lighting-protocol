# AORUS monitor lighting protocol

How to control the RGB light bar on GIGABYTE AORUS FO-series monitors over USB, written down
so that someone can add these monitors to [OpenRGB](https://openrgb.org) or any other
lighting program.

The light bar's controller is an ITE USB HID device, `048d:8295`. GIGABYTE's own software for
it runs only on Windows, and OpenRGB doesn't support it yet
([issue #260](https://gitlab.com/CalcProgrammer1/OpenRGB/-/issues/260) asks for a monitor
with the same ID). It turns out to speak the same report format as the RGB Fusion 2 USB
controllers on GIGABYTE motherboards, which OpenRGB already drives, with its own set of
effects.

## What's here

| File | What it is |
| --- | --- |
| [PROTOCOL.md](PROTOCOL.md) | The whole protocol: the device, the reports, the order to send them in, and every effect's values at every speed |
| [OPENRGB.md](OPENRGB.md) | The protocol lined up against OpenRGB's RGB Fusion 2 USB controller: what's shared, what differs, and what's still open |
| [effect-reports.md](effect-reports.md) | Every effect report decoded field by field (generated from the vectors) |
| [vectors/protocol-vectors.txt](vectors/protocol-vectors.txt) | The exact 64 bytes of every report: 4 control reports and 108 effect reports |
| [device/](device/) | The controller's USB descriptors, HID report descriptor and info reply, from an FO32U2P |
| [tools/](tools/) | Two small Python scripts that decode the vectors and check the documents against them |
| [openrgb-sample/](openrgb-sample/) | A sample OpenRGB controller to base a real one on. AI-written, never run on a monitor: [read its page first](openrgb-sample/README.md) |

## Which monitors

| Monitor | Status |
| --- | --- |
| AORUS FO32U2P | Every report here has been sent to one. All 16 effects work |
| AORUS FO32U2, FO27Q3 | Untried. They share the FO32U2P's user manual, which lists the same light bar settings |
| Other AORUS monitors | Unknown. The controller's firmware version says whether it takes this command set ([PROTOCOL.md](PROTOCOL.md#info-reply)) |

## How this was made

Plainly, because it matters to some projects:

- This repository was written with an AI coding assistant (Claude), directed by its owner.
  So was [Glowbar](https://github.com/Kombuchelada/glowbar), the macOS and Linux program
  these reports come from.
- The reports are not guesses. Glowbar sends exactly these bytes to the owner's FO32U2P,
  and its two encoders (Swift and Rust) are both tested against
  [the vectors](vectors/protocol-vectors.txt). The descriptors in [device/](device/) were
  read from that monitor.
- **Nothing here is a submission to OpenRGB.** OpenRGB
  [doesn't accept AI-generated submissions](https://gitlab.com/CalcProgrammer1/OpenRGB/-/blob/master/CONTRIBUTING.md),
  and expects contributors to understand and vet what they submit. The documents describe a
  device. [openrgb-sample/](openrgb-sample/) is a sample controller, AI-written like the
  rest and labelled so in every file, for a person to read and base their own work on. If
  you maintain a project with a rule like that and would rather not use any of this, that's
  understood.
- What hasn't been tried is said so, in [PROTOCOL.md](PROTOCOL.md#what-isnt-known) and
  [OPENRGB.md](OPENRGB.md#things-to-settle-while-writing-it).

## Checking it

```sh
tools/decode-vectors.py --check   # effect-reports.md is what the vectors decode to
tools/check-tables.py             # the tables in PROTOCOL.md match the vectors
openrgb-sample/test/run.sh        # the sample controller sends exactly the vectors' bytes
```

The first two need only Python 3 and the third only g++. They read files and send nothing
to any device.

The vectors are a copy of
[`docs/protocol-vectors.txt`](https://github.com/Kombuchelada/glowbar/blob/818301ac0cfcecd311da03d7bbc8c483f0dbe775/docs/protocol-vectors.txt)
from Glowbar, where the Swift encoder writes the file and both test suites check every line
of it.

## Trying it on a monitor

[Glowbar](https://github.com/Kombuchelada/glowbar) has a command-line tool for macOS and
Linux. `glowbar info` only reads the controller's identity, and `glowbar set <effect>` sends
one effect, so you can watch what each report does before writing anything.

## Help wanted

- Someone to write the OpenRGB controller. [OPENRGB.md](OPENRGB.md) and
  [openrgb-sample/](openrgb-sample/) are for you.
- Anyone with another AORUS monitor: what `glowbar info` prints on it, and whether the
  effects work.
- Per-LED control of the bar, which isn't worked out
  ([PROTOCOL.md](PROTOCOL.md#what-isnt-known)).

Open an issue here with what you find. The owner has an FO32U2P and can try things on it.

## Disclaimer and license

This is an independent project. It isn't affiliated with, endorsed by or supported by
GIGABYTE Technology Co., Ltd. GIGABYTE and AORUS are trademarks of their owners and are used
here only to say which monitors this is about. Sending commands to your monitor is at your
own risk.

[MIT](LICENSE), except [openrgb-sample/](openrgb-sample/), which is
[GPL-2.0-or-later](openrgb-sample/LICENSE) like OpenRGB. The facts about the device aren't
anyone's to license; use them however you like.
