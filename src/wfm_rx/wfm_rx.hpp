// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "standalone_application.hpp"
#include "standaloneviewmirror.hpp"
#include "ui/portapack.hpp"
#include "ui/audio.hpp"
#include "ui/baseband_api.hpp"
#include "ui/ui_receiver.hpp"
#include "ui/ui_freq_field.hpp"
#include "ui/ui_navigation.hpp"
#include "ui/ui_helper.hpp"
#include "wfm_rx_ipc.hpp"

#include <cstdint>

namespace ui {

class WfmRxView : public View {
   public:
    explicit WfmRxView(NavigationView& nav);
    ~WfmRxView() override;

    WfmRxView(const WfmRxView&) = delete;
    WfmRxView& operator=(const WfmRxView&) = delete;

    void focus() override;
    void on_baseband_event() override;

   private:
    static constexpr const char* kBasebandPath = "/APPS/wfm_rx.ppbb";
    static constexpr rf::Frequency kDefaultFrequencyHz = 103'300'000LL;  // 103.3 MHz
    static constexpr uint32_t kDefaultBandwidthHz = 1'750'000U;

    // Shared M0 <-> M4 IPC struct (lives in standalone app .bss, outside M4 RAM).
    static WfmRxIPC ipc_;

    NavigationView& nav_;
    bool audio_muted_{false};
    uint8_t bw_index_{0};
    bool stereo_en_{true};

    void push_baseband_config();
    void update_station_banner();
    void update_telemetry_ui();

    // Row 0: Native Mayhem receiver top bar (all pre-bound to portapack::receiver_model)
    RxFrequencyField field_frequency{{0, 0}, nav_};
    Labels top_labels{
        {{11 * 8, 0}, "A", Color::light_grey()},
        {{14 * 8, 0}, "L", Color::light_grey()},
        {{18 * 8, 0}, "V", Color::light_grey()},
        {{22 * 8, 0}, "Vol", Color::light_grey()},
    };
    RFAmpField field_rf_amp{{12 * 8, 0}};
    LNAGainField field_lna{{15 * 8, 0}};
    VGAGainField field_vga{{19 * 8, 0}};
    AudioVolumeField field_volume{{26 * 8, 0}};

    // Row 1: Step, WFM Bandwidth, Stereo/Mono mode
    Labels opt_labels{
        {{0 * 8, 22}, "Step", Color::light_grey()},
        {{10 * 8, 22}, "BW", Color::light_grey()},
        {{18 * 8, 22}, "Mode", Color::light_grey()},
    };
    OptionsField field_step{
        {5 * 8, 22},
        4,
        {{"10k", 10'000},
         {"50k", 50'000},
         {"100k", 100'000},
         {"200k", 200'000},
         {"1M", 1'000'000}}};
    OptionsField field_bw{
        {13 * 8, 22},
        4,
        {{"200k", 0},
         {"180k", 1},
         {"80k", 2}}};
    OptionsField field_stereo{
        {23 * 8, 22},
        6,
        {{"Stereo", 1},
         {"Mono", 0}}};

    // Row 2: Tuned frequency & stereo lock indicator
    Text text_banner{{8, 48, 19 * 8, 16}, "WFM 103.3000 MHz"};
    Text text_stereo_state{{21 * 8, 48, 8 * 8, 16}, "MONO"};

    // Row 3 & 4: Signal & Audio level bars
    Text label_rf{{8, 74, 10 * 8, 16}, "Signal"};
    LevelBar bar_rf{{8, 92, 224, 12}, Color::green()};

    Text label_audio{{8, 112, 10 * 8, 16}, "Audio"};
    LevelBar bar_audio{{8, 130, 224, 12}, Color::cyan()};

    // Row 5: Quick tuning & mute controls
    Button btn_step_down{{8, 156, 52, 28}, "-0.1"};
    Button btn_default_freq{{66, 156, 60, 28}, "103.3"};
    Button btn_step_up{{132, 156, 52, 28}, "+0.1"};
    Button btn_mute{{190, 156, 42, 28}, "Mute"};

    // Row 6: Baseband status & live M4 IPC telemetry
    Text text_bb_status{{8, 200, 224, 16}, "BB: loading..."};
    Text text_telemetry{{8, 220, 224, 16}, "Blk:0  St:0%"};
    Text text_hint{{8, 250, 224, 16}, "SEL on freq: digit edit"};
};

}  // namespace ui
