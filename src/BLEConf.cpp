#include "BLEConf.h"
#include "N2K_router.h"
#include "Utils.h"
#include "Conf.h"
#include <Log.h>
#include <limits>
#include <math.h>

static const char *BLE_LOG_TAG = "BLX";

#define BLE_UPDATE_PERIOD 1000000

BLEConf::BLEConf(command_callback cback, InternalBLEState *internalState)
    : enabled(false), ble(BLE_SERVICE_UUID, BLE_DEFAULT_SERVICE_NAME, this, internalState), last_sent(0),
      c_back(cback), ble_settings_handle(-1), ble_conf_handle(-1), ble_heartbeat_handle(-1), initialized(false), services_buffer(128),
      last_activity(0), last_passkey(0)
{
}

BLEConf::~BLEConf()
{
}

const char *BLEConf::get_device_name()
{
  return ble.get_device_name();
}

void BLEConf::on_write(int handle, const char *value)
{
  if (!initialized)
    return;

  last_activity = _micros();
  
  if (handle == ble_heartbeat_handle)
  {
    // keep-alive only: writable without pairing, never dispatched as a command
  }
  else if (handle == ble_conf_handle)
  {
    const char command = 'S';
    if (c_back)
      c_back(command, value);
  }
  else if (handle == ble_settings_handle)
  {
    const char command = value[0];
    if (command == '\0')
      return; // empty write: there is no command and no payload after the terminator to read
    const char *command_value = (value + sizeof(char));
    if (c_back)
      c_back(command, command_value);
  }
}

// The advertised name: the configured one, or N2KRouter-<n2k source> when none is configured.
// Shared by setup() and loop() so the loop doesn't overwrite the default with the (empty) configured name.
static void resolve_device_name(Configuration &conf, char *device_name, size_t l)
{
  strncpy(device_name, conf.get_device_name(), l - 1);
  device_name[l - 1] = '\0';
  if (strlen(device_name) == 0)
  {
    snprintf(device_name, l, "N2KRouter-%04X", conf.get_n2k_source());
  }
}

void BLEConf::setup(Context &ctx)
{
  if (initialized)
    return;

  initialized = true;
  char device_name[32];
  resolve_device_name(ctx.conf, device_name, sizeof(device_name));

  Log::tracex(BLE_LOG_TAG, "Setup", "Initializing BLE {%s}", device_name);
  ble.set_device_name(device_name);
  // pairing requires the device passkey (0 = open access); must be set before ble.setup()
  last_passkey = ctx.conf.get_ble_passkey();
  ble.set_passkey(last_passkey);
  ble.add_field("data", BLE_DATA_UUID);
  ble_conf_handle = ble.add_setting("conf", BLE_CONF_UUID);
  ble_settings_handle = ble.add_setting("command", BLE_COMMAND_UUID);
  ble_heartbeat_handle = ble.add_setting("heartbeat", BLE_HEARTBEAT_UUID, false);
  ble.setup();

  const N2KServices &c = ctx.conf.get_services();
  char cstr[c.size() + 1];
  c.to_string(cstr, sizeof(cstr));
  ble.set_setting_value(0, cstr);

  ble.begin();
  Log::tracex(BLE_LOG_TAG, "Setup", "Initialized BLE Conf {%s}", cstr);
}

template <typename T>
static inline T to_int(double value, double factor, T invalid_value)
{
  if (isnan(value))
    return invalid_value;
  double v = value * factor;
  // a plain cast of an out-of-range double is undefined behaviour: saturate instead
  if (v <= (double)std::numeric_limits<T>::min())
    return std::numeric_limits<T>::min();
  if (v >= (double)std::numeric_limits<T>::max())
    return std::numeric_limits<T>::max();
  return (T)v;
}

#define BUFFER_LAYOUT_VERSION 14

void fill_buffer(ByteBuffer &buffer, Context &ctx)
{
  Configuration &conf = ctx.conf;
  Data &data_cache = ctx.data_cache;
  N2KStats s(ctx.n2k.getStats());

  const int8_t _gpsFix = data_cache.gps.fix;
  const uint32_t _atmo = to_int(data_cache.get_pressure(conf), 10.0, INVALID_U32);
  const int16_t _temp = to_int(data_cache.get_temperature(conf), 10.0, INVALID_16);
  const int16_t _hum = to_int(data_cache.get_humidity(conf), 100.0, INVALID_16);
  const int32_t _lat = to_int(data_cache.gps.latitude_signed, 1000000.0, INVALID_32);
  const int32_t _lon = to_int(data_cache.gps.longitude_signed, 1000000.0, INVALID_32);
  const int16_t _sog = to_int(data_cache.gps.sog, 100.0, INVALID_16);
  const int16_t _cog = to_int(data_cache.gps.cog, 10.0, INVALID_16);
  const int16_t _current = to_int(data_cache.battery_svc.current, 100.0, INVALID_16);
  const int16_t _voltage = to_int(data_cache.battery_svc.voltage, 100.0, INVALID_16);
  const int16_t _soc = to_int(data_cache.battery_svc.soc, 100.0, INVALID_16);
  const uint32_t _rpmAdj = to_int(conf.get_rpm_adjustment(), 10000.0, INVALID_U32);
  const int32_t _timestamp = data_cache.gps.gps_unix_time;
  const uint16_t _rpm = data_cache.engine.rpm;
  const int32_t _mem = get_free_mem();
  const int8_t _canbus = s.canbus;
  const int32_t _canbus_s = s.sent;
  const int32_t _canbus_e = s.fail;
  const uint32_t _engine_time = static_cast<uint32_t>(data_cache.engine.engine_time / 1000L); // send engine time in seconds
  const uint16_t _services = conf.get_services().serialize();
  const uint8_t _n2k_source = conf.get_n2k_source();
  const int16_t _stw = to_int(data_cache.water_data.speed, 100.0, INVALID_16);
  const int16_t _water_temp = to_int(data_cache.water_data.temperature, 10.0, INVALID_16);
  const uint32_t _stw_adjustment = to_int(conf.get_stw_paddle_adjustment(), 100.0, INVALID_U32);
  const uint32_t _stw_alpha = to_int(conf.get_stw_paddle_alpha(), 100.0, INVALID_U32);
  const int32_t _sea_temp_offset = (int32_t)lround(conf.get_sea_temp_offset() * 100.0); // degrees C x100, signed
  const uint32_t _sea_temp_alpha = to_int(conf.get_sea_temp_alpha(), 100.0, INVALID_U32);
  const uint16_t _battery_capacity = conf.get_batter_capacity();
  const uint8_t _ble_passkey_default = conf.is_ble_passkey_default() ? 1 : 0;
  const uint16_t _magn_deviation = to_int(data_cache.gps.magn_deviation, 100.0, INVALID_16);
  const int16_t _hdop = to_int(data_cache.gps.hdop, 100.0, INVALID_16);
  const int16_t _pdop = to_int(data_cache.gps.pdop, 100.0, INVALID_16);
  const int16_t _vdop = to_int(data_cache.gps.vdop, 100.0, INVALID_16);
  const int16_t _tdop = to_int(data_cache.gps.tdop, 100.0, INVALID_16);
  const int16_t _uere = to_int(2.0, 100.0, INVALID_16); // hardcoded UERE (meters)

  buffer.reset()
      << (uint8_t)BUFFER_LAYOUT_VERSION   // version
      << _gpsFix      // 1 2
      << _atmo        // 4 6
      << _temp        // 2 8
      << _hum         // 2 10
      << _lat         // 4 14
      << _lon         // 4 18
      << _mem         // 4 22
      << _canbus      // 1 23
      << _canbus_s    // 4 27
      << _canbus_e    // 4 31
      << _sog         // 2 33
      << _cog         // 2 35
      << _rpm         // 2 37
      << _engine_time // 4 41
      << _timestamp   // 4 45
      << _services    // 2 47
      << _rpmAdj      // 4 51
      << _current     // 2 53
      << _voltage     // 2 55
      << _soc         // 2 57
      << _n2k_source  // 1 58 
      << _stw         // 2 60
      << _water_temp  // 2 62
      << _stw_adjustment      // 4 66
      << _stw_alpha           // 4 70
      << _sea_temp_offset     // 4 74
      << _sea_temp_alpha      // 4 78 
      << _battery_capacity    // 2 80
      << _ble_passkey_default  // 1 81
      << _magn_deviation      // 2 83
      << _hdop                // 2 85
      << _pdop                // 2 87
      << _vdop                // 2 89
      << _tdop                // 2 91
      << _uere;               // 2 93
  // STW calibration table: count (1) then always STW_TABLE_MAX_POINTS fixed slots
  // of (raw100, kn100) = raw speed and calibrated speed in knots x100, unused slots zero, so the layout never changes: 94..113
  const StwCalibration &table = conf.get_stw_table();
  buffer << table.size();
  for (uint8_t i = 0; i < STW_TABLE_MAX_POINTS; i++)
  {
    const bool used = i < table.size();
    const uint16_t raw100 = used ? table.point(i).raw100 : 0;
    const uint16_t kn100 = used ? table.point(i).kn100 : 0;
    buffer << raw100 << kn100;
  }
  // 114 bytes used, plenty of room in 128 byte buffer
}

void BLEConf::loop(unsigned long ms, Context &ctx)
{
  if (enabled && check_elapsed(ms, last_sent, BLE_UPDATE_PERIOD))
  {
    char device_name[32];
    resolve_device_name(ctx.conf, device_name, sizeof(device_name));
    // the BLE layer truncates names to 15 chars, compare on the same footing
    if (strncmp(ble.get_device_name(), device_name, 15))
    {
      ble.set_device_name(device_name);
    }
    uint32_t passkey = ctx.conf.get_ble_passkey();
    if (passkey != last_passkey)
    {
      ble.change_passkey(passkey);
      last_passkey = passkey;
    }
    if (last_activity==0 || ((ms-last_activity) < BLE_INACTIVITY_TIMEOUT))
    {
      fill_buffer(services_buffer, ctx);
      //Log::tracex(BLE_LOG_TAG, "Update", "Sending BLE data length {%d}", services_buffer.length());
      ble.set_field_value(0, services_buffer.data(), services_buffer.length());
    }
    else
    {
      //Log::tracex(BLE_LOG_TAG, "Inactivity", "No activity for %lu ms, disabling BLE", (ms - last_activity));
    }
  }
}

bool BLEConf::is_enabled()
{
  return enabled;
}

void BLEConf::enable(Context &ctx)
{
  if (initialized)
    enabled = true;
}

void BLEConf::disable(Context &ctx)
{
  enabled = false;
}
