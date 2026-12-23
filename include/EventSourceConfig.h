#pragma once

#include <stdint.h>

#ifndef NC_EVENT_SOURCE_MODE
#define NC_EVENT_SOURCE_MODE 0
#endif

#if NC_EVENT_SOURCE_MODE != 0 && NC_EVENT_SOURCE_MODE != 1
#error NC_EVENT_SOURCE_MODE must be 0 (DEMO) or 1 (SERIAL)
#endif

namespace event_source_config {
enum class Mode : uint8_t { DEMO = 0, USB_SERIAL = 1 };
constexpr Mode kMode = static_cast<Mode>(NC_EVENT_SOURCE_MODE);
}
