#ifndef PS4_FAN_CONTROL_HARDWARE_ICC_FAN_BACKEND_HPP
#define PS4_FAN_CONTROL_HARDWARE_ICC_FAN_BACKEND_HPP

#include "hardware/i_fan_backend.hpp"

namespace fan {

// Hardware backend targeting /dev/icc_fan using ONLY the constants present in
// the original ps4-fan-control v1.0.2 payload repository:
//   - Device path : /dev/icc_fan
//   - GET ioctl   : 0xC01C8F08UL (28 bytes)
//   - SET ioctl   : 0xC01C8F07UL (28 bytes)
//   - data[5]     : temperature threshold in degC (base repo used 79 for stock)
//
// IMPORTANT TECHNICAL LIMITATION:
//   This backend intentionally refuses to write a percentage value (40..100)
//   into data[5], because data[5] in the base payload is a temperature threshold
//   in Celsius, NOT a direct PWM duty-cycle percentage. Writing 100 to data[5]
//   would raise the target temperature to 100C (thermal hazard), and writing 40
//   would set it to 40C (fan pinned near max).
//
//   See TODO(hw-verify) markers in icc_fan_backend.cpp and docs/ARCHITECTURE.md.
class IccFanBackend final : public IFanBackend {
 public:
  static constexpr const char* kDevicePath = "/dev/icc_fan";
  static constexpr unsigned long kFanSetIoctl = 0xC01C8F07UL;
  static constexpr unsigned long kFanGetIoctl = 0xC01C8F08UL;
  static constexpr size_t kPacketSize = 28;
  // Base payload value for Sony stock threshold (degC).
  // TODO(hw-verify): Confirm across Fat/Slim/Pro models and firmware versions.
  static constexpr uint8_t kBaseStockTempThresholdC = 79;

  const char* name() const override { return "/dev/icc_fan (base ioctl 28B)"; }
  FanResult probe(FanProbeInfo& out_info) override;
  FanResult apply_percentage(int percent) override;
  FanResult apply_stock() override;
};

}  // namespace fan

#endif  // PS4_FAN_CONTROL_HARDWARE_ICC_FAN_BACKEND_HPP
