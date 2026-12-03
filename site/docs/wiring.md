# 3. Install and wire

!!! note "Photo coming"
    A picture of an installed board will go here.

Do all the wiring with the board unplugged. Connect only the sensors you have.

## NMEA 2000

`J_N2K1` is a standard 5-pin M12 connector. Plug a drop cable into it and into a free
T-piece on your backbone.

| Signal | Pad on the circuit board |
|---|---|
| CAN-L | 1 (centre) |
| Shield | 2 (not connected) |
| CAN-H | 3 |
| Ground | 4, and 6 (case) |
| 12 V | 5 |

The pad numbers are the circuit board's own. They are **not** the pin numbers in a cable plug.

!!! danger "No reverse-polarity protection"
    The 12 V goes straight to the regulators. Swapped power wires can destroy the board. If
    you make your own cable, check it with a multimeter before you plug in.

!!! danger "J_LED1 has no resistor"
    `J_LED1` is a connector for an outside power light. It carries **12 V with no resistor**.
    A plain LED will burn out. Use a light made for 12 V, or add a resistor. Pin 1 is +12 V and
    pin 2 is ground. It has power even with `J_PWR2` off.

## GPS and air sensor

Both use the same four pins. `J_I2C1` and `J_BMP1` are wired the same way.

| Pin | Signal |
|---|---|
| 1 | Ground |
| 2 | 3.3 V |
| 3 | SDA (data) |
| 4 | SCL (clock) |

Connect a u-blox GPS that has an I2C port to `J_I2C1`, and a BME280 sensor to `J_BMP1`. The
firmware looks for the GPS at address 0x42 and the BME280 at 0x76. Check your modules run on
3.3 V.

## Battery monitor (VE.Direct)

The connector depends on the firmware you load:

| Firmware | Battery monitor | GPS |
|---|---|---|
| `esp32-s3-3-0` (this guide) | `J_UART1` | `J_I2C1` |
| `esp32-s3-gps-uart-3-0` (GPS with a serial port) | `J_AUX1` | `J_UART1` |

| Pin | Signal |
|---|---|
| 1 | Ground |
| 2 | 3.3 V: **leave empty** for a battery monitor |
| 3 | `J_UART1`: GPIO1. `J_AUX1`: GPIO7. The board receives here |
| 4 | `J_UART1`: GPIO2. `J_AUX1`: GPIO8. The board sends here |

The table's receive and send directions are for the battery monitor.

!!! danger "Never plug in a ready-made VE.Direct cable"
    It fits, but the pins are different. Victron's pin 4 is **Power +**, and here pin 4 goes to
    the ESP32. A ready-made cable can destroy the board.

Connect only two wires:

| Victron VE.Direct pin | Connector on this board |
|---|---|
| 1 (ground) | Pin 1 |
| 3 (TX, sends) | Pin 3 |

Leave Victron's pins 2 and 4, and this board's pins 2 and 4, empty. The board only listens.
Don't connect a Victron solar charger: some send 5 V signals.

!!! warning "TODO (owner): VE.Direct"
    Confirm which Victron models work and that their signal is 3.3 V. A 5 V signal could
    damage the ESP32. Confirm the send and receive order for a serial GPS on `J_UART1`.

## Engine RPM

| Terminal | Connect to |
|---|---|
| `J_W1` | The alternator's W terminal |
| `J_ALT_G1` | The alternator's ground |

!!! danger "Wire it with the engine off"
    Keep the engine off, the key out and the batteries switched off while you work. The
    alternator's main terminal is connected to the battery and can cause a fire if shorted.

!!! warning "TODO (owner): alternator"
    Say whether this input works on 24 V boats. The design files protect it with an 18 V part.

## Paddle wheel and water temperature

The terminals are named after wire colours:

| Terminal | Wire | Signal |
|---|---|---|
| `J_STW1` | Green | Paddle pulses |
| `J_STW2` | Shield | Ground |
| `J_STW3` | Red | 5 V |
| `J_T1` | Brown | 3.3 V |
| `J_T2` | White | Temperature |

!!! danger "Do not swap the red and brown wires"
    `J_STW3` (red) is 5 V and `J_T1` (brown) is 3.3 V. Feeding the temperature sensor from 5 V
    can send too much voltage to the ESP32, above all if the sensor wires touch.

The firmware expects a paddle that gives 4.8 pulses per second for each knot, and a 10 kΩ
temperature sensor.

!!! warning "TODO (owner): sensor models"
    State which sensors these colours match. Other sensors may use other colours, so check
    your sensor's own documents before you connect it.

!!! warning "TODO (owner): sea temperature reads too high"
    The v3.0 board feeds this sensor from 3.3 V with a 10 kΩ resistor, but the firmware
    calculates with 5 V and 4.7 kΩ. By calculation, water at 10 °C would show as about 14 °C,
    and 20 °C as about 22 °C. Above about 29 °C it reads too low instead. Fix the firmware, or
    confirm the board's values.

## Where to put it

- Below deck, away from water, in a **plastic** box. Bluetooth doesn't pass through metal.
- Give the GPS antenna a clear view of the sky.
- Keep the BME280 away from warm parts, or it will read too hot.
