# WFM Standalone (`wfm_rx`)

Self-contained Standalone API v5 Wideband FM receiver example for `mayhem-mdk` using the Mayhem-compatible drop-in wrappers (`portapack.hpp`, `audio.hpp`, `baseband_api.hpp`, `ui_receiver.hpp`, `ui_freq_field.hpp`), `NavigationView` / `StandaloneViewMirror`, and the bundled Cortex-M4 baseband SDK (`common/baseband/`).

## Build

Builds both `wfm_rx.ppmp` (Cortex-M0 UI) and `wfm_rx.ppbb` (Cortex-M4 baseband) with zero external repo dependencies:

```sh
# Native:
cmake -DCMAKE_TOOLCHAIN_FILE=../common/config/arm-none-eabi-toolchain.cmake -B build -S .
make -C build -j

# Or via Docker:
./build.sh
```

## Install

Copy both files to `/APPS/` on the SD card:
- `/APPS/wfm_rx.ppmp`
- `/APPS/wfm_rx.ppbb`
