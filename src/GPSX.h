#ifndef _GPSX_H
#define _GPSX_H

#ifndef NATIVE

#include "Utils.h"
#include "Agents.hpp"
// GPS_UBLOX_LIB selects the SparkFun library (see platformio.ini): 2 = v2, legacy UBX-CFG messages (M8);
// 3 = v3, CFG-VALSET configuration interface (M10, which no longer accepts the legacy UBX-CFG messages)
#ifndef GPS_UBLOX_LIB
#define GPS_UBLOX_LIB 2
#endif
#if (GPS_UBLOX_LIB == 3)
#include <SparkFun_u-blox_GNSS_v3.h>
// v3 has one class per bus and SFE_UBLOX_GNSS is the I2C-only one: GPSX picks I2C or serial at runtime, so it needs
// the all-buses class. (With SFE_UBLOX_GNSS, begin(HardwareSerial&) still compiles, through operator bool, as an
// I2C begin at address 1 on an uninitialized Wire.)
typedef SFE_UBLOX_GNSS_SUPER GNSSDevice;
#else
#include <SparkFun_u-blox_GNSS_Arduino_Library.h>
typedef SFE_UBLOX_GNSS GNSSDevice;
#endif

#ifndef GPS_RX_PIN
#define GPS_RX_PIN 17 // Default RX pin for GPS
#endif
#ifndef GPS_TX_PIN
#define GPS_TX_PIN 16 // Default TX pin for GPS
#endif

class GPSX
{
public:
    GPSX(HardwareSerial *serial_port = nullptr, int rx_pin = GPS_RX_PIN, int tx_pin = GPS_TX_PIN);
    ~GPSX();

    AB_AGENT

    void dumpStats();

private:
    void manageLowFrequency(unsigned long tstamp, Context& ctx);
    void manageHighFrequency(unsigned long tstamp, Context &ctx);
    bool enabled;
    unsigned long last_read_time;

    unsigned long next_low_freq_time; // micros() of the next 1 Hz burst, 0 = send with the next PVT
    unsigned long stats_time;   // micros() of the last dumpStats, to measure the PVT rate
    uint16_t stats_serial;      // data.serial at the last dumpStats
    bool cache_ok;
    HardwareSerial *serial_port;
    int rx_pin;
    int tx_pin;
    TaskHandle_t GNSS_Task;
    GNSSDevice myGNSS;

    GPSData data;

    bool loadFix();
    bool loadSats();
    bool loadPVT();
    bool isLowFrequencyDue(unsigned long micros);
    bool connectSerial();
    void configureGNSS();
    void setNavigationRate();
    void logModuleInfo();
};
#endif

#endif
