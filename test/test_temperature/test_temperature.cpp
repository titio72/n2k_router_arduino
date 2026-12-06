#include <unity.h>
#include <math.h>
#include "Temperature.h"
#include "Data.h"
#include "Conf.h"

#define WATER_TEMP_PIN 25

void setUp(void) {}
void tearDown(void) {}

#pragma region Sea Temp Offset Tests

// read_data() must apply conf.get_sea_temp_offset()/get_sea_temp_alpha(): the offset is
// added (in degrees C) to the reading, it does not scale it.

static double read_with_offset(double offset_c)
{
    MockConfiguration conf;
    conf.save_sea_temp_offset(offset_c);
    WaterTemperature sensor(WATER_TEMP_PIN);
    WaterData data;
    sensor.read_data(data, conf);
    TEST_ASSERT_EQUAL_INT(TEMP_ERROR_OK, data.temperature_error);
    return data.temperature;
}

void test_water_temperature_applies_configured_offset(void)
{
    WaterTemperature::set_mock_millivolts(1650);
    const double baseline = read_with_offset(0.0);
    TEST_ASSERT_DOUBLE_WITHIN(0.001, baseline + 1.5, read_with_offset(1.5));
    TEST_ASSERT_DOUBLE_WITHIN(0.001, baseline - 0.8, read_with_offset(-0.8));
}

void test_water_temperature_offset_is_constant_across_temperatures(void)
{
    // The same offset shifts a cold and a warm reading by the same amount (a factor would not).
    WaterTemperature::set_mock_millivolts(1400);
    const double cold = read_with_offset(0.0);
    const double cold_shifted = read_with_offset(1.0);
    WaterTemperature::set_mock_millivolts(1900);
    const double warm = read_with_offset(0.0);
    const double warm_shifted = read_with_offset(1.0);
    TEST_ASSERT_TRUE(fabs(warm - cold) > 1.0);
    TEST_ASSERT_DOUBLE_WITHIN(0.001, 1.0, cold_shifted - cold);
    TEST_ASSERT_DOUBLE_WITHIN(0.001, 1.0, warm_shifted - warm);
    WaterTemperature::set_mock_millivolts(1650);
}

#pragma endregion

#pragma region Sea Temp Alpha Tests

void test_water_temperature_applies_configured_alpha(void)
{
    // alpha = 1.0 means "fully trust the new reading" (no smoothing).
    MockConfiguration full_trust_conf;
    full_trust_conf.save_sea_temp_alpha(1.0);
    full_trust_conf.save_sea_temp_offset(0.0);
    WaterTemperature full_trust(WATER_TEMP_PIN);
    WaterData full_trust_data;

    WaterTemperature::set_mock_millivolts(1650);
    full_trust.read_data(full_trust_data, full_trust_conf); // seeds temperature (first reading always adopted as-is)
    double first_reading = full_trust_data.temperature;

    WaterTemperature::set_mock_millivolts(1400); // sensor voltage changes -> different raw temperature
    full_trust.read_data(full_trust_data, full_trust_conf);
    double full_trust_second_reading = full_trust_data.temperature;

    // alpha = 0.0 means "ignore the new reading, keep the previous smoothed value".
    MockConfiguration no_trust_conf;
    no_trust_conf.save_sea_temp_alpha(0.0);
    no_trust_conf.save_sea_temp_offset(0.0);
    WaterTemperature no_trust(WATER_TEMP_PIN);
    WaterData no_trust_data;

    WaterTemperature::set_mock_millivolts(1650);
    no_trust.read_data(no_trust_data, no_trust_conf); // same seed reading as above

    WaterTemperature::set_mock_millivolts(1400); // same voltage change as above
    no_trust.read_data(no_trust_data, no_trust_conf);

    // With alpha=1.0 the second reading should have moved (tracks the new voltage).
    TEST_ASSERT_TRUE(fabs(full_trust_second_reading - first_reading) > 0.01);
    // With alpha=0.0 the second reading should be unchanged from the seed (ignores the new voltage).
    TEST_ASSERT_DOUBLE_WITHIN(0.001, first_reading, no_trust_data.temperature);

    WaterTemperature::set_mock_millivolts(1650); // restore default for other test suites
}

#pragma endregion

#pragma region Sensor fault tests

void test_water_temperature_fault_does_not_poison_the_filter(void)
{
    // A disconnected sensor reads ~-273 C. With a smoothing alpha < 1 that sample used to enter the filter and
    // keep the output out of range for a long time after the sensor came back.
    MockConfiguration conf;
    conf.save_sea_temp_alpha(0.1);
    WaterTemperature wt(WATER_TEMP_PIN);
    WaterData data;

    WaterTemperature::set_mock_millivolts(1650);
    wt.read_data(data, conf);
    TEST_ASSERT_EQUAL_INT(TEMP_ERROR_OK, data.temperature_error);
    double good = data.temperature;

    WaterTemperature::set_mock_millivolts(0); // unplugged: floating input reads 0 V
    wt.read_data(data, conf);
    TEST_ASSERT_EQUAL_INT(TEMP_ERROR_NO_SIGNAL, data.temperature_error);
    TEST_ASSERT_TRUE(isnan(data.temperature));

    WaterTemperature::set_mock_millivolts(1650); // plugged back in: first sample must be trusted straight away
    wt.read_data(data, conf);
    TEST_ASSERT_EQUAL_INT(TEMP_ERROR_OK, data.temperature_error);
    TEST_ASSERT_DOUBLE_WITHIN(0.001, good, data.temperature);

    WaterTemperature::set_mock_millivolts(1650);
}

void test_water_temperature_out_of_range_sample_is_rejected(void)
{
    MockConfiguration conf;
    WaterTemperature wt(WATER_TEMP_PIN);
    WaterData data;
    WaterTemperature::set_mock_millivolts(3000); // r = 1k ohm: about 85 C, hotter than 70 C
    wt.read_data(data, conf);
    TEST_ASSERT_EQUAL_INT(TEMP_ERROR_NO_SIGNAL, data.temperature_error);
    TEST_ASSERT_TRUE(isnan(data.temperature));
    WaterTemperature::set_mock_millivolts(1650);
}

// PCB v3.0/v4.0: NTC from 3.3V to the ADC pin, 10k from the ADC pin to GND.
void test_water_temperature_conversion_matches_pcb_divider(void)
{
    MockConfiguration conf; // alpha 1, adjustment 1
    WaterTemperature wt(WATER_TEMP_PIN);
    WaterData data;

    WaterTemperature::set_mock_millivolts(1650); // half the rail: NTC = 10k -> 25 C
    wt.read_data(data, conf);
    TEST_ASSERT_EQUAL_INT(TEMP_ERROR_OK, data.temperature_error);
    TEST_ASSERT_DOUBLE_WITHIN(0.05, 25.0, data.temperature);

    WaterTemperature wt2(WATER_TEMP_PIN);
    WaterTemperature::set_mock_millivolts(1558); // NTC = 11.18k -> 22.5 C
    wt2.read_data(data, conf);
    TEST_ASSERT_DOUBLE_WITHIN(0.1, 22.5, data.temperature);

    WaterTemperature::set_mock_millivolts(3300); // at the rail: shorted sensor
    wt2.read_data(data, conf);
    TEST_ASSERT_EQUAL_INT(TEMP_ERROR_NO_SIGNAL, data.temperature_error);

    WaterTemperature::set_mock_millivolts(1650);
}

#pragma endregion

int main()
{
    UNITY_BEGIN();

    RUN_TEST(test_water_temperature_applies_configured_offset);
    RUN_TEST(test_water_temperature_offset_is_constant_across_temperatures);
    RUN_TEST(test_water_temperature_applies_configured_alpha);
    RUN_TEST(test_water_temperature_fault_does_not_poison_the_filter);
    RUN_TEST(test_water_temperature_out_of_range_sample_is_rejected);
    RUN_TEST(test_water_temperature_conversion_matches_pcb_divider);

    return UNITY_END();
}
