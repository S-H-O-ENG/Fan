#ifndef PS4_FAN_CONTROL_HARDWARE_I_FAN_BACKEND_HPP
#define PS4_FAN_CONTROL_HARDWARE_I_FAN_BACKEND_HPP

#include <cstdint>

#include "core/fan_types.hpp"

namespace fan {

struct FanProbeInfo {
  bool device_accessible = false;
  bool direct_percent_supported = false;
  bool has_raw_packet = false;
  uint8_t raw_packet[28]{};
  int last_errno = 0;
};

// Strict boundary between the .pkg UI/controller and low-level PS4 hardware.
// Implementations must NEVER invent unverified ioctl numbers or byte layouts.
class IFanBackend {
 public:
  virtual ~IFanBackend() = default;

  virtual const char* name() const = 0;

  // Read-only hardware capability/permission check.
  virtual FanResult probe(FanProbeInfo& out_info) = 0;

  // Applies a discrete manual percentage (40, 50, 60, 70, 80, 90, 100).
  virtual FanResult apply_percentage(int percent) = 0;

  // Restores Sony's stock fan control behavior.
  virtual FanResult apply_stock() = 0;
};

}  // namespace fan

#endif  // PS4_FAN_CONTROL_HARDWARE_I_FAN_BACKEND_HPP
