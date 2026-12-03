# n2k_router project site: design

Date: 2026-12-03. Status: approved by the owner 2026-12-03.
Model: the wind site (`../n2k_wind/site`, live at https://titio72.github.io/n2k_wind/).

## Intent

A public build guide for sailors who want this router on their boat. It covers the v3.0 board,
the firmware and the NMEARouter Android app (called **N2KRouter** on the phone).
Success: a handy sailor can build, flash, wire and set up the router using only the site.
(The owner asked for "the same" as the wind site; the intent is carried over from it.)

## Goals

- Say what the router does and what you need before you start.
- Guide the reader through: build the board, flash, wire, install the app, set up and calibrate.
- Show the app's three pages (Data, Settings, Devices) with believable screenshots.
- Stay easy to update: plain Markdown.

## Non-goals

- Developer docs. Design notes in `docs/superpowers/` stay unpublished.
- Guides for v1.0, v2.0, v4.0 or v5.0. They appear only in the revision history.
- Changing the firmware, the board or the app.
- Publishing the app's APK or making `marine-kit` public.

## Anti-goals

- Steps that could damage the board or the boat's network, without a clear warning box.
- Guessed facts. Anything the source can't confirm is a visible "TODO (owner)".
- Screenshots of a disconnected app, or sample data not labelled as such.
- Touching or committing the owner's unfinished work in either repo.

## Approaches

| Approach | Trade-off |
|---|---|
| **MkDocs Material in n2k_router_arduino, like the wind site (chosen)** | One setup to learn for both sites. Board, firmware and guide change together. |
| Same setup in the app repo | Closer to the app, but most pages are about the board and firmware. |
| Pages added to the wind site | One site to run, but two unrelated devices mixed in one guide. |

Screenshots: a temporary sample-data patch on the emulator, as for the wind site.
Photos from a real router can replace them later, as happened there.

## Decided

- Board: **v3.0** (owner, 2026-12-03). My call: main path is I2C GPS, firmware env `esp32-s3-3-0`.
  The UART GPS env (`esp32-s3-gps-uart-3-0`) gets one clearly marked note.
- My call: document what is committed (`HEAD`), not the uncommitted GPS and v4.0 changes.
- My call: site URL `https://titio72.github.io/n2k_router_arduino/`, source in `site/`,
  same theme, check script and workflow as the wind site. The workflow runs on `master`.
- My call: licences unchanged. Firmware and board GPL-3.0, app Apache-2.0, both stated.
- My call: app described from the `cardpager` branch, and linked to `titio72/nmeaRouterApp`.
- No push, and no change to GitHub Pages settings, without the owner's OK at that moment.

## Pages

1. **Home**: what it does, what you need, the steps.
2. **How it works**: diagram from sensors to board to NMEA 2000, and Bluetooth to the app.
3. **Build the board**: parts list from the v3.0 schematic, ordering, soldering order, jumpers.
4. **Flash the firmware**: PlatformIO, env `esp32-s3-3-0`.
5. **Install and wire**: NMEA 2000, GPS, BME280, battery monitor (VE.Direct), engine W terminal,
   paddle wheel and sea temperature. Each sensor is optional.
6. **Install the app**: install, connect, pair, tour of the three pages.
7. **Set up and calibrate**: turn services on, RPM, engine hours, battery size, paddle speed
   (factor or 5-point table), sea temperature.
8. **Reference**: messages sent, Bluetooth commands, troubleshooting, revisions, licences.

## Safety and known limits the pages must state

From the v3.0 board file and the code:

- **USB and NMEA 2000 power together**: the board's 3.3 V converter drives the same line as the
  ESP32 module's own, and `J_PWR1` only separates the 5 V side. Danger box: unplug NMEA 2000
  before connecting USB.
- **Power input has no reverse-polarity protection.** Danger box on the wiring page.
- **`J_CAN1` is the 120 ohm terminator.** Fit it only at an end of the backbone.
- **Engine W terminal** connects to the alternator. Engine off and battery isolated while wiring.
- **`J_STW3` (red) carries 5 V; `J_T1` (brown) carries 3.3 V.** Wire colours are the board's own
  labels; which sensor models they match is a TODO (owner).
- **DHT sensor is not available** on v3.0 (`DHT_PIN=-1`), though the app shows its switch.
- **Passkey**: 666666 on every new router. The app can't change it today. The page says so, and
  says that anyone in Bluetooth range who knows it can change settings.
- **App not released**: visible TODO box, as on the wind site.

## Left to the builder

Wording, page layout, sample values, exact shape of the temporary patch, and extracting pin
details. Photos stay marked placeholders. `site/check.sh` must build with no warnings and check
the safety boxes, firmware env, message numbers, screenshots and labels. Both repos' existing
changes must be identical before and after; the app repo must end clean.
