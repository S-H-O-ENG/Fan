#ifndef PS4_FAN_CONTROL_CORE_FAN_CONTROLLER_HPP
#define PS4_FAN_CONTROL_CORE_FAN_CONTROLLER_HPP

#include "core/fan_config.hpp"
#include "core/fan_types.hpp"
#include "hardware/i_fan_backend.hpp"

namespace fan {

struct FanControllerState {
  FanConfig desired{};
  bool has_applied = false;
  FanConfig applied{};
  FanStatus last_status = FanStatus::Ok;
  char status_message[160]{};
  char backend_name[64]{};
  bool hardware_available = false;
};

// Orchestrates user choices, backend hardware calls, and offline config storage.
// Completely free of UI, networking, temperature curves, and notifications.
class FanController {
 public:
  FanController(IFanBackend& backend, FanConfigStore& config_store);

  // Loads saved config from disk, probes hardware, and attempts to apply the
  // saved setting without sending any on-screen OS notification.
  FanResult initialize();

  // Requests a preset mapped to a local .bin payload (50..80, step 5).
  // Persists to disk ONLY if the backend reports FanStatus::Ok.
  FanResult select_percentage(int percent);

  // Requests restoring Sony's stock fan control (fanDefault.bin).
  // Persists to disk ONLY if the backend reports FanStatus::Ok.
  FanResult select_stock();

  // Reports an explicit unavailable/unsupported error (e.g. missing .bin).
  FanResult report_unavailable(const char* msg);

  const FanControllerState& state() const { return state_; }

 private:
  void set_status(FanStatus status, const char* msg);

  IFanBackend& backend_;
  FanConfigStore& config_store_;
  FanControllerState state_{};
};

}  // namespace fan

#endif  // PS4_FAN_CONTROL_CORE_FAN_CONTROLLER_HPP
