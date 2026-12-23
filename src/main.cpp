#include <Arduino.h>
#include "DisplayDriver.h"
#include "RenderEngine.h"
#include "EventSourceConfig.h"

namespace {
DisplayDriver displayDriver;
RenderEngine* renderer = nullptr;
}

void setup() {
#if !NC_DISPLAY_TEST_MODE && NC_EVENT_SOURCE_MODE == 1
  Serial.begin(115200); // CDC startup is asynchronous; never wait for a host.
  Serial.setDebugOutput(false); // The CDC byte stream is reserved for JSON Lines input.
#endif
  const bool geometryOk = displayDriver.begin();
  auto& display = displayDriver.display();
  if (!geometryOk) {
    display.fillScreen(0x0000);
    display.setTextColor(0xFFFF, 0x0000);
    display.setTextDatum(middle_center);
    display.drawString("DISPLAY GEOMETRY ERROR", display.width() / 2, display.height() / 2);
    display.setTextDatum(top_left);
    return;
  }
  display.fillScreen(0x0000);
  static RenderEngine renderEngine(display);
  renderer = &renderEngine;
  renderer->begin(millis());
}

void loop() {
  if (renderer == nullptr) return;
#if !NC_DISPLAY_TEST_MODE && NC_EVENT_SOURCE_MODE == 1
  uint8_t bytes = SerialProtocol::kMaximumBytesPerLoop;
  while (bytes && Serial.available() > 0) {
    const int value = Serial.read();
    if (value < 0) break;
    renderer->feedSerialByte(static_cast<uint8_t>(value));
    --bytes;
  }
#endif
  renderer->update(millis());
}
