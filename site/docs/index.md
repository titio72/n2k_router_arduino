# N2K Router

**One small board that puts your boat's sensors on the NMEA 2000 network.**

N2K Router reads a GPS, a weather sensor, a battery monitor, the engine and a speed
log. It sends their readings to your chartplotter as standard NMEA 2000 messages.
You set it up from an Android phone over Bluetooth.

!!! note "Photo coming"
    A picture of the finished board will go here.

## What you get

You don't need every sensor. Connect the ones you want and turn on only those.

| Connect this | Get this on the network |
|---|---|
| GPS module | Position, speed and course over ground, satellites, time, magnetic variation |
| BME280 sensor | Air pressure, humidity, temperature |
| Victron battery monitor (VE.Direct) | Battery voltage, current, state of charge |
| Alternator W terminal | Engine RPM and engine hours |
| Paddle wheel | Speed through water |
| Water temperature sensor | Sea temperature |

## What you need

- [ ] The **N2K Router board, v3.0**: a bare board you order online, plus the parts you
      solder on it ([parts list](build-board.md#parts-list)).
- [ ] A **Waveshare ESP32-S3-Zero**-style module, the small computer on the board.
- [ ] An **NMEA 2000 drop cable** and a free T-piece on your backbone.
- [ ] The sensors you want to use.
- [ ] A computer and a USB-C cable, to load the firmware.
- [ ] An **Android phone** with Android 14 or newer.
- [ ] Soldering tools and a multimeter.

## The steps

1. [Build the board](build-board.md): order it, solder the parts, set the jumpers.
2. [Flash the firmware](flash.md): load the software from your computer.
3. [Install and wire](wiring.md): connect the network and your sensors.
4. [Install the app](app.md): connect your phone to the board.
5. [Set up and calibrate](setup.md): turn on your sensors and check the readings.

New here? Read [How it works](how-it-works.md) first.
Looking for message numbers or troubleshooting? See the [Reference](reference.md).

!!! info "Board version"
    This guide covers the **v3.0** board with an **I2C GPS**. Other boards are listed in the
    [revision table](build-board.md#board-revisions).
