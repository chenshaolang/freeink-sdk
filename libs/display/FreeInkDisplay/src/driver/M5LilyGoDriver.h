#pragma once

// LilyGo T5 S3 — M5Unified/M5GFX display backend.
//
// Wraps M5.begin() / M5.Display for the LilyGo T5 S3 4.7" (ED047TC1, 960x540).
// The PCA9555 IO expander and EPD power rails are brought up before M5.begin(),
// matching the known-good smoke-test path. Geometry comes from BoardConfig::ACTIVE.
//
// Selection: linked when FREEINK_DRIVER_M5_LILYGO=1 (derived from
// FREEINK_DEVICE_LILYGO in BoardConfig.h).

#include "PanelDriver.h"

namespace freeink {

class M5LilyGoDriver : public PanelDriver {
 public:
  uint32_t spiHz() const override { return 0; }  // M5GFX owns the bus
  BusyPolarity busyPolarity() const override { return BusyPolarity::ActiveLow; }
  bool usesExternalBus() const override { return true; }
  PanelGeometry geometry() const override;

  void begin(EpdBus& bus) override;
  void deepSleep(EpdBus& bus) override;
  void display(EpdBus& bus, const uint8_t* fb, const uint8_t* prev, RefreshMode mode, bool turnOff) override;
};

PanelDriver& m5LilyGoDriver();

}  // namespace freeink
