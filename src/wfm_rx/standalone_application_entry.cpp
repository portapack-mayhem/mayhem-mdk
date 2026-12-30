// SPDX-License-Identifier: GPL-2.0-or-later
#include "standalone_application.hpp"

extern "C" {
__attribute__((section(".standalone_application_information"), used))
standalone_application_information_t _standalone_application_information = {
    /*.header_version = */ CURRENT_STANDALONE_APPLICATION_API_VERSION,

    /*.app_name = */ "WFM Standalone",
    /*.bitmap_data = */ {
        0x00, 0x00, 0x00, 0x00, 0x08, 0x10, 0x04, 0x20,
        0x22, 0x44, 0x12, 0x48, 0x92, 0x49, 0x92, 0x49,
        0x12, 0x48, 0x22, 0x44, 0x84, 0x21, 0x88, 0x11,
        0x80, 0x01, 0xC0, 0x03, 0xE0, 0x07, 0x00, 0x00,
    },
    /*.icon_color = 16 bit: 5R 6G 5B*/ 0x07E0,
    /*.menu_location = */ app_location_t::RX,

    /*.initialize = */ initialize,
    /*.on_event = */ on_event,
    /*.shutdown = */ shutdown,
    /*.PaintViewMirror = */ PaintViewMirror,
    /*.OnTouchEvent = */ OnTouchEvent,
    /*.OnFocus = */ OnFocus,
    /*.OnKeyEvent = */ OnKeyEvent,
    /*.OnEncoder = */ OnEncoder,
    /*.OnKeyboad = */ OnKeyboad,
};
}
