/*
This file contains the used command addresses. You should not reuse them.
You can define your own here, or in another file too. This is just a common container, to help them find in one place.
*/

#pragma once

#include <cstdint>

enum class Command : uint16_t {
    // Standard PortaPack external module (ESP32) I2C commands (0x0000..0x000C)
    COMMAND_NONE = 0,
    COMMAND_INFO = 1,
    COMMAND_APP_INFO = 2,
    COMMAND_APP_TRANSFER = 3,
    COMMAND_GETFEATURE_MASK = 4,
    COMMAND_GETFEAT_DATA_GPS = 5,
    COMMAND_GETFEAT_DATA_ORIENTATION = 6,
    COMMAND_GETFEAT_DATA_ENVIRONMENT = 7,
    COMMAND_GETFEAT_DATA_LIGHT = 8,
    COMMAND_SHELL_PPTOMOD_DATA = 9,
    COMMAND_SHELL_MODTOPP_DATA_SIZE = 10,
    COMMAND_SHELL_MODTOPP_DATA = 11,
    COMMAND_POWER_OFF = 12,

    // Sat track app
    PPCMD_SATTRACK_DATA = 0xa000,
    PPCMD_SATTRACK_SETSAT = 0xa001,
    PPCMD_SATTRACK_SETMGPS = 0xa002,
    // IR send / receive app
    PPCMD_IRTX_SENDIR = 0xa003,
    PPCMD_IRTX_GETLASTRCVIR = 0xa004,
    // Wifi settings app
    PPCMD_WIFI_SET_STA = 0xa005,
    PPCMD_WIFI_SET_AP = 0xa006,
    PPCMD_WIFI_GET_CONFIG = 0xa007,
    PPCMD_WIFI_STARTSCAN = 0xa008,
    PPCMD_WIFI_STOPSCAN = 0xa009,
    PPCMD_WIFI_GETSCANRESULT = 0xa00a,
    // ESP manager app
    PPCMD_AIRPLANE_MODE = 0xa00b,
    // esp apps app
    PPCMD_APPMGR_APPMGR = 0xa00c,
    PPCMD_APPMGR_APPCMD = 0xa00d,
    // evil portal - dedicated portal AP (separate from the management AP)
    PPCMD_EVILPORTAL_SET_AP = 0xa00e,
    PPCMD_EVILPORTAL_GET_AP = 0xa00f,
    // evil portal - list fetch (index sent as uint16, one entry returned per read)
    PPCMD_EVILPORTAL_GET_CLIENT = 0xa010,
    PPCMD_EVILPORTAL_GET_CAPTURE = 0xa011,
    // evil portal - custom HTML upload ([uint16 offset][bytes]; 0=reset, 0xFFFF=commit)
    PPCMD_EVILPORTAL_SET_HTML = 0xa012,
    // evil portal - readback diagnostic ([uint16 len][uint8 useCustom][uint8 firstByte])
    PPCMD_EVILPORTAL_GET_HTMLLEN = 0xa013,
    // wifi analyzer - GET_ENTRY sends uint16 index / returns one wifi_ap_entry_t; RESCAN forces a scan
    PPCMD_WIFIANALYZER_GET_ENTRY = 0xa020,
    PPCMD_WIFIANALYZER_RESCAN = 0xa021,
    // wifi analyzer - enable/disable auto rescan (payload byte: 1=on, 0=off)
    PPCMD_WIFIANALYZER_SET_AUTO = 0xa022,
    // probe sniffer - GET_ENTRY (uint16 index -> probe_entry_t), SET_AUTO (1=capture,0=pause), CLEAR
    PPCMD_PROBESNIFFER_GET_ENTRY = 0xa030,
    PPCMD_PROBESNIFFER_SET_AUTO = 0xa031,
    PPCMD_PROBESNIFFER_CLEAR = 0xa032,
    // pmkid capture - GET_ENTRY (uint16 index -> pmkid_entry_t), SET_AUTO (1=capture,0=pause), CLEAR
    PPCMD_PMKID_GET_ENTRY = 0xa040,
    PPCMD_PMKID_SET_AUTO = 0xa041,
    PPCMD_PMKID_CLEAR = 0xa042,
    // pmkid capture - lock to a channel (payload byte: 0=hop all, 1-13=stay)
    PPCMD_PMKID_SET_CHANNEL = 0xa043,
    // pmkid capture - fetch hashcat line text in chunks
    PPCMD_PMKID_GET_LINELEN = 0xa044,
    PPCMD_PMKID_SET_LINEPOS = 0xa045,
    PPCMD_PMKID_GET_LINECHUNK = 0xa046,
    // pmkid capture - send a deauth burst on the current channel (force reconnect)
    PPCMD_PMKID_DEAUTH = 0xa047,
    // standalone deauth tool
    PPCMD_DEAUTH_GET_ENTRY = 0xa050,
    PPCMD_DEAUTH_RESCAN = 0xa051,
    PPCMD_DEAUTH_SET_TARGET = 0xa052,
    PPCMD_DEAUTH_SET_ATTACK = 0xa053,
    // BLE scanner
    PPCMD_BLESCAN_GET_ENTRY = 0xa060,
    PPCMD_BLESCAN_SET_AUTO = 0xa061,
    PPCMD_BLESCAN_CLEAR = 0xa062,
    // BLE spam
    PPCMD_BLESPAM_SET_MODE = 0xa070,
    PPCMD_BLESPAM_SET_ACTIVE = 0xa071,
    PPCMD_BLESPAM_ADD = 0xa072,
    PPCMD_BLESPAM_COMMIT = 0xa073,
    PPCMD_BLESPAM_CLEAR_CUSTOM = 0xa074,
    // drone detector
    PPCMD_DRONE_GET_ENTRY = 0xa080,
    PPCMD_DRONE_CLEAR = 0xa081
};

// ============================================================================
// Standard PortaPack External Module (I2C) feature flags and data formats
// These are the commonly used structures shared between the PortaPack host,
// standalone apps, and external modules (e.g. ESP32) over I2C.
// ============================================================================

enum class SupportedFeatures : uint64_t {
    FEAT_NONE = 0,
    FEAT_EXT_APP = 1ULL << 0,      // supplies standalone app(s)
    FEAT_UART = 1ULL << 1,         // supplies UART communication
    FEAT_GPS = 1ULL << 2,          // provides GPS data (COMMAND_GETFEAT_DATA_GPS)
    FEAT_ORIENTATION = 1ULL << 3,  // provides orientation data (COMMAND_GETFEAT_DATA_ORIENTATION)
    FEAT_ENVIRONMENT = 1ULL << 4,  // provides environment data (COMMAND_GETFEAT_DATA_ENVIRONMENT)
    FEAT_LIGHT = 1ULL << 5,        // provides light level in lux (COMMAND_GETFEAT_DATA_LIGHT -> uint16_t)
    FEAT_DISPLAY = 1ULL << 6,      // external display output
    FEAT_SHELL = 1ULL << 7,        // shell commands over I2C
};

typedef struct {
    uint8_t hour;      // UTC hour
    uint8_t minute;    // UTC minute
    uint8_t second;    // UTC second
    uint16_t thousand; // milliseconds
} ppgps_time_t;

typedef struct {
    uint8_t day;    // day (1..31)
    uint8_t month;  // month (1..12)
    uint16_t year;  // year (e.g. offset from 2000)
} ppgps_date_t;

typedef struct {
    float latitude;       // latitude in degrees
    float longitude;      // longitude in degrees
    float altitude;       // altitude in meters
    uint8_t sats_in_use;  // satellites in use
    uint8_t sats_in_view; // satellites in view
    float speed;          // ground speed in m/s
    ppgps_date_t date;    // fix date
    ppgps_time_t tim;     // fix time in UTC
} ppgpssmall_t;

typedef struct {
    float angle;  // heading in degrees [0..360), >= 360 if invalid
    float tilt;   // tilt in degrees, >= 360 if invalid
} orientation_t;

typedef struct {
    float temperature;
    float humidity;
    float pressure;
} environment_t;

typedef struct {
    uint32_t api_version;
    uint32_t module_version;
    char module_name[20];
    uint32_t application_count;
} device_info;