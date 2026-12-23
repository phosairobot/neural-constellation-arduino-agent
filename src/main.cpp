#include <Arduino.h>
#include "DisplayDriver.h"
#include "RenderEngine.h"

namespace {
DisplayDriver displayDriver;
RenderEngine* renderer = nullptr;
}

void setup() {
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
  if (renderer != nullptr) renderer->update(millis());
}
