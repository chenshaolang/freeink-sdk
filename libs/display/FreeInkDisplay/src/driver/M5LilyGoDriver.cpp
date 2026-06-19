#include "M5LilyGoDriver.h"

#include <BoardConfig.h>  // for FREEINK_DRIVER_M5_LILYGO

#if FREEINK_DRIVER_M5_LILYGO
#include <M5Unified.h>
#include <Wire.h>
#include <driver/gpio.h>
#endif

namespace freeink {

PanelGeometry M5LilyGoDriver::geometry() const {
  const uint16_t w = BoardConfig::ACTIVE.displayWidth;
  const uint16_t h = BoardConfig::ACTIVE.displayHeight;
  const uint16_t wb = (w + 7) / 8;
  return {w, h, wb, static_cast<uint32_t>(wb) * h};
}

void M5LilyGoDriver::begin(EpdBus& bus) {
  (void)bus;
#if FREEINK_DRIVER_M5_LILYGO
  Serial.println("[M5LilyGoDriver] begin()");

  // Release GPIO4 hold from deep sleep (CKH)
  gpio_hold_dis(GPIO_NUM_4);

  // Keep EPD PMIC out of power-off/reset (matching known-good smoke-test path)
  pinMode(44, OUTPUT);
  digitalWrite(44, LOW);

  // Initialise the I2C bus for the PCA9555 expander (SDA=39, SCL=40)
  Wire1.begin(39, 40);
  Wire1.setClock(400000);
  delay(10);

  // PCA9555 register init (same sequence as the smoke-test env)
  auto wr = [](uint8_t reg, uint8_t val) {
    Wire1.beginTransmission(0x20);
    Wire1.write(reg);
    Wire1.write(val);
    Wire1.endTransmission();
  };
  wr(7, 0xC0);   // Port 1 config: P16+P17 input, rest output
  wr(4, 0x00);   // Port 0 polarity: no invert
  wr(5, 0x00);   // Port 1 polarity: no invert
  wr(6, 0x00);   // Port 0 config: all output
  wr(2, 0xFF);   // Port 0 output: all HIGH (EPD board power)
  wr(3, 0x09);   // Port 1 output: OE + PWRUP
  delay(100);

  // M5Unified begin (known-good path from smoke test)
  auto cfg = M5.config();
  cfg.clear_display = true;
  cfg.internal_spk  = false;
  cfg.internal_mic  = false;
  cfg.internal_imu  = false;
  M5.begin(cfg);

  M5.Display.setEpdMode(epd_mode_t::epd_fast);
  M5.Display.setAutoDisplay(false);

  const PanelGeometry g = geometry();
  Serial.printf("[M5LilyGoDriver] geometry: %dx%d wb=%d buf=%u\n",
                g.width, g.height, g.widthBytes, g.bufferSize);
#else
  (void)bus;
#endif
}

void M5LilyGoDriver::display(EpdBus& bus, const uint8_t* fb, const uint8_t* prev,
                              RefreshMode mode, bool turnOff) {
  (void)bus;
  (void)prev;
#if FREEINK_DRIVER_M5_LILYGO
  const PanelGeometry g = geometry();

  // Blit the 1bpp framebuffer (bit set = white) onto M5.Display.
  // Avoid per-pixel drawPixel() calls: convert one scanline to RGB565 and push it
  // in one call. This keeps the FreeInk 1bpp framebuffer while matching M5GFX's
  // bulk image path much more closely.
  static uint16_t line[960];
  M5.Display.startWrite();
  for (uint16_t y = 0; y < g.height; ++y) {
    const uint8_t* row = fb + static_cast<uint32_t>(y) * g.widthBytes;
    for (uint16_t x = 0; x < g.width; ++x) {
      const bool white = (row[x >> 3] >> (7 - (x & 7))) & 0x01;
      line[x] = white ? TFT_WHITE : TFT_BLACK;
    }
    M5.Display.pushImage(0, y, g.width, 1, line);
  }
  M5.Display.endWrite();

  // Set waveform quality based on refresh mode
  M5.Display.setEpdMode(mode == RefreshMode::Full ? epd_mode_t::epd_quality
                                                   : epd_mode_t::epd_fast);
  M5.Display.display();

  Serial.printf("[M5LilyGoDriver] display() %s turnOff=%d\n",
                mode == RefreshMode::Full ? "FULL" : "FAST", turnOff);

  if (turnOff) {
    M5.Display.sleep();
  }
#else
  (void)fb;
  (void)mode;
  (void)turnOff;
#endif
}

void M5LilyGoDriver::deepSleep(EpdBus& bus) {
  (void)bus;
#if FREEINK_DRIVER_M5_LILYGO
  M5.Display.sleep();
#endif
}

PanelDriver& m5LilyGoDriver() {
  static M5LilyGoDriver instance;
  return instance;
}

}  // namespace freeink
