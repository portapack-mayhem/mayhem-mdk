#pragma once

#include "standalone_application.hpp"
#include "pp_commands.hpp"
#include "ui/ui_widget.hpp"
#include "ui/theme.hpp"
#include "ui/ui_geomap.hpp"
#include "ui/ui_helper.hpp"
#include "ui/ui_navigation.hpp"
#include "standaloneviewmirror.hpp"
#include "file.hpp"
#include <cmath>
#include <cstdint>
#include <string.h>

namespace ui {

// Lightweight float parser to avoid pulling stdio/strtof into RAM.
static float parse_float_mini(const char* s) {
    int val = 0, sign = 1;
    if (*s == '-') {
        sign = -1;
        s++;
    }
    while (*s >= '0' && *s <= '9') {
        val = val * 10 + (*s - '0');
        s++;
    }
    int div = 1;
    if (*s == '.') {
        s++;
        int frac_len = 0;
        while (*s >= '0' && *s <= '9' && frac_len < 5) {
            val = val * 10 + (*s - '0');
            div *= 10;
            s++;
            frac_len++;
        }
    }
    return (float)(val * sign) / (float)div;
}

static char* append_str_mini(char* dst, const char* end, const char* src) {
    while (*src && dst < end) {
        *dst++ = *src++;
    }
    return dst;
}

static char* append_uint_mini(char* dst, const char* end, uint32_t v) {
    if (dst >= end) return dst;
    if (v == 0) {
        *dst++ = '0';
        return dst;
    }
    char tmp[10];
    int n = 0;
    while (v > 0 && n < 10) {
        tmp[n++] = static_cast<char>('0' + (v % 10));
        v /= 10;
    }
    while (n > 0 && dst < end) {
        *dst++ = tmp[--n];
    }
    return dst;
}

class MapAppView : public ui::GeoMapView {
   public:
    MapAppView(ui::NavigationView& nav)
        : ui::GeoMapView(
              nav,
              "",
              0,
              ui::GeoPos::alt_unit::METERS,
              ui::GeoPos::spd_unit::KMPH,
              48.0f,
              19.0f,
              INVALID_ANGLE,
              nullptr) {
        // Reserve bottom row for status bar so map repainting never overlaps it.
        set_map_rect({0, GEOMAP_BANNER_HEIGHT, UI_POS_MAXWIDTH, UI_POS_MAXHEIGHT - 32 - GEOMAP_BANNER_HEIGHT});
        set_hide_center_marker(true);
        set_my_pos_tag("ME");

        add_child(&text_status);
        load_poi_markers();
        update_status_bar();
    }

    void on_framesync() override {
        if (++frame_cnt_ < GPS_POLL_FRAMES) {
            return;
        }
        frame_cnt_ = 0;
        poll_gps();
    }

   private:
    static constexpr uint8_t GPS_POLL_FRAMES = 60;  // ~1 Hz at 60 Hz framesync

    enum class GpsState : uint8_t {
        NO_MODULE = 0,
        NO_FIX,
        FIX_OK
    };

    enum class PoiState : uint8_t {
        NO_FILE = 0,
        READ_ERR,
        LOADED
    };

    // Bottom status bar (16 px above bottom of screen; GeoMapView starts at y=16).
    ui::Text text_status{{0,
                          UI_POS_Y_BOTTOM(2),
                          UI_POS_MAXWIDTH,
                          UI_POS_HEIGHT(1)}};

    uint8_t frame_cnt_{54};  // Trigger first GPS check shortly after startup
    uint8_t retry_cnt_{0};
    bool has_gps_{false};
    bool has_orientation_{false};
    bool got_first_fix_{false};
    uint16_t my_angle_{INVALID_ANGLE};
    uint8_t sats_in_use_{0};
    uint8_t sats_in_view_{0};
    int loaded_pois_{0};
    GpsState gps_state_{GpsState::NO_MODULE};
    PoiState poi_state_{PoiState::NO_FILE};

    void update_status_bar() {
        char buf[36];
        char* p = buf;
        char* const end = buf + sizeof(buf) - 1;

        if (poi_state_ == PoiState::NO_FILE) {
            p = append_str_mini(p, end, "NO POI");
        } else if (poi_state_ == PoiState::READ_ERR) {
            p = append_str_mini(p, end, "POI ERR");
        } else {
            p = append_str_mini(p, end, "POI:");
            p = append_uint_mini(p, end, static_cast<uint32_t>(loaded_pois_));
        }

        p = append_str_mini(p, end, "  ");

        if (gps_state_ == GpsState::FIX_OK) {
            if (sats_in_use_ > 0) {
                p = append_str_mini(p, end, "GPS:");
                p = append_uint_mini(p, end, sats_in_use_);
                p = append_str_mini(p, end, "sat");
            } else {
                p = append_str_mini(p, end, "GPS:FIX");
            }
        } else if (gps_state_ == GpsState::NO_FIX) {
            p = append_str_mini(p, end, "GPS:WAIT ");
            p = append_uint_mini(p, end, sats_in_use_);
            p = append_str_mini(p, end, "/");
            p = append_uint_mini(p, end, sats_in_view_);
        } else {
            p = append_str_mini(p, end, "GPS:N/A");
        }

        *p = '\0';
        text_status.set(buf);
    }

    void poll_gps() {
        if (!_api || !_api->i2c_read) {
            return;
        }

        // Discover ESP32 external module features lazily (retry every ~3s if absent).
        if (!has_gps_) {
            if (retry_cnt_ > 0) {
                --retry_cnt_;
                return;
            }
            Command cmd = Command::COMMAND_GETFEATURE_MASK;
            uint64_t mask = 0;
            if (!_api->i2c_read(reinterpret_cast<uint8_t*>(&cmd), sizeof(cmd),
                                reinterpret_cast<uint8_t*>(&mask), sizeof(mask)) ||
                mask == UINT64_MAX) {
                retry_cnt_ = 2;
                if (gps_state_ != GpsState::NO_MODULE) {
                    gps_state_ = GpsState::NO_MODULE;
                    update_status_bar();
                }
                return;
            }

            has_gps_ = (mask & static_cast<uint64_t>(SupportedFeatures::FEAT_GPS)) != 0;
            has_orientation_ = (mask & static_cast<uint64_t>(SupportedFeatures::FEAT_ORIENTATION)) != 0;
            if (!has_gps_) {
                retry_cnt_ = 2;
                if (gps_state_ != GpsState::NO_MODULE) {
                    gps_state_ = GpsState::NO_MODULE;
                    update_status_bar();
                }
                return;
            }
        }

        // Optionally poll compass orientation from ESP32 if supported.
        if (has_orientation_) {
            Command cmd_ori = Command::COMMAND_GETFEAT_DATA_ORIENTATION;
            orientation_t ori{};
            if (_api->i2c_read(reinterpret_cast<uint8_t*>(&cmd_ori), sizeof(cmd_ori),
                               reinterpret_cast<uint8_t*>(&ori), sizeof(ori))) {
                if (!std::isnan(ori.angle) && ori.angle >= 0.0f && ori.angle < 360.0f) {
                    my_angle_ = static_cast<uint16_t>(ori.angle);
                    update_my_orientation(my_angle_, true);
                }
            }
        }

        // Poll GPS coordinates from ESP32 over I2C.
        Command cmd_gps = Command::COMMAND_GETFEAT_DATA_GPS;
        ppgpssmall_t gps{};
        if (!_api->i2c_read(reinterpret_cast<uint8_t*>(&cmd_gps), sizeof(cmd_gps),
                            reinterpret_cast<uint8_t*>(&gps), sizeof(gps))) {
            has_gps_ = false;
            has_orientation_ = false;
            retry_cnt_ = 2;
            gps_state_ = GpsState::NO_MODULE;
            update_status_bar();
            return;
        }

        sats_in_use_ = gps.sats_in_use;
        sats_in_view_ = gps.sats_in_view;

        const bool has_fix =
            GeoMap::is_valid_lat_lon(gps.latitude, gps.longitude) &&
            !(gps.latitude == 0.0f && gps.longitude == 0.0f);

        if (has_fix) {
            const int32_t alt_m = std::isnan(gps.altitude) ? 0 : static_cast<int32_t>(gps.altitude);
            const int32_t spd_kmh = (!std::isnan(gps.speed) && gps.speed >= 0.0f && gps.speed < 1000.0f)
                                        ? static_cast<int32_t>(gps.speed * 3.6f + 0.5f)
                                        : 0;

            update_my_position(gps.latitude, gps.longitude, alt_m);
            update_position(gps.latitude, gps.longitude, my_angle_, alt_m, spd_kmh);

            // On first GPS fix, reload POIs relative to the new map center (needed for BIN map bounds).
            if (!got_first_fix_) {
                got_first_fix_ = true;
                load_poi_markers();
            }

            gps_state_ = GpsState::FIX_OK;
        } else {
            gps_state_ = GpsState::NO_FIX;
        }

        update_status_bar();
    }

    void load_poi_markers() {
        clear_markers();
        loaded_pois_ = 0;

        File f;
        if (f.open(u"SETTINGS/poi.txt")) {
            poi_state_ = PoiState::NO_FILE;
            return;
        }

        char buf[512];
        auto res = f.read(buf, sizeof(buf) - 1);
        if (!res.is_ok()) {
            poi_state_ = PoiState::READ_ERR;
            return;
        }

        int len = res.value();
        buf[len] = '\0';

        char* p = buf;
            while (*p && loaded_pois_ < 30) {
                char* line_end = strchr(p, '\n');
                if (line_end)
                    *line_end = '\0';
                else if (strchr(p, '\r'))
                    *strchr(p, '\r') = '\0';

                char* p1 = strchr(p, ':');
                if (p1) {
                    *p1 = '\0';
                    char* p2 = strchr(p1 + 1, ':');
                    if (p2) {
                        *p2 = '\0';
                        GeoMarker m;
                        m.tag = std::string(p);
                        m.lat = parse_float_mini(p1 + 1);
                        m.lon = parse_float_mini(p2 + 1);
                        m.angle = INVALID_ANGLE;
                        m.color = ui::Color::red();
                        store_marker(m);
                        loaded_pois_++;
                    }
                }
                if (!line_end) break;
                p = line_end + 1;
            }

            poi_state_ = PoiState::LOADED;
        }
    };

}  // namespace ui