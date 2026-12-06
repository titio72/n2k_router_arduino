
#ifndef NATIVE
#include "GPSX.h"
#include <Utils.h>
#include <TwoWireProvider.h>
#include <Log.h>
#include <WMM_Tinier.h>
#include "N2K_router.h"
#include "Conf.h"
#include "Data.h"

// enable/disable sending sats 130577
#define SEND_SATS 0

static WMM_Tinier myDeclination;
static bool WMM_init = false;

const int NAVIGATION_DATA_FREQUENCY = 10;               // Hz, PVT epochs: rapid update PGNs (position, COG/SOG)
const unsigned long LOW_FREQUENCY_PERIOD_USEC = 1000000; // 1 Hz PGNs (GNSS position/status, variation, time)

const int GPS_SERIAL_SPEED = 57600; // Default speed for GPS serial port

// Speeds tried, one per attempt, when the module does not answer at GPS_SERIAL_SPEED (u-blox factory default is 9600)
const int GPS_SERIAL_FALLBACK_SPEEDS[] = {9600, 115200, 38400};
const int GPS_SERIAL_FALLBACK_COUNT = sizeof(GPS_SERIAL_FALLBACK_SPEEDS) / sizeof(GPS_SERIAL_FALLBACK_SPEEDS[0]);

const char* GPS_LOG_TAG = "GPS";

const char *SATS_TYPES[] = {
    "GPS     ", "SBAS    ", "Galileo ",
    "BeiDou  ", "IMES    ", "QZSS    ", "GLONASS "};

void reset_gps_data(GPSData &data)
{
    data.latitude_signed = NAN;  // Signed latitude for NMEA
    data.longitude_signed = NAN; // Signed longitude for NMEA
    data.cog = NAN;              // Course over ground
    data.sog = NAN;              // Speed over ground
    data.hdop = NAN;             // Horizontal Dilution of Precision
    data.pdop = NAN;             // Position Dilution of Precision
    data.vdop = NAN;             // Vertical Dilution of Precision
    data.tdop = NAN;             // Time Dilution of Precision
    data.fix = 0;                // GNSS fix type (0=no fix, 1=dead reckoning, 2=2D, 3=3D, 4=GNSS, 5=Time fix)
    data.gps_unix_time = 0;      // in seconds since epoch

    data.nSat = 0;
    data.nUsedSats = 0;
}

bool GPSX::loadSats()
{
    if (!myGNSS.getNAVSAT()) {
        return false;
    }

    sat *satellites = data.satellites;
    UBX_NAV_SAT_data_t *d = &myGNSS.packetUBXNAVSAT->data;
    int usedSats = 0;
    for (int i = 0; i < d->header.numSvs; i++)
    {
        satellites[i].sat_id = d->blocks[i].svId;
        satellites[i].az = d->blocks[i].azim;
        satellites[i].elev = d->blocks[i].elev;
        satellites[i].db = d->blocks[i].cno;
        satellites[i].used = d->blocks[i].flags.bits.svUsed;

        if (satellites[i].used && usedSats < MAX_USED_SATS_SIZE)
        {
            data.sats[usedSats] = satellites[i].sat_id;
            usedSats++;
            // Log::tracex(GPS_LOG_TAG, "Sat {%s} PRN {%d} Az {%d} Elev {%d} DB {%d}",
            //     SATS_TYPES[d->blocks[i].gnssId], satellites[i].sat_id,
            //     satellites[i].az, satellites[i].elev, satellites[i].db);
        }
    }
    data.nUsedSats = usedSats;
    data.nSat = d->header.numSvs;
    // Log::tracex(GPS_LOG_TAG, "Loaded {%d/%d} sats", data.nUsedSats, data.nSat);
    return true;
}

bool GPSX::loadPVT()
{
    cache_ok = false;
    if (!myGNSS.getPVT())
        return false;

    cache_ok = true;

    data.fix = myGNSS.getFixType();

    if (myGNSS.getTimeFullyResolved())
    {
        uint32_t micros = 0;
        uint32_t time = myGNSS.getUnixEpoch(micros);
        data.gps_unix_time = time;
        data.gps_unix_time_ms = micros / 1000; // convert to milliseconds
        data.year = myGNSS.getYear();
        data.month = myGNSS.getMonth();
        data.day = myGNSS.getDay();
    }
    else
    {
        data.gps_unix_time = 0;
        data.gps_unix_time_ms = 0;
        data.year = 0;
        data.month = 0;
        data.day = 0;
    }

    if (myGNSS.getGnssFixOk())
    {
        // doubles: a float has 24 bits of mantissa, i.e. only ~0.5 m of resolution on a longitude of 12.xxxxxx
        data.latitude_signed = myGNSS.getLatitude() / 10000000.0;
        data.longitude_signed = myGNSS.getLongitude() / 10000000.0;
        data.cog = myGNSS.getHeading() / 100000.0;                         // headVeh is deg*1e-05
        data.sog = (myGNSS.getGroundSpeed() / 1000.0) * 3600.0 / 1852.0; // gSpeed is mm/s
        data.fix = myGNSS.getFixType();
    }
    else
    {
        data.gps_unix_time = 0;
        data.latitude_signed = NAN;
        data.longitude_signed = NAN;
        data.cog = NAN;
        data.sog = NAN;
        data.fix = 0; // no fix
        data.year = 0;
        data.month = 0;
        data.day = 0;
    }
    return true;
}

GPSX::GPSX(HardwareSerial *serial, int rx, int tx) : enabled(false), last_read_time(0),
                                                     next_low_freq_time(0), stats_time(0), stats_serial(0), myGNSS(), cache_ok(false),
                                                     serial_port(serial), rx_pin(rx), tx_pin(tx)

{
}

GPSX::~GPSX()
{
}

/**
 * The 1 Hz PGNs go out with the first PVT after each 1 s tick, independently of how many PVTs were received
 * (a missed epoch does not stretch the period). The next tick is advanced by exactly one period, not reset to
 * now, so the sending delay of each burst does not accumulate; after a long gap (GPS just enabled) it resyncs.
 */
bool GPSX::isLowFrequencyDue(unsigned long micros)
{
    if (next_low_freq_time != 0 && (long)(micros - next_low_freq_time) < 0)
        return false;
    next_low_freq_time += LOW_FREQUENCY_PERIOD_USEC;
    if (next_low_freq_time == LOW_FREQUENCY_PERIOD_USEC || (long)(micros - next_low_freq_time) >= 0)
        next_low_freq_time = micros + LOW_FREQUENCY_PERIOD_USEC; // first burst or more than a period behind
    return true;
}

void GPSX::manageLowFrequency(unsigned long micros, Context &ctx)
{
    if (cache_ok && isLowFrequencyDue(micros))
    {
        // DOP is auto-reported with every epoch (setAutoDOP in enable): this reads the cached message, no poll.
        // A polled getDOP() blocked the loop waiting for the answer, losing PVT epochs (10 Hz PGNs at ~9.5 Hz).
        if (myGNSS.getDOP()) {
            data.hdop = myGNSS.getHorizontalDOP() / 100.0;
            data.vdop = myGNSS.getVerticalDOP() / 100.0;
            data.tdop = myGNSS.getTimeDOP() / 100.0;
            data.pdop = myGNSS.getPDOP() / 100.0;
        } else {
            data.hdop = NAN;
            data.vdop = NAN;
            data.tdop = NAN;
            data.pdop = NAN;
        }

        static N2KSid _sid;
        unsigned char sid = _sid.getNew();
        ctx.n2k.sendGNSSPosition(data, sid);
        ctx.n2k.sendGNNSStatus(data, sid); // GNSS DOPs (PGN 129539), declared in the transmit list
        // without a fix the position and date are NAN/0: don't broadcast a bogus variation or a 1970 clock
        if (data.isValid() && data.gps_unix_time != 0)
        {
            float variation = myDeclination.magneticDeclination(data.latitude_signed, data.longitude_signed,
                                                                data.year - 2000, data.month, data.day);
            ctx.n2k.sendMagneticVariation(variation, data.gps_unix_time / 86400);
            data.magn_deviation = variation;
        }
        else
        {
            data.magn_deviation = NAN;
        }
        if (ctx.conf.get_services().is_sog_2_stw())
        {
            ctx.n2k.sendSTW(data.sog);
        }
        if (ctx.conf.get_services().is_send_time() && data.gps_unix_time != 0)
        {
            ctx.n2k.sendSystemTime(data.gps_unix_time, sid, data.gps_unix_time_ms);
        }
#if (SEND_SATS == 1)
        if (loadSats())
        {
            ctx.n2k.sendSatellites(data, sid);
        }
#endif
    }
}

void GPSX::manageHighFrequency(unsigned long micros, Context &ctx)
{
    ctx.n2k.sendCOGSOG(data.sog, data.cog, 0xFF);
    ctx.n2k.sendPosition(data.latitude_signed, data.longitude_signed);
}

void GPSX::loop(unsigned long micros, Context &ctx)
{
    if (enabled)
    {
        if (loadPVT())
        {
            data.serial++;
            ctx.data_cache.gps = data;
            manageHighFrequency(micros, ctx);
            manageLowFrequency(micros, ctx);
        }
    }
    else if (ctx.data_cache.gps.serial != data.serial)
    {
        ctx.data_cache.gps = data;
    }
}

void GPSX::setup(Context &ctx)
{
    Log::tracex(GPS_LOG_TAG, "Setup", "Initializing GPS module");
    if (!WMM_init)
    {
        myDeclination.begin();
        WMM_init = true;
    }
}

bool GPSX::is_enabled()
{
    return enabled;
}

/**
 * Open the serial port towards the module. The module is tried at GPS_SERIAL_SPEED first and, if it does not
 * answer, at each fallback speed once. A module found at a fallback speed is reconfigured (and the setting saved
 * to its flash) to GPS_SERIAL_SPEED, then the port is reopened at that speed.
 * Blocks for as long as the module takes to (not) answer, once per speed.
 */
bool GPSX::connectSerial()
{
    const int speeds[] = {GPS_SERIAL_SPEED, GPS_SERIAL_FALLBACK_SPEEDS[0], GPS_SERIAL_FALLBACK_SPEEDS[1], GPS_SERIAL_FALLBACK_SPEEDS[2]};
    for (int speed : speeds)
    {
        Log::tracex(GPS_LOG_TAG, "Enabling", "Trying {%d} baud", speed);
        serial_port->end();
        serial_port->begin(speed, SERIAL_8N1, rx_pin, tx_pin); // RX, TX
        if (!myGNSS.begin(*serial_port))
            continue;

        if (speed == GPS_SERIAL_SPEED)
        {
            Log::tracex(GPS_LOG_TAG, "Enabling", "Connected at {%d} baud", speed);
            return true;
        }

        Log::tracex(GPS_LOG_TAG, "Enabling", "Found at {%d} baud, switching to {%d}", speed, GPS_SERIAL_SPEED);
        myGNSS.setSerialRate(GPS_SERIAL_SPEED);
#if (GPS_UBLOX_LIB != 3)
        myGNSS.saveConfiguration(); // Save the new baud rate to flash and BBR (v3 setters already write RAM+BBR)
#endif
        myGNSS.end();
        serial_port->end();
        serial_port->begin(GPS_SERIAL_SPEED, SERIAL_8N1, rx_pin, tx_pin);
        if (myGNSS.begin(*serial_port))
        {
            Log::tracex(GPS_LOG_TAG, "Enabling", "Connected at {%d} baud", GPS_SERIAL_SPEED);
            return true;
        }
        Log::tracex(GPS_LOG_TAG, "Enabling", "No answer after switching to {%d} baud", GPS_SERIAL_SPEED);
        return false; // the module is now at GPS_SERIAL_SPEED: the next enable() attempt starts there
    }
    return false;
}

// Sets one constellation on/off; returns true if the module had to be changed.
// Checking first avoids a GNSS restart (and a flash write) on every boot.
static bool set_gnss(GNSSDevice &gnss, sfe_ublox_gnss_ids_e id, bool on)
{
#if (GPS_UBLOX_LIB == 3)
    bool current = false;
    if (gnss.isGNSSenabled(id, &current) && current == on) // a failed read (VALGET NAK) falls through to the write
        return false;
#else
    if (gnss.isGNSSenabled(id) == on)
        return false;
#endif
    return gnss.enableGNSS(on, id);
}

/**
 * Constellations and platform model, for a boat in open sky on an M8N.
 * GPS + Galileo only: an M8 sustains NAVIGATION_DATA_FREQUENCY (10 Hz) with at most two major constellations, both
 * are CDMA on L1 (no inter-frequency bias) and BeiDou/GLONASS add little over the Mediterranean.
 * SBAS (EGNOS) and QZSS are augmentations, not extra constellations: left as they are.
 * DYN_MODEL_SEA assumes zero vertical velocity at sea level, which tightens position and SOG/COG.
 * With the v3 library (M10) every setter writes the RAM and BBR layers (CFG-VALSET), so no saveConfiguration():
 * the settings survive a power cycle as long as the module's backup supply (V_BCKP) is kept up, as an M10 has no
 * flash; without it the module boots on its defaults and this runs again on each enable().
 */
void GPSX::configureGNSS()
{
    bool changed = false;
    changed |= set_gnss(myGNSS, SFE_UBLOX_GNSS_ID_GPS, true);
    changed |= set_gnss(myGNSS, SFE_UBLOX_GNSS_ID_GALILEO, true);
    changed |= set_gnss(myGNSS, SFE_UBLOX_GNSS_ID_GLONASS, false);
    changed |= set_gnss(myGNSS, SFE_UBLOX_GNSS_ID_BEIDOU, false);
    if (changed)
    {
        Log::tracex(GPS_LOG_TAG, "Enabling", "Constellations changed: GPS+Galileo");
#if (GPS_UBLOX_LIB != 3)
        myGNSS.saveConfiguration(); // survive a power cycle
#endif
        delay(1000);                // the module restarts its GNSS engine after a CFG-GNSS change
    }
    myGNSS.setDynamicModel(DYN_MODEL_SEA);
}

/**
 * Logs what the module is (UBX-MON-VER), once per enable: a blocking poll of a few tens of ms, never in loop().
 * v2 only parses PROTVER: 15-23 = M8, 27-33 = M9/F9, 34+ = M10 (which needs GPS_UBLOX_LIB=3).
 */
void GPSX::logModuleInfo()
{
#if (GPS_UBLOX_LIB == 3)
    if (myGNSS.getModuleInfo())
        Log::tracex(GPS_LOG_TAG, "Enabling", "Module {%s} FW {%s %d.%02d} PROTVER {%d.%02d}",
                    myGNSS.getModuleName(), myGNSS.getFirmwareType(),
                    myGNSS.getFirmwareVersionHigh(), myGNSS.getFirmwareVersionLow(),
                    myGNSS.getProtocolVersionHigh(), myGNSS.getProtocolVersionLow());
#else
    if (myGNSS.getProtocolVersion())
        Log::tracex(GPS_LOG_TAG, "Enabling", "Module PROTVER {%d.%02d}",
                    myGNSS.getProtocolVersionHigh(), myGNSS.getProtocolVersionLow());
#endif
    else
        Log::tracex(GPS_LOG_TAG, "Enabling", "Module info not available");
}

// Sets NAVIGATION_DATA_FREQUENCY and logs what the module accepted (it may NAK or cap the rate)
void GPSX::setNavigationRate()
{
    bool ok = myGNSS.setNavigationFrequency(NAVIGATION_DATA_FREQUENCY);
    Log::tracex(GPS_LOG_TAG, "Enabling", "Nav rate set {%d} Hz ack {%d} -> meas {%d} ms nav {%d} cycles",
                NAVIGATION_DATA_FREQUENCY, ok, myGNSS.getMeasurementRate(), myGNSS.getNavigationRate());
}

void GPSX::enable(Context &ctx)
{
    if (!enabled)
    {
        if (serial_port == nullptr)
        {
            Log::tracex(GPS_LOG_TAG, "Enabling", "Type {%s}", "I2C");
            TwoWire &wire = *TwoWireProvider::get_two_wire();
            bool _enabled = myGNSS.begin(wire, 0x42, 1100U, false);
            if (_enabled)
            {
                logModuleInfo();
                configureGNSS();
                myGNSS.setI2COutput(COM_TYPE_UBX); // Set the I2C port to output UBX only (turn off NMEA noise)
                setNavigationRate();
                myGNSS.setI2CpollingWait(2);
                myGNSS.setI2CTransactionSize(128);
                myGNSS.setAutoPVT(true);
                myGNSS.setAutoDOP(true); // cached, read at 1 Hz without polling (a poll blocks the loop and loses PVT epochs)
                myGNSS.setAutoNAVSAT(false);
            }
            enabled = _enabled;
            Log::tracex(GPS_LOG_TAG, "Enable", "Success {%d}", enabled);
        }
        else
        {
            Log::tracex(GPS_LOG_TAG, "Enabling", "Type {%s}", "Serial");
            bool _enabled = connectSerial();

            if (_enabled)
            {
                logModuleInfo();
                configureGNSS();
#if (GPS_UBLOX_LIB != 3)
                myGNSS.setUART2Output(COM_TYPE_UBX); // Set the port to output UBX only (turn off NMEA noise)
#endif
                myGNSS.setUART1Output(COM_TYPE_UBX); // Set the port to output UBX only (turn off NMEA noise); an M10 has no UART2
                setNavigationRate();
                myGNSS.setAutoPVT(true);
                myGNSS.setAutoDOP(true);     // cached, read at 1 Hz without polling (a poll blocks the loop and loses PVT epochs)
                myGNSS.setAutoNAVSAT(false); // no point in doing this automatically, since we only read NAVSAT at low frequency, we can read them on demand on the loop when needed
            }
            enabled = _enabled;
            Log::tracex(GPS_LOG_TAG, "Enable", "Success {%d}", enabled);
        }
    }
}

void GPSX::disable(Context &ctx)
{
    if (enabled)
    {
        enabled = false;
        reset_gps_data(data);
        myGNSS.end();
        Log::tracex(GPS_LOG_TAG, "Disable", "Success {%d}", !enabled);
    }
}

void GPSX::dumpStats()
{
    if (enabled)
    {
        unsigned long now = micros();
        if (stats_time != 0 && now != stats_time)
        {
            Log::tracex(GPS_LOG_TAG, "Stats", "PVT rate {%.2f} Hz", (uint16_t)(data.serial - stats_serial) * 1000000.0 / (now - stats_time));
        }
        stats_time = now;
        stats_serial = data.serial;
        Log::tracex(GPS_LOG_TAG, "Stats", "UTC {%s} Pos {%.4f %.4f} SOG {%.2f} COG {%.2f} Sats {%d/%d} hDOP {%.2f} pDOP {%.2f} Fix {%d}",
                    time_to_ISO(data.gps_unix_time, data.gps_unix_time_ms),
                    data.latitude_signed, data.longitude_signed, data.sog, data.cog,
                    data.nSat, data.nSat, data.hdop, data.pdop, data.fix);
    }
}

#endif
