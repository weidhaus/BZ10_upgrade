# Bezzera BZ10 upgrade

Electronics upgrades for the Bezzera BZ10 (heat exchanger, 1.5 L boiler,
vibratory pump, electrically heated group).

This repository has two parts:

| Folder | What it is | Status |
| --- | --- | --- |
| [`firmware/`](firmware/) | **Add-on monitor.** ESP32 + 2.8" display mounted outside the machine. Shows pump pressure, an automatic shot timer, and boiler/group temperatures. Reads sensors only and switches nothing. | Active (Stages A + B) |
| [`legacy/`](legacy/) | The original project by ggramlich26: a full replacement of the stock electronics with a custom PCB, PID control of boiler and group, volumetric dosing, web UI. | Archived as-is, not maintained here |

**Read [SAFETY.md](SAFETY.md) before you open the machine.**

## Add-on monitor

### What it does
- Pump pressure from a 0 to 12 bar transducer teed into the pump-gauge line.
- Shot timer that starts and stops on its own from the pressure curve. Flushes shorter than 5 s are ignored.
- Live pressure plot during the shot, plus the duration and peak pressure of the last shot.
- Boiler and group temperatures from two K-type thermocouples. The boiler value turns red at 130 °C (the boiler's rated maximum is 140 °C).
- A sensor that stops answering shows `--`, not a stale number.
- Optional: a read-only web page with the same values and the last 10 shots (`http://bz10.local`).

### Hardware

| Part | Notes |
| --- | --- |
| ESP32 DevKitC V4 (ESP32-WROOM-32) | Plugs into the AZ-Touch MOD board |
| AZ-Delivery AZ-Touch MOD 2.8" | ILI9341 display. Needs 9 to 35 V DC on its terminal block (use a 12 V adapter). |
| Pressure transducer, 0 to 1.2 MPa, 5 V, 0.5 to 4.5 V out | Teed into the line feeding the pump dial |
| ADS1115 module | Reads the transducer through a 10 kΩ / 20 kΩ divider |
| 2x MAX31855 + K-type thermocouple | Boiler shell and group body |

Wiring: [docs/wiring.md](docs/wiring.md). All pins live in [`firmware/include/config.h`](firmware/include/config.h).

### Build and flash

Install [PlatformIO](https://platformio.org/install), then:

```sh
cd firmware
pio test -e native                         # unit tests on your computer
pio run -e azdelivery_devkitc -t upload    # build and flash over USB
pio device monitor                         # serial log
```

**Flash with the machine unplugged from the mains.** The ESP32 is powered by
USB or the 12 V adapter, never by the machine.

### Optional Wi-Fi page
Copy `firmware/include/secrets.example.h` to `firmware/include/secrets.h` and
fill in your network. `secrets.h` is git-ignored. **Never commit it: this
repository is public.** Without `secrets.h` the monitor runs without Wi-Fi.

The page is read-only and has no login. Anyone on your home network can see
the values, but nobody can change anything.

### Code layout

```
firmware/
  platformio.ini        build environments (ESP32 + host tests)
  include/config.h      pins, sensor ranges, thresholds
  src/main.cpp          sensors, display, web page
  lib/core/             hardware-independent logic (pressure maths, shot timer)
  test/test_core/       unit tests for lib/core, run on the host and in CI
```

CI (GitHub Actions) runs the unit tests and builds the firmware on every change under `firmware/`.

## Roadmap

1. **Stage A:** pressure + shot timer (this code)
2. **Stage B:** temperatures (this code)
3. **Stage C:** PID boiler control with an SSR. First mains work. Not started.
4. **Stage D:** pump control / pressure profiling. Not started.

## License

GPL-3.0, see [LICENSE](LICENSE). The `legacy/` code is by the original author
under the same license.
