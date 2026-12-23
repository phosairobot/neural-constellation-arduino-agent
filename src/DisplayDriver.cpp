#include "DisplayDriver.h"

#include <Arduino.h>
#include "BoardDisplayConfig.h"

DisplayDriver::Device::Device() {
  {
    auto cfg = bus_.config();
    cfg.spi_host = SPI2_HOST;
    cfg.spi_mode = board_display::kSpiMode;
    cfg.freq_write = board_display::kWriteFrequency;
    cfg.freq_read = board_display::kReadFrequency;
    cfg.spi_3wire = false;
    cfg.use_lock = true;
    cfg.dma_channel = SPI_DMA_CH_AUTO;
    cfg.pin_sclk = board_display::kSclk;
    cfg.pin_mosi = board_display::kMosi;
    cfg.pin_miso = board_display::kMiso;
    cfg.pin_dc = board_display::kDataCommand;
    bus_.config(cfg);
    panel_.setBus(&bus_);
  }
  {
    auto cfg = panel_.config();
    cfg.pin_cs = board_display::kChipSelect;
    cfg.pin_rst = board_display::kReset;
    cfg.pin_busy = board_display::kBusy;
    cfg.panel_width = board_display::kPanelWidth;
    cfg.panel_height = board_display::kPanelHeight;
    cfg.offset_x = 0;
    cfg.offset_y = 0;
    cfg.offset_rotation = board_display::kRotationOffset;
    cfg.readable = false;
    cfg.invert = false;
    cfg.rgb_order = false;
    cfg.dlen_16bit = false;
    cfg.bus_shared = false;
    panel_.config(cfg);
  }
  setPanel(&panel_);
}

bool DisplayDriver::begin() {
  device_.init();
  device_.setColorDepth(16);
  device_.setRotation(1);
  return geometryValid();
}

bool DisplayDriver::geometryValid() const {
  return device_.width() == 320 && device_.height() == 240;
}
