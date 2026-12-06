# Reference

## NMEA 2000 messages

NMEA 2000 messages have numbers, called PGNs. The board sends these:

| PGN | What | Comes from |
|---|---|---|
| 126992 | Date and time | GPS, if **GPS Time** is on |
| 127258 | Magnetic variation | GPS |
| 127488 | Engine RPM | Alternator |
| 127489 | Engine hours | Alternator |
| 127506 | Battery state of charge | Battery monitor |
| 127508 | Battery voltage and current | Battery monitor |
| 128259 | Speed through water | Paddle wheel, or GPS if **SOG STW** is on |
| 129025 | Position | GPS |
| 129026 | Course and speed over ground | GPS |
| 129029 | Detailed GPS position | GPS |
| 129539 | GPS accuracy | GPS |
| 130310 | Water and air temperature, air pressure | Air and water sensors (older message, for Raymarine) |
| 130311 | Air temperature, humidity, pressure | Air sensor (older message, for Raymarine) |
| 130312 | Temperature | Air and water sensors |
| 130313 | Humidity | Air sensor |
| 130314 | Air pressure | Air sensor |

## Bluetooth commands

Only for people writing their own tools. Send the letter, then the value.

| Letter | What it does | Value |
|---|---|---|
| `S` | Turn services on or off | 12 characters, each 0 or 1 |
| `N` | Set the Bluetooth name | Text |
| `B` | Set battery size | Ah |
| `P` | Change the passkey | 100000 to 999999 |
| `H` | Set engine hours | Seconds |
| `T` | Calibrate RPM | The true RPM now |
| `t` | Set RPM correction | Hundredths: 100 means 1.00 |
| `s` | Set paddle correction | Hundredths |
| `a` | Set paddle smoothing | 1 to 100 |
| `w` | Set water temperature offset | Hundredths of a °C, -1000 to 1000 (`-60` means -0.60 °C) |
| `x` | Set water temperature smoothing | 1 to 100 |
| `U` | Add or replace a speed table point | `log,true` in knots |
| `D` | Delete a speed table point | Log speed in knots |
| `Z` | Clear the speed table | None |
| `h` | Keep the connection alive | None |
| `R` | Restart the board | None |

## Passkey

Every new board uses the passkey **666666**. You need it to change settings. Anyone nearby can
read the data without it.

!!! warning "The app can't change the passkey yet"
    Anyone in Bluetooth range who knows 666666 can change your settings. The firmware can
    change it with the `P` command, but the app has no screen for that.

## Troubleshooting

??? question "Nothing shows on the chartplotter"
    - Check that the sensor is turned on: [all are off at first](setup.md#1-turn-on-your-sensors).
    - Check that `J_PWR2` is fitted and `J_CAN1` is open.
    - Look at **N2K Src** on the app's Data page. It should end in **Ok**.
    - Your plotter may need you to pick this device as the source.

??? question "No GPS position"
    Give the antenna a clear view of the sky and wait a few minutes. Check that your firmware
    matches your GPS type: [Flash the firmware](flash.md#copy-it-to-the-board).

??? question "No air temperature or humidity"
    Turn **BME** on and **DHT** off.

??? question "No RPM"
    The engine must be running. Check the W and ground wires.

??? question "No battery readings"
    Check that the two wires are on the right connector for your firmware:
    [Battery monitor](wiring.md#battery-monitor-vedirect).

??? question "The app can't find the board"
    Check that the board has power, and that the phone's Bluetooth and the app's Bluetooth
    permission are on. Tap the search icon on the Devices page.

## Source code and licences

| What | Licence |
|---|---|
| [Firmware, board designs and this guide](https://github.com/titio72/n2k_router_arduino) | GPL-3.0 |
| [Android app](https://github.com/titio72/nmeaRouterApp) | Apache 2.0 |

Board versions are listed in [Board revisions](build-board.md#board-revisions).
