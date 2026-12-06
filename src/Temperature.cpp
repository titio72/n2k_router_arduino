#include "Temperature.h"
#include "Data.h"
#include "Constants.h"
#include "Conf.h"
#include "N2K_router.h"
#include <Utils.h>
#include <math.h>
#include <Log.h>

#ifdef ARDUINO
#include <Arduino.h>
#else
// Mock Arduino functions for testing
#define INPUT 0
static int mock_millivolts = 1650; // 1.65V default mock value, overridable by tests
inline int analogReadMilliVolts(int pin) { return mock_millivolts; }
// inline void pinMode(int pin, int mode) {}

void WaterTemperature::set_mock_millivolts(int mv) { mock_millivolts = mv; }
#endif

#define WATER_TEMP_PERIOD 1000000L // Period for temperature reading

// NTC Thermistor Configuration. The PCB wires the NTC from the supply rail (brown) to the ADC pin
// (white), with SERIES_RESISTOR (R2) from the ADC pin to GND. The rail is 3.3V on PCB v3.0/v4.0 and
// 5V on v2.0: set WATER_TEMP_REF_VOLTAGE per board in platformio.ini.
#ifndef WATER_TEMP_REF_VOLTAGE
#define WATER_TEMP_REF_VOLTAGE 3.3
#endif
const float SERIES_RESISTOR = 10000; // R2, ADC pin to GND, in ohms
const float NTC_NOMINAL_R = 10000;   // NTC resistance at 25°C
const float NTC_NOMINAL_T = 25;      // Nominal temperature (25°C)
const float NTC_BETA = 3950;         // Beta coefficient (typical for 10k NTC)
const float REF_VOLTAGE = WATER_TEMP_REF_VOLTAGE; // NTC supply rail

const double CELSIUS_OFFSET = 273.15;

static void reset_water_temp_data(WaterData &data, uint8_t error_code = TEMP_ERROR_OK)
{
    data.temperature = NAN;
    data.temperature_error = error_code;
}

WaterTemperature::WaterTemperature(int _pin)
    : temperature(NAN),
      last_read_time(0),
      pin(_pin),
      enabled(false)
{
}

WaterTemperature::~WaterTemperature()
{
}

void WaterTemperature::enable(Context &ctx)
{
    if (!enabled)
    {
        Log::tracex("WTT", "Enabling", "Pin {%d}", pin);
        enabled = true;
    }
}

void WaterTemperature::disable(Context &ctx)
{
    if (enabled)
    {
        reset_water_temp_data(ctx.data_cache.water_data);
        Log::tracex("WTT", "Disabling", "Pin {%d}", pin);
        enabled = false;
    }
}

bool WaterTemperature::is_enabled()
{
    return enabled;
}

void WaterTemperature::setup(Context &ctx)
{
    // Configure the pin as analog input
    Log::tracex("WTT", "Setup", "Pin {%d}", pin);
#ifndef NATIVE
    if (pin != -1)
        pinMode(pin, INPUT);
#endif
}

void WaterTemperature::loop(unsigned long now_micros, Context &ctx)
{
    WaterData &data = ctx.data_cache.water_data;

    // Check if temperature measurement is enabled
    if (!is_enabled() || pin == -1)
    {
        // Temperature measurement disabled
        reset_water_temp_data(data, TEMP_ERROR_NO_SIGNAL);
        return;
    }

    // Not used for temperature - readings happen on-demand in read_data
    if (check_elapsed(now_micros, last_read_time, WATER_TEMP_PERIOD) == 0)
        return;

    read_data(data, ctx.conf);
    if (data.temperature_error == TEMP_ERROR_OK)
    {
        ctx.n2k.sendSeaTemperature(data.temperature, 0);
    }
}

// A single ESP32 ADC read is noisy (tens of mV, plus spikes coupled from the paddle-wheel pulses
// sharing the cable); near 20C 10mV is about 0.3C. Take a burst of samples and average the middle
// half (trimmed mean) so one reading is stable without relying on the EMA filter.
#define NTC_SAMPLES 32

static double read_ntc_millivolts(int pin)
{
    int samples[NTC_SAMPLES];
    for (int i = 0; i < NTC_SAMPLES; i++)
    {
        int mv = analogReadMilliVolts(pin);
        // insertion sort, n is small
        int j = i;
        while (j > 0 && samples[j - 1] > mv)
        {
            samples[j] = samples[j - 1];
            j--;
        }
        samples[j] = mv;
    }
    const int lo = NTC_SAMPLES / 4;
    const int hi = NTC_SAMPLES - NTC_SAMPLES / 4;
    long sum = 0;
    for (int i = lo; i < hi; i++)
        sum += samples[i];
    return (double)sum / (hi - lo);
}

double read_ntc(int pin, double &r, double &v)
{
    v = read_ntc_millivolts(pin) / 1000.0; // in volts

    // NTC on the high side: Vout = Vref * R_series / (R_series + R_ntc)
    if (v <= 0.0 || v >= REF_VOLTAGE)
    {
        r = NAN; // open (0V) or shorted (rail) sensor
        return NAN;
    }
    r = SERIES_RESISTOR * (REF_VOLTAGE - v) / v;

    // Use Steinhart-Hart equation to calculate temperature
    // 1/T = 1/T0 + (1/B) * ln(R/R0)
    double tempKelvin = 1.0 / (1.0 / (NTC_NOMINAL_T + 273.15) +
                               (1.0 / NTC_BETA) * log(r / NTC_NOMINAL_R));

    // Convert from Kelvin to Celsius
    return tempKelvin - CELSIUS_OFFSET;
}

void WaterTemperature::read_data(WaterData &data, Configuration &conf)
{
    double r_thermistor;
    double voltage;
    double temp_celsius = read_ntc(pin, r_thermistor, voltage);
    // Log::tracex("WTT", "Reading temperature", "Pin {%d} Voltage {%.2f} Ohms {%.2f} Temp {%.2f}", pin, voltage, r_thermistor, temp_celsius);
    // Valid range of a sample (-10°C to 70°C). A sample outside it (sensor unplugged or shorted reads about
    // -273°C) must never reach the smoothing filter: with alpha < 1 it would drag the filtered value out of
    // range for many seconds even after the sensor is back, so the filter is restarted instead.
    const double MIN_TEMP = -10.0;
    const double MAX_TEMP = 70.0;

    if (isnan(temp_celsius) || temp_celsius < MIN_TEMP || temp_celsius > MAX_TEMP)
    {
        temperature = NAN; // restart the filter with the next good sample
        reset_water_temp_data(data, TEMP_ERROR_NO_SIGNAL);
        return;
    }

    // Apply smoothing filter (exponential moving average)
    if (isnan(temperature))
    {
        // First reading, initialize temperature
        temperature = temp_celsius;
    }
    double alpha = conf.get_sea_temp_alpha();
    temperature = alpha * temp_celsius + (1.0 - alpha) * temperature;

    // NTC part/resistor/rail tolerances shift the reading by a nearly constant amount over the sea
    // temperature range, so the calibration is an offset in degrees C, not a factor.
    data.temperature = temperature + conf.get_sea_temp_offset();
    data.temperature_error = TEMP_ERROR_OK;
}