# 5. Set up and calibrate

You do all of this in the app. The board remembers your settings when the power is off. The
first change asks you to pair: see [Pair your phone](app.md#pair-your-phone).

## 1. Turn on your sensors

!!! warning "Every sensor is off by default"
    A new board sends no readings until you turn its sensors on.

Open the **Settings** page. Turn on only what you connected:

| Switch | Turn it on if you have |
|---|---|
| **GPS** | A GPS |
| **BME** (in Meteo) | A BME280 sensor |
| **RPM** | The alternator wire |
| **VeD** | A Victron battery monitor |
| **STW Paddle** | A paddle wheel |
| **Water Temp** | A water temperature sensor |

!!! warning "Keep DHT off"
    The v3.0 firmware has no DHT sensor. If you turn **DHT** on, the board ignores the
    BME280's temperature and humidity.

Then look at the **Data** page. Each sensor you turned on should show a reading.

## 2. GPS

- **GPS Time** sends the date and time to the network.
- **SOG STW** sends the GPS speed as speed through water. Use it only if you have no paddle
  wheel. GPS speed includes the current, so it isn't true speed through water.

## 3. Engine

The **engine must be running** for the first step.

1. Read the RPM on your engine's own gauge.
2. Type it in **RPM Cal.** and tap **Set**. The board works out the correction.
3. To change that correction by hand, use **RPM Adj.** 1.00 means no change.
4. Set **Engine Hours** as `h:mm`. For example, `1234:30` is 1234 hours and 30 minutes.

## 4. Battery

Open **VeD** and set **Battery (Ah)** to your battery bank's size. A new board uses 280.

## 5. Speed through water

Choose one way to correct the paddle wheel:

**One number.** **STW Adj.** multiplies the speed. 1.00 means no change. If the log shows
5.0 kn and your true speed is 5.5 kn, set 1.10.

**A table.** Use this if the error changes with speed.

1. Turn on **Use calibration table**.
2. Fill in up to **5 points**: what the log shows (**Log kn**) and the true speed (**True kn**).
3. Tap **Apply**.

Rules for the table:

- Each value must be above 0 and no more than 50.
- True speed must go up as log speed goes up.
- While the table is on, the board ignores **STW Adj.**
- Write down log speeds with the table off and **STW Adj.** at 1.00. The table starts from
  that uncorrected speed.

**STW Alpha** sets how fast the reading reacts, from just above 0 to 1. Lower is steadier.
1 means no smoothing.

## 6. Water temperature

**Sea Temp Adj.** multiplies the temperature. 1.00 means no change. **Sea Temp Alpha** works
like STW Alpha.

!!! warning "TODO (owner): sea temperature reads too high"
    By calculation, the v3.0 board reads too high below about 29 °C and too low above it. **Sea
    Temp Adj.** can't fix this at every temperature. See
    [Install and wire](wiring.md#paddle-wheel-and-water-temperature).

## 7. Other settings

- **Device Name**: the Bluetooth name.
- **Keep N2K Source**: the board asks for the same network address every time it starts.
- **Log**: turns the USB text messages on or off.
