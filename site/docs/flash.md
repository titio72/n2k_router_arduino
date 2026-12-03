# 2. Flash the firmware

Flashing means copying the software onto the board. You need a USB-C cable.

!!! danger "Unplug NMEA 2000 first"
    Never connect **USB** while the board is on the NMEA 2000 network. The two power supplies
    can damage parts. See [Jumpers](build-board.md#jumpers).

Leave `J_PWR1` open too.

!!! danger "TODO (owner): add the board file"
    The build needs a file called `esp32-s3-fh4r2.json` that isn't in the project yet. Without
    it, the upload stops with "Unknown board ID". Add it to the project's `boards` folder before
    you publish this page.

## Install the tools

1. Install [Visual Studio Code](https://code.visualstudio.com/).
2. Open its Extensions panel and install **PlatformIO IDE**.
3. Download the code: run
   `git clone https://github.com/titio72/n2k_router_arduino.git`, or download the zip from
   GitHub and unpack it.
4. In VS Code, choose **File → Open Folder…** and pick the `n2k_router_arduino` folder.
   The first time, PlatformIO downloads what it needs. This takes a few minutes.

## Copy it to the board

Connect the board to your computer. In a PlatformIO terminal run:

```bash
pio run -e esp32-s3-3-0 -t upload
```

`esp32-s3-3-0` is for the v3.0 board with an I2C GPS. If your GPS uses a serial port, use
`esp32-s3-gps-uart-3-0` instead. Don't use the others: they are for other boards.

!!! tip "If the upload can't find the board"
    The project expects the port `/dev/ttyACM0`, the usual name on Linux. On Windows it looks
    like `COM3`. On a Mac it looks like `/dev/cu.usbmodem…`. Change `upload_port` in the
    section of `platformio.ini` for your build.

    If it still doesn't start, hold the **BOOT** button on the module while you plug in USB.

## Check it runs

```bash
pio device monitor -e esp32-s3-3-0
```

You should see lines of text, with a group of statistics about every 10 seconds. If you see
nothing, unplug the board and plug it in again.

When you're done, **unplug USB** before you connect the network.
