#pragma once

// Owner-verified LCD wiring for the current Arduino Nano ESP32 project.
// Keep unconfirmed peripherals (including the LED ring) out of this map.
namespace board_display {
constexpr int kSclk = 48;
constexpr int kMosi = 38;
constexpr int kMiso = -1;
constexpr int kDataCommand = 17;
constexpr int kChipSelect = 21;
constexpr int kReset = 18;
constexpr int kBusy = -1;
constexpr int kBacklight = -1;  // No GPIO is connected/configured.

constexpr int kPanelWidth = 240;
constexpr int kPanelHeight = 320;
constexpr int kRotationOffset = 0;
constexpr unsigned long kWriteFrequency = 40000000;
constexpr unsigned long kReadFrequency = 16000000;
constexpr int kSpiMode = 0;
}
