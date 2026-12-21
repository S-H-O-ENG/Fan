#ifndef PS4_FAN_CONTROL_HARDWARE_MOCK_FAN_BACKEND_HPP
#define PS4_FAN_CONTROL_HARDWARE_MOCK_FAN_BACKEND_HPP

#include "hardware/i_fan_backend.hpp"

namespace fan {

// Host-only simulated backend for unit testing the controller, config store,
// and menu model without PS4 hardware. NEVER linked into the PS4 .pkg target.
class MockFanBackend final : public IFanBackend {
 public:
  const char* name() const override { return "Mock (solo tests host)"; }
  FanResult probe(FanProbeInfo& out_info) override;
  FanResult apply_percentage(int percent) override;
  FanResult apply_stock() override;

  // Test controls
  FanStatus next_probe_status = FanStatus::Ok;
  FanStatus next_apply_status = FanStatus::Ok;
  FanStatus next_stock_status = FanStatus::Ok;

  int last_applied_percent = -1;
  bool stock_called = false;
  int apply_calls = 0;
};

}  // namespace fan

#endif  // PS4_FAN_CONTROL_HARDWARE_MOCK_FAN_BACKEND_HPP
