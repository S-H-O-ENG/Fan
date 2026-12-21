#include "hardware/mock_fan_backend.hpp"

#include <cstdio>

namespace fan {

FanResult MockFanBackend::probe(FanProbeInfo& out_info) {
  out_info = FanProbeInfo{};
  if (next_probe_status != FanStatus::Ok) {
    return FanResult::make(next_probe_status, "Mock: error de probe");
  }
  out_info.device_accessible = true;
  out_info.direct_percent_supported = true;
  return FanResult::success("Mock: hardware simulado OK");
}

FanResult MockFanBackend::apply_percentage(int percent) {
  if (!is_valid_fan_percent(percent)) {
    return FanResult::make(FanStatus::InvalidArgument,
                           "Mock: porcentaje invalido");
  }
  ++apply_calls;
  if (next_apply_status != FanStatus::Ok) {
    return FanResult::make(next_apply_status, "Mock: fallo simulado");
  }
  last_applied_percent = percent;
  stock_called = false;
  char msg[160]{};
  std::snprintf(msg, sizeof(msg), "Mock: %d%% aplicado", percent);
  return FanResult::success(msg);
}

FanResult MockFanBackend::apply_stock() {
  ++apply_calls;
  if (next_stock_status != FanStatus::Ok) {
    return FanResult::make(next_stock_status, "Mock: fallo stock simulado");
  }
  last_applied_percent = -1;
  stock_called = true;
  return FanResult::success("Mock: Stock restaurado");
}

}  // namespace fan
