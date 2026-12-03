# n2k_router Project Site Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** A public build guide for the v3.0 router board, its firmware and the NMEARouter app.

**Architecture:** Markdown in `site/docs/`, built by MkDocs and published by a GitHub workflow, copied from the wind site. Work happens in a separate git worktree made from committed code. App screenshots come from a patched throwaway copy of the app.

**Tech Stack:** mkdocs-material 9.8.2, Mermaid, GitHub Actions, Android emulator, adb.

**Spec:** `docs/superpowers/specs/2026-12-03-project-site-design.md`

## Global Constraints

- Worktree: `/home/aboni/Documents/PlatformIO/Projects/n2k_router_site`, branch `project-site`, from `master`. Never edit or stage anything in the owner's main tree, except the spec and this plan already there.
- The app repo `/home/aboni/AndroidStudioProjects/NMEARouter` is read-only. Its branch is `cardpager`.
- Board **v3.0** (`pcb/n2k_meteo_gps_s3_v3.0`), env **`esp32-s3-3-0`**. Other boards appear only in the revision table.
- Facts come from committed code. If the source can't confirm one, write `!!! warning "TODO (owner)"`.
- Plain language for sailors. App name on the phone: **N2KRouter**. Board's Bluetooth name: **N2KRouter**.
- `site_url: https://titio72.github.io/n2k_router_arduino/`; workflow branch `master`.
- Licences: firmware and board GPL-3.0, app Apache-2.0. Don't change either `LICENSE`.
- Sample-data screenshots are captioned `(sample data)`. No real Bluetooth address in any image.
- No push, merge or GitHub Pages change without the owner's OK at that moment.
- Commits end with `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`.

## Review Focus

1. **USB plugged in while NMEA 2000 powers the board**: warned on both the build and flash pages (Task 2, 3 checks).
2. **Wrong connector for the GPS or battery monitor**: the two v3.0 envs swap `J_UART1` and `J_AUX1`; the wiring page names the env for each (Task 2 check).
3. **LED wired straight to `J_LED1`**: it carries 12 V with no resistor; warned (Task 2 check).
4. **"Nothing works" after first flash**: every service is off by default; the setup page starts by turning them on (Task 3 check).
5. **Phone screen, dark mode, `/n2k_router_arduino/` subpath**: viewed in a browser (Task 5).

---

### Task 1: Scaffold, home and how-it-works

**Files:** Create `site/mkdocs.yml`, `site/requirements.txt`, `site/check.sh`, `site/docs/{index,how-it-works,build-board,flash,wiring,app,setup,reference}.md`. Modify `.gitignore`.

**Interfaces:** Produces page names above; images go in `site/docs/img/app/`; `site/check.sh` prints `ALL CHECKS PASSED`.

- [ ] **Step 1:** `git worktree add ../n2k_router_site -b project-site master`; copy the spec and this plan into it.
- [ ] **Step 2:** Write `site/check.sh`: the wind script's `fail`, venv, strict-build and "no superpowers in output" parts only. Run it. Expected: FAIL (no `mkdocs.yml`).
- [ ] **Step 3:** Copy `mkdocs.yml` and `requirements.txt` from `../n2k_wind/site`. Change name to `N2K Router`, description, URLs, `edit_uri: edit/master/site/docs/`, logo `material/router-wireless`, copyright naming GPL-3.0, and nav (Home, How it works, Build it: 1 board, 2 flash, 3 wiring, 4 app, 5 setup; Reference). Add `site/site/` and `site/.venv/` to `.gitignore`.
- [ ] **Step 4:** Write `index.md` (what it does, needs checklist, steps, photo placeholder, board-version note) and `how-it-works.md` (Mermaid: GPS, BME280, VE.Direct, alternator W, paddle, sea temperature → board → NMEA 2000; Bluetooth ↔ app). Other pages: a heading and "Coming soon".
- [ ] **Step 5:** Run `site/check.sh`. Expected: `ALL CHECKS PASSED`.
- [ ] **Step 6:** Commit `Add project site scaffold, home and how-it-works pages`.

### Task 2: Board and wiring pages

**Files:** Modify `site/docs/build-board.md`, `site/docs/wiring.md`, `site/check.sh`.

- [ ] **Step 1:** Add checks. `build-board.md` contains: `!!! danger`, `USB`, `J_PWR1`, `J_PWR2`, `J_CAN1`, `TSR1-2433E`. `wiring.md` contains: `reverse-polarity`, `J_LED1`, `resistor`, `esp32-s3-3-0`, `esp32-s3-gps-uart-3-0`, `engine off`, `TODO (owner)`. Run. Expected: FAIL.
- [ ] **Step 2:** Write `build-board.md`: parts table from the v3.0 schematic, ordering from KiCad, soldering order (SMD U4, U7, D3, D4 first), voltage check before fitting U2, revision table. Jumpers: `J_PWR1` 5 V to the ESP32 module, `J_PWR2` 12 V input, `J_CAN1` 120 ohm terminator (open on a drop cable).
- [ ] **Step 3:** Write `wiring.md` from these nets:

| Connector | Pins |
|---|---|
| `J_N2K1` M12 | one pad each for CAN-L (1, centre), CAN-H (3), GND (4), 12 V (5); pad 2 not connected; pad 6 GND |
| `J_I2C1`, `J_BMP1` | 1 GND, 2 3.3 V, 3 GPIO10 SDA, 4 GPIO9 SCL |
| `J_UART1` | 1 GND, 2 3.3 V, 3 GPIO1, 4 GPIO2. VE.Direct RX/TX in `esp32-s3-3-0` |
| `J_AUX1` | 1 GND, 2 3.3 V, 3 GPIO7, 4 GPIO8. VE.Direct RX/TX in `esp32-s3-gps-uart-3-0` |
| `J_W1`, `J_ALT_G1` | alternator W, alternator ground (isolated by U3) |
| `J_STW1/2/3` | green pulses, shield GND, red 5 V |
| `J_T1`, `J_T2` | brown 3.3 V, white to GPIO3 |

  Say that the pad numbers are the PCB's, not the plug's. `J_UART1` is the GPS port in the UART build. TODO (owner): sensor models, VE.Direct signal voltage, whether W input suits 24 V systems.
- [ ] **Step 4:** Run `site/check.sh`. Expected: PASS.
- [ ] **Step 5:** Commit `Site: board and wiring pages`.

### Task 3: Flash, setup and reference pages

**Files:** Modify `site/docs/{flash,setup,reference}.md`, `site/check.sh`.

- [ ] **Step 1:** Add checks. `flash.md` contains `pio run -e esp32-s3-3-0 -t upload`, `!!! danger`, `USB`, and not `esp32-s3-1-0`. `setup.md` contains `off by default`, `5 points`, `h:mm`. `reference.md` contains every PGN below, `666666`, `GPL-3.0`, `Apache`. Run. Expected: FAIL.
- [ ] **Step 2:** Write `flash.md`: install tools, clone, upload, monitor at 115200, port names per system.
- [ ] **Step 3:** Write `setup.md`: turn services on first; GPS, GPS Time, SOG STW; BME; RPM calibration (engine must be running), RPM Adj., engine hours as `h:mm`; battery Ah (default 280); paddle factor and smoothing; table of up to 5 points, log kn → true kn, both above 0 and at most 50, true speed must increase, factor ignored while the table is on; sea temperature factor and smoothing (0 to 1). Say the DHT switch has no sensor on v3.0.
- [ ] **Step 4:** Write `reference.md`: PGNs 126992, 127258, 127488, 127489, 127506, 127508, 128259, 129025, 129026, 129029, 129539, 129540, 130310, 130311, 130312, 130313, 130314; the 16 commands in `src/CommandHandler.hpp`; passkey limits; troubleshooting; revisions; licences.
- [ ] **Step 5:** Run `site/check.sh`. Expected: PASS.
- [ ] **Step 6:** Commit `Site: flashing, setup and reference pages`.

### Task 4: App screenshots and page

**Files:** Create `site/docs/img/app/{data,settings,stw-table,devices}.png`. Modify `site/docs/app.md`, `site/check.sh`. Throwaway: `<scratchpad>/NMEARouter-demo`.

- [ ] **Step 1:** Add checks: four non-empty PNGs, each shown in `app.md`; four `(sample data)` captions; `app.md` contains `TODO (owner): publish the app`, `666666`, `N2KRouter`. Run. Expected: FAIL.
- [ ] **Step 2:** Record `git status --porcelain` and `HEAD` of the app repo. Copy the repo, with `marine-kit`, to the scratchpad. In the copy set `applicationIdSuffix = ".site"` for debug, so the installed app isn't replaced.
- [ ] **Step 3:** In the copy add `class DemoBle : BLEThing` with `val linkStatus: StateFlow<LinkStatus>` (Connected, device `DeviceInfo("02:00:00:00:00:01", "N2KRouter", -58)`). `MainActivity` uses it and skips Bluetooth permission. It feeds a 114-byte, version 13 blob through `Data.parse` twice, then calls `onStatus`, `onData` and `onScan` on listeners.
  Values: fix 3, 1016.4 mbar, 24.6 °C, 58 %, sea 22.1 °C, 42.700000 N 10.100000 E, SOG 6.2, COG 215°, STW 5.9, RPM 0, engine 1234:30, 12.86 V, −4.2 A, SOC 87 %, 280 Ah, N2K source 22 active, all services on except DHT, SOG STW and keep-source, table 2.0→1.8, 4.0→3.9, 6.0→6.2.
- [ ] **Step 4:** `./gradlew installDebug` in the copy; on `emulator-5554` capture Data, Settings (System and GPS sections open), Settings (paddle section open, table visible), Devices with `adb exec-out screencap -p`. Look at each: connected, no error, no clipped text.
- [ ] **Step 5:** `adb uninstall com.aboni.N2KRouter.site`. Expected: app repo `status` and `HEAD` same as Step 2.
- [ ] **Step 6:** Write `app.md`: TODO box (no release; can't be built because `marine-kit` is private), install, connect, pair, tour, source link.
- [ ] **Step 7:** Run `site/check.sh`. Expected: PASS. Commit `Site: app page with screenshots`.

### Task 5: Publishing workflow and visual check

**Files:** Create `.github/workflows/site.yml`.

- [ ] **Step 1:** Copy the wind workflow; change `branches: [main]` to `[master]`. Check that it parses as YAML.
- [ ] **Step 2:** Serve the built site under `/n2k_router_arduino/`. In a browser open every page at 390 px and desktop width, light and dark: images and diagram show, wide tables scroll, no broken links.
- [ ] **Step 3:** Run `site/check.sh`. Expected: PASS. Commit `Publish the site from master`, including the spec and plan.
- [ ] **Step 4:** Confirm the main tree's `git status` matches its state before Task 1.
- [ ] **Step 5:** Stop. Ask the owner before merging to `master`, pushing, or setting Pages source to "GitHub Actions".
