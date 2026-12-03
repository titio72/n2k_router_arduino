# 1. Build the board

Most parts on the v3.0 board have legs that go through holes, so a normal soldering iron
works. Four parts (U4, U7, D3 and D4) are surface-mount: they sit flat on the board and
need a fine tip.

!!! note "Photo coming"
    A picture of an assembled v3.0 board will go here.

## Order the bare board

The design is in
[`pcb/n2k_meteo_gps_s3_v3.0`](https://github.com/titio72/n2k_router_arduino/tree/master/pcb/n2k_meteo_gps_s3_v3.0).
Any board maker works. These steps use JLCPCB.

1. Install [KiCad](https://www.kicad.org/) and open `n2k_meteo_gps_s3_tht.kicad_pro`.
2. Open the PCB editor, then **File → Fabrication Outputs → Gerbers**. Pick an empty
   folder and click **Plot**.
3. In the same window click **Generate Drill Files**, then **Generate**.
4. Zip the folder.
5. Upload the zip on [jlcpcb.com](https://jlcpcb.com/). The default settings are fine.

## Parts list

These come from the v3.0 design files. The names (R1, C6…) are the design's own.

### Chips and power

| Ref | Part | Package | What it does |
|---|---|---|---|
| U2 | Waveshare ESP32-S3-Zero | Module | The computer: reads sensors, runs the firmware, Bluetooth |
| U5 | LM7805 | TO-220 | Makes 5 V from 12 V |
| U6 | Traco TSR1-2433E | 3 pins | Makes 3.3 V from 12 V |
| U7 | MCP2562-E-SN | SOIC-8, surface-mount | Talks to the NMEA 2000 network |
| U3 | PC817 | DIP-4 | Keeps the alternator circuit separate |
| U4 | 74AHC1G14 | SOT-23-5, surface-mount | Cleans up the paddle wheel pulses |

### Diodes and LED

| Ref | Part | Package | What it does |
|---|---|---|---|
| D1 | LED | Through-hole | Power light |
| D2 | 1N4148 | Through-hole | Protects U3 |
| D3 | SMAJ18CA | SMA, surface-mount | Absorbs voltage spikes from the alternator |
| D4 | NUP2105L | SOT-23, surface-mount | Protects the network lines |

### Resistors

| Ref | Value | What it does |
|---|---|---|
| R1 | 220 Ω | Limits the LED current |
| R2 | 10 kΩ | Pairs with the water temperature sensor |
| R3 | 120 Ω | Network terminator, used only with J_CAN1 |
| R4, R10 | 2.2 kΩ | Paddle pull-up (R4), alternator input (R10) |
| R5 | 1 kΩ | Paddle input |
| R6, R7 | 10 kΩ | Bring the paddle pulses down to a safe level |
| R8 | 4.7 kΩ | Engine signal pull-up |

### Capacitors

| Ref | Value | What it does |
|---|---|---|
| C1, C7, C8 | 100 µF, polarised | Steady the 12 V (C1), 5 V (C7) and 3.3 V (C8) supplies |
| C2, C3, C5, C6, C9, C10 | 100 nF | Filtering |
| C4 | 10 nF | Alternator signal filter |

### Connectors

| Ref | Part |
|---|---|
| J_N2K1 | M12 5-pin NMEA 2000 plug, Amphenol M12A-05PMMR-SF7003 |
| J_I2C1, J_BMP1, J_UART1, J_AUX1 | JST PH, 4 pins |
| J_LED1 | JST PH, 2 pins |
| J_W1, J_ALT_G1, J_STW1, J_STW2, J_STW3, J_T1, J_T2 | Keystone 1267 terminals |
| J_PWR1, J_PWR2, J_CAN1 | 2-pin headers with jumper caps |

!!! warning "TODO (owner): capacitor voltage"
    The design files don't say what voltage C1 must handle. It sits on the 12 V line, which
    goes above 14 V when the engine charges the batteries. State the rating to buy.

!!! warning "TODO (owner): ESP32 module"
    The board's holes match the Waveshare module, but the design file calls the part
    `ESP32-S3_SUPERMINI`. Confirm which one to buy.

Buy **exactly the Waveshare ESP32-S3-Zero**. Similar modules can have their power pins in
other places. Before you fit it, check that 5V, GND and 3V3 line up with the board.

## Solder it

1. Surface-mount parts first: U4, U7, D3, D4.
2. Resistors and D2. The stripe on D2 matches the stripe on the board.
3. Small capacitors, U3 and D1.
4. Headers and JST connectors.
5. U5, U6 and the three polarised capacitors. Check their + side.
6. Terminals and the M12 connector.
7. The ESP32 module last. Use sockets if you can.

!!! danger "Check + and − before the first power-up"
    The board has no protection against swapped power wires. On the circuit board, **M12 pad 5
    is +12 V** and **pad 4 is ground**. Use a supply that can limit the current, or a small fuse.

**Before you fit the module**, power the board from 12 V with `J_PWR2` fitted and `J_PWR1` open. Measure about
**12 V on C1, 5 V on C7 and 3.3 V on C8**. If one is wrong, stop and find out why.

## Jumpers

| Jumper | What it connects | Setting |
|---|---|---|
| **J_PWR2** | 12 V from the network to the board | Fitted |
| **J_CAN1** | The 120 Ω terminator R3 across the network lines | **Open** on a normal install |
| **J_PWR1** | The board's 5 V to the ESP32 module's 5 V pin | Leave open until the to-do below is answered |

!!! danger "Never use USB and NMEA 2000 power together"
    The board and the ESP32 module both make 3.3 V and feed it to the same line. With USB and
    the network connected, the two supplies can push against each other and damage parts.
    Removing `J_PWR1` separates only the 5 V side. **Unplug NMEA 2000 before you plug in USB.**

!!! danger "Leave J_CAN1 open on a drop cable"
    A network needs exactly two terminators, one at each end of the backbone. This board hangs
    off a T-piece, so it is not an end. An extra terminator can upset every instrument on board.

!!! warning "TODO (owner): J_PWR1"
    Say whether `J_PWR1` should be fitted. With it fitted, the module's own 3.3 V supply and the
    board's 3.3 V supply run together, even without USB. With USB alone, it also feeds 5 V back
    into the board's 5 V regulator.

## Board revisions

| Version | Status | Notes |
|---|---|---|
| v1.0, v2.0 | Earlier boards | Not covered here |
| **v3.0** | **This guide** | Mostly through-hole |
| v4.0 | In development | Surface-mount |
