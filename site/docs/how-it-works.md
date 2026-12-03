# How it works

```mermaid
flowchart LR
    G["GPS"] --> B
    M["BME280<br/>air sensor"] --> B
    V["Victron battery monitor"] --> B
    W["Alternator W"] --> B
    P["Paddle wheel"] --> B
    T["Water temperature"] --> B
    B["N2K Router board<br/>ESP32-S3"] --> N[("NMEA 2000<br/>backbone")]
    B <-. "Bluetooth" .-> A["N2KRouter<br/>Android app"]
```

## The board

The board gets its power from the 12 V on the NMEA 2000 network. It makes the lower
voltages its parts need. The ESP32-S3 module reads the sensors and sends the readings out
through a CAN chip, which talks to the network.

## The sensors

Every sensor is optional. Each one has its own switch in the app:

- **GPS** and **BME280** share a two-wire connection called I2C.
- **The battery monitor** sends text messages over a Victron VE.Direct cable.
- **The alternator's W terminal** gives pulses that speed up with the engine. The board
  turns them into RPM and counts engine hours. An optocoupler keeps the alternator
  circuit electrically separate from the rest of the board.
- **The paddle wheel** gives pulses that speed up with the boat.
- **The water temperature sensor** is a resistor that changes with temperature.

## On the network

Other devices see standard messages, so they don't need to know this is a home-built
device. The [Reference](reference.md#nmea-2000-messages) lists them all. The board also
sends two older weather messages that Raymarine displays need.

## The app

The app shows live readings and changes settings. The board stores the settings, so you
only need the phone to look or to change something.
