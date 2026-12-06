#include <unity.h>
#include <string.h>
#include <MockEEPROM.h>
#include "Conf.h"
#include <Log.h>

#ifndef TEST_CONFIGURATION
#define TEST_CONFIGURATION
// Helper function to reset configuration state
void reset_configuration()
{
    mockEEPROM.begin(512);
    mockEEPROM.write(0, 0);
    mockEEPROM.commit();
}

void setUpConfiguration(void)
{
    reset_configuration();
}

void tearDownConfiguration(void)
{
    reset_configuration();
}

#pragma region Initialization Tests

void test_configuration_constructor(void)
{
    Configuration conf;
    TEST_ASSERT_FALSE(conf.is_initialized());
}

void test_configuration_init_sets_initialized_flag(void)
{
    Configuration conf;
    TEST_ASSERT_FALSE(conf.is_initialized());
    
    TEST_ASSERT_EQUAL_INT(CONFIG_RES_VERSION_MISMATCH, conf.init());
    
    TEST_ASSERT_TRUE(conf.is_initialized());
}

void test_configuration_init_idempotent(void)
{
    Configuration conf;
    conf.init();
    TEST_ASSERT_TRUE(conf.is_initialized());
    
    // Second init should return early
    TEST_ASSERT_EQUAL_INT(CONFIG_RES_ALREADY_INITIALIZED, conf.init());
    TEST_ASSERT_TRUE(conf.is_initialized());
}

#pragma endregion

#pragma region N2KServices Tests

void test_configuration_get_services_returns_services_object(void)
{
    Configuration conf;
    conf.init();
    
    const N2KServices &svc = conf.get_services();
    TEST_ASSERT_TRUE(svc.size() > 0);
}

void test_configuration_save_services_updates_configuration(void)
{
    Configuration conf;
    conf.init();
    
    N2KServices new_svc;
    new_svc.set_use_gps(true);
    new_svc.set_use_bme(false);
    new_svc.set_use_dht(true);
    
    TEST_ASSERT_TRUE(conf.save_services(new_svc));
    
    const N2KServices &retrieved = conf.get_services();
    TEST_ASSERT_TRUE(retrieved.is_use_gps());
    TEST_ASSERT_FALSE(retrieved.is_use_bme());
    TEST_ASSERT_TRUE(retrieved.is_use_dht());
}

void test_configuration_services_persisted_after_save(void)
{
    Configuration conf1;
    conf1.init();
    
    N2KServices svc;
    svc.set_use_gps(true);
    svc.set_use_bme(true);
    svc.set_use_dht(false);
    
    TEST_ASSERT_TRUE(conf1.save_services(svc));
    
    // Create new configuration and verify persistence
    Configuration conf2;
    TEST_ASSERT_EQUAL_INT(CONFIG_RES_OK, conf2.init());
    
    const N2KServices &retrieved = conf2.get_services();
    TEST_ASSERT_TRUE(retrieved.is_use_gps());
    TEST_ASSERT_TRUE(retrieved.is_use_bme());
    TEST_ASSERT_FALSE(retrieved.is_use_dht());
}

#pragma endregion

#pragma region N2K Source Tests

void test_configuration_get_n2k_source_default(void)
{
    Configuration conf;
    conf.init();
    
    unsigned char source = conf.get_n2k_source();
    TEST_ASSERT_EQUAL_INT(DEFAULT_N2K_SOURCE, source);  // Default value
}

void test_configuration_save_n2k_source(void)
{
    Configuration conf;
    conf.init();
    
    conf.save_n2k_source(42);
    
    unsigned char source = conf.get_n2k_source();
    TEST_ASSERT_EQUAL_INT(42, source);
}

void test_configuration_n2k_source_persisted(void)
{
    Configuration conf1;
    conf1.init();
    conf1.save_n2k_source(99);
        
    Configuration conf2;   
    conf2.init();

    unsigned char source = conf2.get_n2k_source();
    TEST_ASSERT_EQUAL_INT(99, source);
}

void test_configuration_n2k_source_boundary_values(void)
{
    Configuration conf;
    conf.init();
    
    conf.save_n2k_source(0);
    TEST_ASSERT_EQUAL_INT(0, conf.get_n2k_source());
    
    conf.save_n2k_source(255);
    TEST_ASSERT_EQUAL_INT(255, conf.get_n2k_source());
}

#pragma endregion

#pragma region RPM Adjustment Tests

void test_configuration_get_rpm_adjustment_default(void)
{
    Configuration conf;
    conf.init();
    
    double rpm_adj = conf.get_rpm_adjustment();
    TEST_ASSERT_DOUBLE_WITHIN(0.0001, 1.0, rpm_adj);
}

void test_configuration_save_rpm_adjustment_positive(void)
{
    Configuration conf;
    conf.init();
    
    conf.save_rpm_adjustment(1.5);
    
    double rpm_adj = conf.get_rpm_adjustment();
    TEST_ASSERT_DOUBLE_WITHIN(0.0001, 1.5, rpm_adj);
}

void test_configuration_save_rpm_adjustment_negative(void)
{
    Configuration conf;
    conf.init();
    
    conf.save_rpm_adjustment(-2.25);
    
    double rpm_adj = conf.get_rpm_adjustment();
    TEST_ASSERT_DOUBLE_WITHIN(0.0001, -2.25, rpm_adj);
}

void test_configuration_save_rpm_adjustment_zero(void)
{
    Configuration conf;
    conf.init();
    
    conf.save_rpm_adjustment(0.0);
    
    double rpm_adj = conf.get_rpm_adjustment();
    TEST_ASSERT_EQUAL_DOUBLE(0.0, rpm_adj);
}

void test_configuration_rpm_adjustment_precision(void)
{
    Configuration conf;
    conf.init();
    
    double original = 3.14159;
    conf.save_rpm_adjustment(original);
    
    double retrieved = conf.get_rpm_adjustment();
    // Factor of 1000 means precision to 4 decimal places
    TEST_ASSERT_DOUBLE_WITHIN(0.005, original, retrieved);
}

void test_configuration_rpm_adjustment_large_values(void)
{
    Configuration conf;
    conf.init();
    
    TEST_ASSERT_TRUE(conf.save_rpm_adjustment(100.5));
    
    double rpm_adj = conf.get_rpm_adjustment();
    TEST_ASSERT_DOUBLE_WITHIN(0.001, 100.5, rpm_adj);
}

void test_configuration_rpm_adjustment_persisted(void)
{
    Configuration conf1;
    conf1.init();
    conf1.save_rpm_adjustment(2.75);
    
    Configuration conf2;
    conf2.init();
    
    double rpm_adj = conf2.get_rpm_adjustment();
    TEST_ASSERT_DOUBLE_WITHIN(0.001, 2.75, rpm_adj);
}

#pragma endregion

#pragma region Device Name Tests

void test_configuration_get_device_name_default(void)
{
    Configuration conf;
    conf.init();
    
    const char *name = conf.get_device_name();
    TEST_ASSERT_NOT_NULL(name);
}

void test_configuration_save_device_name_short(void)
{
    Configuration conf;
    conf.init();
    
    conf.save_device_name("MyDevice");
    
    const char *name = conf.get_device_name();
    TEST_ASSERT_EQUAL_STRING("MyDevice", name);
}

void test_configuration_save_device_name_single_char(void)
{
    Configuration conf;
    conf.init();
    
    conf.save_device_name("A");
    
    const char *name = conf.get_device_name();
    TEST_ASSERT_EQUAL_STRING("A", name);
}

void test_configuration_save_device_name_empty_string(void)
{
    Configuration conf;
    conf.init();
    
    conf.save_device_name("");
    
    const char *name = conf.get_device_name();
    TEST_ASSERT_EQUAL_STRING("", name);
}

void test_configuration_save_device_name_max_length(void)
{
    Configuration conf;
    conf.init();
    
    // Assuming device_name buffer is 16 bytes (typical)
    const char *long_name = "VeryLongDevice1";  // 15 chars
    conf.save_device_name(long_name);
    
    const char *name = conf.get_device_name();
    TEST_ASSERT_EQUAL_STRING(long_name, name);
}

void test_configuration_save_device_name_truncated_if_too_long(void)
{
    Configuration conf;
    conf.init();
    
    // This tests that names longer than buffer are truncated gracefully
    const char *very_long_name = "ThisIsAVeryLongDeviceNameThatExceedsTheBufferLimitAndShouldBeTruncated";
    conf.save_device_name(very_long_name);
    
    const char *name = conf.get_device_name();
    // Should be truncated to buffer size - 1
    TEST_ASSERT_NOT_NULL(name);
    TEST_ASSERT_TRUE(strlen(name) < strlen(very_long_name));
}

void test_configuration_device_name_persisted(void)
{
    Configuration conf1;
    conf1.init();
    conf1.save_device_name("StoredDevice");
    
    Configuration conf2;
    conf2.init();
    
    const char *name = conf2.get_device_name();
    TEST_ASSERT_EQUAL_STRING("StoredDevice", name);
}

void test_configuration_device_name_with_special_chars(void)
{
    Configuration conf;
    conf.init();
    
    conf.save_device_name("Device-123_v2");
    
    const char *name = conf.get_device_name();
    TEST_ASSERT_EQUAL_STRING("Device-123_v2", name);
}

#pragma endregion

#pragma region Battery Capacity Tests

void test_configuration_get_battery_capacity_default(void)
{
    Configuration conf;
    conf.init();
    
    uint32_t capacity = conf.get_batter_capacity();
    TEST_ASSERT_EQUAL_UINT32(DEFAULT_BATTERY_CAPACITY, capacity);
}

void test_configuration_save_battery_capacity_small(void)
{
    Configuration conf;
    conf.init();
    
    conf.save_battery_capacity(50);
    
    uint32_t capacity = conf.get_batter_capacity();
    TEST_ASSERT_EQUAL_UINT32(50, capacity);
}

void test_configuration_save_battery_capacity_large(void)
{
    Configuration conf;
    conf.init();
    
    conf.save_battery_capacity(10000);
    
    uint32_t capacity = conf.get_batter_capacity();
    TEST_ASSERT_EQUAL_UINT32(10000, capacity);
}

void test_configuration_save_battery_capacity_zero(void)
{
    Configuration conf;
    conf.init();
    
    conf.save_battery_capacity(0);
    
    uint32_t capacity = conf.get_batter_capacity();
    TEST_ASSERT_EQUAL_UINT32(0, capacity);
}

void test_configuration_battery_capacity_max_uint32(void)
{
    Configuration conf;
    conf.init();
    
    conf.save_battery_capacity(UINT16_MAX);
    
    uint32_t capacity = conf.get_batter_capacity();
    TEST_ASSERT_EQUAL_UINT32(UINT16_MAX, capacity);
}

void test_configuration_battery_capacity_persisted(void)
{
    Configuration conf1;
    conf1.init();
    conf1.save_battery_capacity(12000);
    
    Configuration conf2;
    conf2.init();
    
    uint32_t capacity = conf2.get_batter_capacity();
    TEST_ASSERT_EQUAL_UINT32(12000, capacity);
}

void test_configuration_battery_capacity_typical_values(void)
{
    Configuration conf;
    conf.init();
    
    // Test typical marine battery capacities
    uint32_t test_values[] = {100, 200, 500, 1000, 5000};
    
    for (size_t i = 0; i < sizeof(test_values)/sizeof(test_values[0]); i++)
    {
        conf.save_battery_capacity(test_values[i]);
        TEST_ASSERT_EQUAL_UINT32(test_values[i], conf.get_batter_capacity());
    }
}

#pragma endregion

#pragma region Meteo Source Tests

void test_configuration_get_pressure_source_bme_enabled(void)
{
    Configuration conf;
    conf.init();
    
    N2KServices svc = conf.get_services();
    svc.set_use_bme(true);
    conf.save_services(svc);
    
    MeteoSource source = conf.get_pressure_source();
    TEST_ASSERT_EQUAL_INT(METEO_BME, source);
}

void test_configuration_get_pressure_source_bme_disabled(void)
{
    Configuration conf;
    conf.init();
    
    N2KServices svc = conf.get_services();
    svc.set_use_bme(false);
    conf.save_services(svc);
    
    MeteoSource source = conf.get_pressure_source();
    TEST_ASSERT_EQUAL_INT(METEO_NONE, source);
}

void test_configuration_get_temperature_source_dht_enabled(void)
{
    Configuration conf;
    conf.init();
    
    N2KServices svc = conf.get_services();
    svc.set_use_dht(true);
    svc.set_use_bme(false);
    conf.save_services(svc);
    
    MeteoSource source = conf.get_temperature_source();
    TEST_ASSERT_EQUAL_INT(METEO_DHT, source);
}

void test_configuration_get_temperature_source_bme_fallback(void)
{
    Configuration conf;
    conf.init();
    
    N2KServices svc = conf.get_services();
    svc.set_use_dht(false);
    svc.set_use_bme(true);
    conf.save_services(svc);
    
    MeteoSource source = conf.get_temperature_source();
    TEST_ASSERT_EQUAL_INT(METEO_BME, source);
}

void test_configuration_get_temperature_source_priority_dht_over_bme(void)
{
    Configuration conf;
    conf.init();
    
    N2KServices svc = conf.get_services();
    svc.set_use_dht(true);
    svc.set_use_bme(true);
    conf.save_services(svc);
    
    MeteoSource source = conf.get_temperature_source();
    TEST_ASSERT_EQUAL_INT(METEO_DHT, source);  // DHT has priority
}

void test_configuration_get_temperature_source_none(void)
{
    Configuration conf;
    conf.init();
    
    N2KServices svc = conf.get_services();
    svc.set_use_dht(false);
    svc.set_use_bme(false);
    conf.save_services(svc);
    
    MeteoSource source = conf.get_temperature_source();
    TEST_ASSERT_EQUAL_INT(METEO_NONE, source);
}

void test_configuration_get_humidity_source_dht_enabled(void)
{
    Configuration conf;
    conf.init();
    
    N2KServices svc = conf.get_services();
    svc.set_use_dht(true);
    svc.set_use_bme(false);
    conf.save_services(svc);
    
    MeteoSource source = conf.get_humidity_source();
    TEST_ASSERT_EQUAL_INT(METEO_DHT, source);
}

void test_configuration_get_humidity_source_bme_fallback(void)
{
    Configuration conf;
    conf.init();
    
    N2KServices svc = conf.get_services();
    svc.set_use_dht(false);
    svc.set_use_bme(true);
    conf.save_services(svc);
    
    MeteoSource source = conf.get_humidity_source();
    TEST_ASSERT_EQUAL_INT(METEO_BME, source);
}

void test_configuration_get_humidity_source_priority_dht_over_bme(void)
{
    Configuration conf;
    conf.init();
    
    N2KServices svc = conf.get_services();
    svc.set_use_dht(true);
    svc.set_use_bme(true);
    conf.save_services(svc);
    
    MeteoSource source = conf.get_humidity_source();
    TEST_ASSERT_EQUAL_INT(METEO_DHT, source);  // DHT has priority
}

void test_configuration_get_temperature_el_source_both_enabled(void)
{
    Configuration conf;
    conf.init();
    
    N2KServices svc = conf.get_services();
    svc.set_use_dht(true);
    svc.set_use_bme(true);
    conf.save_services(svc);
    
    MeteoSource source = conf.get_temperature_el_source();
    TEST_ASSERT_EQUAL_INT(METEO_BME, source);
}

void test_configuration_get_temperature_el_source_only_dht(void)
{
    Configuration conf;
    conf.init();
    
    N2KServices svc = conf.get_services();
    svc.set_use_dht(true);
    svc.set_use_bme(false);
    conf.save_services(svc);
    
    MeteoSource source = conf.get_temperature_el_source();
    TEST_ASSERT_EQUAL_INT(METEO_NONE, source);
}

void test_configuration_get_temperature_el_source_only_bme(void)
{
    Configuration conf;
    conf.init();
    
    N2KServices svc = conf.get_services();
    svc.set_use_dht(false);
    svc.set_use_bme(true);
    conf.save_services(svc);
    
    MeteoSource source = conf.get_temperature_el_source();
    TEST_ASSERT_EQUAL_INT(METEO_NONE, source);
}

void test_configuration_get_temperature_el_source_none_enabled(void)
{
    Configuration conf;
    conf.init();
    
    N2KServices svc = conf.get_services();
    svc.set_use_dht(false);
    svc.set_use_bme(false);
    conf.save_services(svc);
    
    MeteoSource source = conf.get_temperature_el_source();
    TEST_ASSERT_EQUAL_INT(METEO_NONE, source);
}

#pragma endregion

#pragma region Integration Tests

void test_configuration_save_multiple_values(void)
{
    Configuration conf;
    conf.init();
    
    conf.save_device_name("TestDevice");
    conf.save_rpm_adjustment(1.5);
    conf.save_n2k_source(50);
    conf.save_battery_capacity(5000);
    
    TEST_ASSERT_EQUAL_STRING("TestDevice", conf.get_device_name());
    TEST_ASSERT_DOUBLE_WITHIN(0.0001, 1.5, conf.get_rpm_adjustment());
    TEST_ASSERT_EQUAL_INT(50, conf.get_n2k_source());
    TEST_ASSERT_EQUAL_UINT32(5000, conf.get_batter_capacity());
}

void test_configuration_persistence_roundtrip(void)
{
    // First configuration instance - set values
    {
        Configuration conf1;
        conf1.init();
        
        conf1.save_device_name("StoredDevice");
        conf1.save_rpm_adjustment(2.25);
        conf1.save_n2k_source(75);
        conf1.save_battery_capacity(8000);
        
        N2KServices svc;
        svc.set_use_gps(true);
        svc.set_use_bme(true);
        svc.set_use_dht(false);
        conf1.save_services(svc);
    }
    
    // Second configuration instance - verify persistence
    {
        Configuration conf2;
        conf2.init();
        
        TEST_ASSERT_EQUAL_STRING("StoredDevice", conf2.get_device_name());
        TEST_ASSERT_DOUBLE_WITHIN(0.0001, 2.25, conf2.get_rpm_adjustment());
        TEST_ASSERT_EQUAL_INT(75, conf2.get_n2k_source());
        TEST_ASSERT_EQUAL_UINT32(8000, conf2.get_batter_capacity());
        
        const N2KServices &svc = conf2.get_services();
        TEST_ASSERT_TRUE(svc.is_use_gps());
        TEST_ASSERT_TRUE(svc.is_use_bme());
        TEST_ASSERT_FALSE(svc.is_use_dht());
    }
}

void test_configuration_independent_instances(void)
{
    Configuration conf1;
    conf1.init();
    conf1.save_device_name("Device1");
    
    Configuration conf2;
    conf2.init();
    conf2.save_device_name("Device2");
    
    // Both should reflect their own saves
    TEST_ASSERT_EQUAL_STRING("Device1", conf1.get_device_name());
    TEST_ASSERT_EQUAL_STRING("Device2", conf2.get_device_name());
}

void test_configuration_overwrite_values(void)
{
    Configuration conf;
    conf.init();
    
    conf.save_device_name("FirstName");
    TEST_ASSERT_EQUAL_STRING("FirstName", conf.get_device_name());
    
    conf.save_device_name("SecondName");
    TEST_ASSERT_EQUAL_STRING("SecondName", conf.get_device_name());
    
    conf.save_rpm_adjustment(1.0);
    TEST_ASSERT_DOUBLE_WITHIN(0.0001, 1.0, conf.get_rpm_adjustment());
    
    conf.save_rpm_adjustment(-1.0);
    TEST_ASSERT_DOUBLE_WITHIN(0.0001, -1.0, conf.get_rpm_adjustment());
}

void test_configuration_ble_passkey_defaults_to_zero_without_persisted_value(void)
{
    // native/test builds use in-memory persistence defaulting to 0 (no persisted passkey), so BLE stays open
    Configuration conf;
    TEST_ASSERT_EQUAL_UINT32(0, conf.get_ble_passkey());
}

#pragma endregion

#pragma region BLE passkey persistence

// Persistence stub: returns a fixed stored value and remembers what was saved
class StubBlePasskeyPersistence : public BlePasskeyPersistence
{
public:
    uint32_t stored;
    bool init_ok = true;
    int saves = 0;
    StubBlePasskeyPersistence(uint32_t v) : stored(v) {}
    virtual bool init_persistence() override { return init_ok; }
    virtual bool save_ble_passkey(uint32_t pk) override { stored = pk; saves++; return true; }
    virtual uint32_t load_ble_passkey() override { return stored; }
};

// Always succeeds with a fresh (matching-version) Conf, so these tests stay isolated from the
// EEPROM version-mismatch behaviour exercised elsewhere in this file.
class OkConfigurationPersistence : public ConfigurationPersistence
{
public:
    virtual bool init_persistence() override { return true; }
    virtual bool save_configuration(const Conf &c) override { return true; }
    virtual bool load_configuration(Conf &c) override { c = Conf(); return true; }
};

// A v6 Conf had the same layout, but the sea temp field held a x100 factor (100 = 1.0).
class V6ConfigurationPersistence : public ConfigurationPersistence
{
public:
    Conf saved;
    int saves = 0;
    virtual bool init_persistence() override { return true; }
    virtual bool save_configuration(const Conf &c) override { saved = c; saves++; return true; }
    virtual bool load_configuration(Conf &c) override
    {
        c = Conf();
        c.conf_version = 0x06;
        c.sea_temp_offset = 100; // was factor 1.00
        c.battery_capacity_Ah = 123;
        return true;
    }
};

void test_configuration_migrates_v6_sea_temp_factor_to_zero_offset(void)
{
    V6ConfigurationPersistence p;
    Configuration conf(&p);
    TEST_ASSERT_EQUAL_INT(CONFIG_RES_OK, conf.init());
    TEST_ASSERT_DOUBLE_WITHIN(0.001, 0.0, conf.get_sea_temp_offset());
    TEST_ASSERT_EQUAL_UINT16(123, conf.get_batter_capacity()); // other settings kept
    TEST_ASSERT_EQUAL_INT(1, p.saves);
    TEST_ASSERT_EQUAL_UINT8(CONF_VERSION, p.saved.conf_version);
    TEST_ASSERT_EQUAL_INT16(0, p.saved.sea_temp_offset);
}

void test_configuration_sea_temp_offset_defaults_to_zero(void)
{
    Configuration conf;
    conf.init();
    TEST_ASSERT_DOUBLE_WITHIN(0.001, 0.0, conf.get_sea_temp_offset());
}

void test_ble_passkey_loads_stored_value(void)
{
    OkConfigurationPersistence ok;
    StubBlePasskeyPersistence p(246810);
    Configuration conf(&ok, &p);
    TEST_ASSERT_EQUAL_INT(CONFIG_RES_OK, conf.init());
    TEST_ASSERT_EQUAL_UINT32(246810, conf.get_ble_passkey());
}

void test_ble_passkey_save_goes_to_persistence(void)
{
    OkConfigurationPersistence ok;
    StubBlePasskeyPersistence p(0);
    Configuration conf(&ok, &p);
    conf.init();
    TEST_ASSERT_TRUE(conf.save_ble_passkey(123456));
    TEST_ASSERT_EQUAL_UINT32(123456, conf.get_ble_passkey());
    TEST_ASSERT_EQUAL_UINT32(123456, p.stored);
    TEST_ASSERT_EQUAL_INT(1, p.saves);
}

void test_ble_passkey_persistence_failure_is_non_fatal(void)
{
    OkConfigurationPersistence ok;
    StubBlePasskeyPersistence p(42);
    p.init_ok = false;
    Configuration conf(&ok, &p);
    TEST_ASSERT_EQUAL_INT(CONFIG_RES_OK, conf.init());
    TEST_ASSERT_TRUE(conf.is_initialized());
    TEST_ASSERT_EQUAL_UINT32(0, conf.get_ble_passkey());
}

void test_ble_passkey_is_default_for_factory_value(void)
{
    OkConfigurationPersistence ok;
    StubBlePasskeyPersistence p(BLE_PASSKEY_FACTORY_DEFAULT);
    Configuration conf(&ok, &p);
    conf.init();
    TEST_ASSERT_TRUE(conf.is_ble_passkey_default());
}

void test_ble_passkey_is_not_default_for_custom_value(void)
{
    OkConfigurationPersistence ok;
    StubBlePasskeyPersistence p(123456);
    Configuration conf(&ok, &p);
    conf.init();
    TEST_ASSERT_FALSE(conf.is_ble_passkey_default());
}

#pragma endregion

#pragma region EngineHours persistence

// Persistence stub: returns a fixed stored value and remembers what was saved
class StubEngineHoursPersistence : public EngineHoursPersistence
{
public:
    uint64_t stored;
    bool init_ok = true;
    int saves = 0;
    StubEngineHoursPersistence(uint64_t v) : stored(v) {}
    virtual bool init_persistence() override { return init_ok; }
    virtual bool save_engine_hours(uint64_t h) override { stored = h; saves++; return true; }
    virtual uint64_t load_engine_hours() override { return stored; }
};

void test_engine_hours_loads_stored_value(void)
{
    StubEngineHoursPersistence p(5ULL * 3600 * 1000 + 250); // 5 h and 250 ms
    EngineHours eh(&p);
    TEST_ASSERT_EQUAL_INT(CONFIG_RES_OK, eh.init());
    TEST_ASSERT_EQUAL_UINT64(5ULL * 3600 * 1000 + 250, eh.get_engine_hours());
}

void test_engine_hours_erased_storage_reads_as_zero(void)
{
    // erased flash reads back as all ones
    StubEngineHoursPersistence p(0xFFFFFFFFFFFFFFFFULL);
    EngineHours eh(&p);
    eh.init();
    TEST_ASSERT_EQUAL_UINT64(0, eh.get_engine_hours());
}

void test_engine_hours_implausible_value_reads_as_zero(void)
{
    StubEngineHoursPersistence p(100001ULL * 3600 * 1000); // just over 100 000 h
    EngineHours eh(&p);
    eh.init();
    TEST_ASSERT_EQUAL_UINT64(0, eh.get_engine_hours());

    StubEngineHoursPersistence ok(100000ULL * 3600 * 1000); // right at the limit is accepted
    EngineHours eh2(&ok);
    eh2.init();
    TEST_ASSERT_EQUAL_UINT64(100000ULL * 3600 * 1000, eh2.get_engine_hours());
}

void test_engine_hours_save_goes_to_persistence(void)
{
    StubEngineHoursPersistence p(0);
    EngineHours eh(&p);
    eh.init();
    TEST_ASSERT_TRUE(eh.save_engine_hours(123456));
    TEST_ASSERT_EQUAL_UINT64(123456, eh.get_engine_hours());
    TEST_ASSERT_EQUAL_UINT64(123456, p.stored);
    TEST_ASSERT_EQUAL_INT(1, p.saves);
}

void test_engine_hours_init_fails_when_persistence_fails(void)
{
    StubEngineHoursPersistence p(42);
    p.init_ok = false;
    EngineHours eh(&p);
    TEST_ASSERT_EQUAL_INT(CONFIG_RES_EEPROM_FAIL, eh.init());
    TEST_ASSERT_FALSE(eh.is_initialized());
}

void test_engine_hours_independent_of_configuration_storage(void)
{
    // saving/growing the configuration must not touch the engine hours
    StubEngineHoursPersistence p(7777);
    EngineHours eh(&p);
    eh.init();
    MockConfiguration conf;
    conf.init();
    conf.save_device_name("Boat");
    conf.save_rpm_adjustment(1.23);
    TEST_ASSERT_EQUAL_UINT64(7777, eh.get_engine_hours());
    TEST_ASSERT_EQUAL_INT(0, p.saves);
}

#pragma endregion

// Test runner
void run_configuration_tests(void)
{
    // Engine hours persistence
    RUN_TEST(test_engine_hours_loads_stored_value);
    RUN_TEST(test_engine_hours_erased_storage_reads_as_zero);
    RUN_TEST(test_engine_hours_implausible_value_reads_as_zero);
    RUN_TEST(test_engine_hours_save_goes_to_persistence);
    RUN_TEST(test_engine_hours_init_fails_when_persistence_fails);
    RUN_TEST(test_engine_hours_independent_of_configuration_storage);

    // Initialization
    RUN_TEST(test_configuration_constructor);
    RUN_TEST(test_configuration_init_sets_initialized_flag);
    RUN_TEST(test_configuration_init_idempotent);
    
    // N2KServices
    RUN_TEST(test_configuration_get_services_returns_services_object);
    RUN_TEST(test_configuration_save_services_updates_configuration);
    RUN_TEST(test_configuration_services_persisted_after_save);
    
    // N2K Source
    RUN_TEST(test_configuration_get_n2k_source_default);
    RUN_TEST(test_configuration_save_n2k_source);
    RUN_TEST(test_configuration_n2k_source_persisted);
    RUN_TEST(test_configuration_n2k_source_boundary_values);
    
    // RPM Adjustment
    RUN_TEST(test_configuration_get_rpm_adjustment_default);
    RUN_TEST(test_configuration_save_rpm_adjustment_positive);
    RUN_TEST(test_configuration_save_rpm_adjustment_negative);
    RUN_TEST(test_configuration_save_rpm_adjustment_zero);
    RUN_TEST(test_configuration_rpm_adjustment_precision);
    RUN_TEST(test_configuration_rpm_adjustment_large_values);
    RUN_TEST(test_configuration_rpm_adjustment_persisted);
    
    // Device Name
    RUN_TEST(test_configuration_get_device_name_default);
    RUN_TEST(test_configuration_save_device_name_short);
    RUN_TEST(test_configuration_save_device_name_single_char);
    RUN_TEST(test_configuration_save_device_name_empty_string);
    RUN_TEST(test_configuration_save_device_name_max_length);
    RUN_TEST(test_configuration_save_device_name_truncated_if_too_long);
    RUN_TEST(test_configuration_device_name_persisted);
    RUN_TEST(test_configuration_device_name_with_special_chars);
    
    // Battery Capacity
    RUN_TEST(test_configuration_get_battery_capacity_default);
    RUN_TEST(test_configuration_save_battery_capacity_small);
    RUN_TEST(test_configuration_save_battery_capacity_large);
    RUN_TEST(test_configuration_save_battery_capacity_zero);
    RUN_TEST(test_configuration_battery_capacity_max_uint32);
    RUN_TEST(test_configuration_battery_capacity_persisted);
    RUN_TEST(test_configuration_battery_capacity_typical_values);

    // Meteo Sources
    RUN_TEST(test_configuration_get_pressure_source_bme_enabled);
    RUN_TEST(test_configuration_get_pressure_source_bme_disabled);
    RUN_TEST(test_configuration_get_temperature_source_dht_enabled);
    RUN_TEST(test_configuration_get_temperature_source_bme_fallback);
    RUN_TEST(test_configuration_get_temperature_source_priority_dht_over_bme);
    RUN_TEST(test_configuration_get_temperature_source_none);
    RUN_TEST(test_configuration_get_humidity_source_dht_enabled);
    RUN_TEST(test_configuration_get_humidity_source_bme_fallback);
    RUN_TEST(test_configuration_get_humidity_source_priority_dht_over_bme);
    RUN_TEST(test_configuration_get_temperature_el_source_both_enabled);
    RUN_TEST(test_configuration_get_temperature_el_source_only_dht);
    RUN_TEST(test_configuration_get_temperature_el_source_only_bme);
    RUN_TEST(test_configuration_get_temperature_el_source_none_enabled);
    
    // Integration Tests
    RUN_TEST(test_configuration_save_multiple_values);
    RUN_TEST(test_configuration_persistence_roundtrip);
    RUN_TEST(test_configuration_independent_instances);
    RUN_TEST(test_configuration_overwrite_values);
    RUN_TEST(test_configuration_ble_passkey_defaults_to_zero_without_persisted_value);

    // BLE passkey persistence
    RUN_TEST(test_configuration_migrates_v6_sea_temp_factor_to_zero_offset);
    RUN_TEST(test_configuration_sea_temp_offset_defaults_to_zero);
    RUN_TEST(test_ble_passkey_loads_stored_value);
    RUN_TEST(test_ble_passkey_save_goes_to_persistence);
    RUN_TEST(test_ble_passkey_persistence_failure_is_non_fatal);
    RUN_TEST(test_ble_passkey_is_default_for_factory_value);
    RUN_TEST(test_ble_passkey_is_not_default_for_custom_value);
}
#endif