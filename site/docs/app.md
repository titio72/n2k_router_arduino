# 4. Install the app

The Android app is called **N2KRouter**. It shows your readings and changes the board's
settings over Bluetooth. You need Android 14 or newer.

## Install

!!! danger "TODO (owner): publish the app"
    There is no app to download yet. Other people can't build it either, because it needs the
    private `marine-kit` library. Publish a release before you publish this page.

Once there is a release:

1. On your phone, open the
   [releases page](https://github.com/titio72/nmeaRouterApp/releases) and download the `.apk` file.
2. Open the file. If Android asks, allow this install.
3. Open **N2KRouter** and allow the permissions it asks for. It needs them to use Bluetooth.

## Connect

1. Power the board from the NMEA 2000 network.
2. In the app, swipe to the last page, **Devices**.
3. Tap your board. A new board's name starts with **N2KRouter-**.

The bar at the bottom turns green and says **Connected**. Next time, the app connects by itself.

If you don't see your board, tap the search icon.

## Pair your phone

You can read the data without pairing. The first time you change a setting, the board asks for
a passkey. Type **666666**.

!!! warning "Every new board has the same passkey"
    The app can't change it yet. See [Passkey](reference.md#passkey).

## A tour of the app

Swipe left and right to move between the three pages. These pictures use **sample data**.

### Data

<figure markdown>
  ![Data page with weather, engine, battery, network and GPS readings](img/app/data.png){ width="300" loading=lazy }
  <figcaption>Data page (sample data)</figcaption>
</figure>

All the live readings. A sensor that is off or not connected shows no value.

- **N2K Msg**: messages sent since the last update, then errors.
- **N2K Src**: the board's network address, then **Ok** or **Ko** (not working).
- **Deviation**: the magnetic variation where you are.

### Settings

<figure markdown>
  ![Settings page with the System and GPS sections open](img/app/settings.png){ width="300" loading=lazy }
  <figcaption>Settings page (sample data)</figcaption>
</figure>

Each sensor has a switch. The change goes to the board right away. Tap an arrow to open a
section. A sensor's section opens only when that sensor is on.

To change a value, type it and tap **Set**. The number on the right is what the board has now.

<figure markdown>
  ![Settings page with the paddle wheel section and its calibration table](img/app/stw-table.png){ width="300" loading=lazy }
  <figcaption>Speed table in Settings (sample data)</figcaption>
</figure>

The speed table is in **STW Paddle**. Changes reach the board only when you tap **Apply**. See
[Speed through water](setup.md#5-speed-through-water).

### Devices

<figure markdown>
  ![Devices page with one connected board](img/app/devices.png){ width="300" loading=lazy }
  <figcaption>Devices page (sample data)</figcaption>
</figure>

The boards the app has found. Tap one to connect to it.

## Source code

The app is open source: [github.com/titio72/nmeaRouterApp](https://github.com/titio72/nmeaRouterApp).
