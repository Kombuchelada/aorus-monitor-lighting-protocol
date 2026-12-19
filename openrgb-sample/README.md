# Sample OpenRGB controller for the AORUS monitor light bar

A working starting point for whoever adds these monitors to OpenRGB. It's a complete
controller in OpenRGB's layout and style: detector, driver and `RGBController`.

**Read this before you use it.**

- **It was written by an AI assistant** (Claude), directed by this repository's owner.
- **OpenRGB doesn't accept AI-generated submissions.** Its
  [contributing guide](https://gitlab.com/CalcProgrammer1/OpenRGB/-/blob/master/CONTRIBUTING.md)
  says so, and says that you're expected to fully understand and have manually vetted
  whatever you submit. So this is not a merge request waiting to be opened. It's a
  reference to read next to [PROTOCOL.md](../PROTOCOL.md) while you write your own. If you
  maintain OpenRGB and would rather nobody started from this, that's your call to make and
  this page says plainly what it is.
- **It has never been run against a monitor.** See what was and wasn't checked below.

## What's here

| File | What it is |
| --- | --- |
| `Controllers/GigabyteAorusMonitorController/GigabyteAorusMonitorController.{h,cpp}` | The driver: reads the controller's info, checks the firmware, builds and sends the reports. It depends only on hidapi |
| `Controllers/GigabyteAorusMonitorController/GigabyteAorusMonitorControllerDetect.cpp` | The detector, registered for `048D:8295`, usage page `0xFF89`, usage `0xCC` |
| `Controllers/GigabyteAorusMonitorController/RGBController_GigabyteAorusMonitor.{h,cpp}` | The `RGBController`: one zone, 16 modes with their color, speed and brightness settings |
| `test/check-reports.cpp`, `test/run.sh` | Runs the driver against a fake device and compares every report with the vectors |
| `test/build-in-openrgb.sh` | Builds OpenRGB with the sample added, in Docker |
| `LICENSE` | GPL-2.0, OpenRGB's license, which the sample's files carry (`GPL-2.0-or-later`). The rest of this repository is MIT |

## What was checked

- **The bytes.** `test/run.sh` runs the driver with hidapi replaced by a recorder. For each
  of the 108 effect reports in [the vectors](../vectors/protocol-vectors.txt) (every effect
  at every speed, Static at every brightness, out-of-range values) it checks that the driver
  sends exactly the info query, the reset, apply, strip control off, that effect report and
  apply, and only the effect report and apply the second time. Those vectors are what
  Glowbar sends to a real FO32U2P. It also checks that firmware which fails the check gets
  the info query and nothing more.
- **That it builds in OpenRGB.** `test/build-in-openrgb.sh` compiled and linked it into
  OpenRGB `master` at commit `b387c49f` (2026-12-18) on Debian 13 with no compiler warnings
  in the sample's files, and the resulting `openrgb --list-devices` ran and exited normally
  with no device present.

## What wasn't

- **Nothing here has talked to a monitor.** The driver's reports match bytes that are known
  to work, but OpenRGB with this controller has never been started with a monitor attached:
  not detection, not the mode list in the interface, not one effect.
- **Windows and macOS.** Built and run on Linux only.
- **The `RGBController` half** has no test beyond compiling: which flags each mode has, what
  the interface then shows, how profiles save it.
- **Whether the names and choices are what OpenRGB's maintainers want.** A developer on
  [issue #260](https://gitlab.com/CalcProgrammer1/OpenRGB/-/issues/260) asked for a monitor
  controller inside the RGB Fusion 2 USB folder. This sample is a folder of its own, named
  like the other `GigabyteAorus*` controllers, because that keeps it readable on its own.

## Choices it makes that you may want to change

- **It sends nothing but the info query when the device is found.** The setup reports
  (reset, apply, strip control off) go out just before the first effect, so starting OpenRGB
  doesn't change the light bar. That's the order Glowbar uses.
- **It refuses unsupported firmware** in the detector, logging the version, so those
  monitors don't show up at all.
- **Speed and brightness are the monitor's own steps**: speed 1 to 6, brightness 1 to 10
  (sent as 15 % to 100 %). The driver holds the times as a table per effect and speed.
- **Mode names** follow OpenRGB's common names where one fits (Breathing, Flashing,
  Spectrum Cycle, Rainbow Wave) and the monitor's own elsewhere.
- **The modes that draw in the firmware's own colors** are still sent a color, as Glowbar
  does: a fixed orange.
- **No Direct mode**, because per-LED control isn't worked out
  ([PROTOCOL.md](../PROTOCOL.md#what-isnt-known)). The bar is one zone with one LED.
- **No save flags.** The monitor doesn't keep the effect through a power cycle of its
  controller.
- **It doesn't send the effect again when the monitor wakes.** The monitor forgets the
  effect whenever it cuts power to its USB section, so the device disappears and comes back
  with its factory effect. Whatever OpenRGB does on a device reappearing is all that
  happens.

## Running the checks

```sh
openrgb-sample/test/run.sh                                  # needs g++
openrgb-sample/test/build-in-openrgb.sh ~/src/OpenRGB       # needs Docker; several minutes
```

Neither touches a device.

## Trying it for real

Copy `Controllers/GigabyteAorusMonitorController` into an OpenRGB checkout's `Controllers`
folder, run `qmake` again so it picks the new files up, and build. On Linux the device node
is root-only until OpenRGB's udev rules, rebuilt with this detector in them, are installed.
Then the first things to look at on a monitor are the ones listed under "What wasn't".
