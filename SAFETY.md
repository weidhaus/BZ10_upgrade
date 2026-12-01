# Safety

An espresso machine combines 230 V mains, a 1.4 kW heater, and a boiler at
up to 1.5 bar and around 125 °C. Every rule below exists because people get
shocked or scalded doing this.

## Every time you open the machine
1. Switch it off, **pull the plug**, and keep the plug where you can see it.
2. Let it cool for at least an hour. Open the steam valve to vent remaining pressure, and check that the boiler gauge reads 0.
3. Photograph every connection before you unplug anything. Label wires.
4. Work on an outlet protected by an RCD (FI-Schalter in Germany).

## Stages A and B (this firmware)
- The monitor reads sensors only. Its electronics run on USB or a 12 V adapter and never connect to the machine's mains wiring.
- The pressure sensor sits in the **pressurised hot-water path**. Use fittings rated for the pressure and temperature. Leak-test cold first, then hot with the case open, before closing the case.
- Route sensor wires away from the heating elements, the pressurestat terminals, and every mains connection. Use heat-rated wire inside the case.
- Print mounts in PETG or ASA. PLA softens around 60 °C.
- Do not flash or debug over USB while the machine is plugged in.

## Before any mains work (Stage C and later)
- **Never remove or bypass the safety devices:** the 2.3 bar safety valve, the pressurestat (it stays in series as a backup), and the boiler safety thermostat / thermal fuse.
- Firmware is not a safety device. A hardware cut-out must work even if the ESP32 crashes with its output stuck on.
- Check earth continuity from the plug's earth pin to the chassis and the boiler (close to 0 Ω).
- If you are unsure about any mains connection, have an electrician check it before the first power-up.
