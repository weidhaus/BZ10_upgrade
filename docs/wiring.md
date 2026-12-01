# Wiring: add-on monitor (Stages A + B)

Low-voltage only. Nothing here connects to the machine's mains wiring.

**Check the display pins against your AZ-Touch MOD board before the first
power-up.** They come from AZ-Delivery's AZ-Touch MOD FAQ, not the datasheet.
GPIO 21 is avoided because the buzzer pin is not documented.

## Power
- AZ-Touch MOD terminal block: 12 V DC adapter (the board accepts 9 to 35 V and makes 5 V for the ESP32).
- Pressure transducer: 5 V and GND from the ESP32 board's 5 V pin.
- ADS1115 and MAX31855 boards: 3.3 V and GND.

## Display (fixed by the AZ-Touch board)

| Signal | ESP32 GPIO |
| --- | --- |
| SCK | 18 |
| MISO | 19 |
| MOSI | 23 |
| TFT CS | 5 |
| TFT DC | 4 |
| TFT RST | 22 |
| Backlight | 15 (LOW = on) |
| Touch CS | 14 (held HIGH, touch unused) |

## Thermocouples (MAX31855, share the display's SPI bus)

| MAX31855 pin | Boiler board | Group board |
| --- | --- | --- |
| CLK | GPIO 18 | GPIO 18 |
| DO | GPIO 19 | GPIO 19 |
| CS | GPIO 25 | GPIO 26 |
| VIN / GND | 3.3 V / GND | 3.3 V / GND |

## Pressure sensor via ADS1115 (own I2C pins)

| Connection | To |
| --- | --- |
| ADS1115 SDA | GPIO 32 |
| ADS1115 SCL | GPIO 33 |
| ADS1115 ADDR | GND (address 0x48) |
| Transducer signal | 10 kΩ resistor to ADS1115 A0 |
| ADS1115 A0 | 20 kΩ resistor to GND |

The divider turns the sensor's 4.5 V maximum into 3.0 V so it is safe for a
3.3 V ADS1115. If you use other resistor values, update `kDividerRatio` in
`firmware/include/config.h`.

The transducer's output is ratiometric to its 5 V supply. If that supply is
not exactly 5.0 V, the reading is off by the same percentage. Check against
the machine's pump dial at 9 bar and adjust `kPressureSensor` if needed.
