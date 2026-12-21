#include "core/fan_controller.hpp"

#include <cstdio>

namespace fan {

FanController::FanController(IFanBackend& backend, FanConfigStore& config_store)
    : backend_(backend), config_store_(config_store) {
  std::snprintf(state_.backend_name, sizeof(state_.backend_name), "%s",
                backend_.name());
  set_status(FanStatus::Ok, "Inicializando...");
}

void FanController::set_status(FanStatus status, const char* msg) {
  state_.last_status = status;
  std::snprintf(state_.status_message, sizeof(state_.status_message), "%s",
                (msg != nullptr) ? msg : "");
}

FanResult FanController::initialize() {
  FanConfig loaded{};
  const FanResult cfg_res = config_store_.load(loaded);
  state_.desired = loaded;

  FanProbeInfo probe_info{};
  const FanResult probe_res = backend_.probe(probe_info);
  state_.hardware_available = probe_info.device_accessible;

  if (!probe_res.ok()) {
    set_status(probe_res.status, probe_res.message);
    return probe_res;
  }

  // Only auto-apply saved manual percentage if the hardware backend confirmed
  // support; otherwise preserve config state and show explicit status.
  if (loaded.mode == FanMode::ManualPercent &&
      is_valid_fan_percent(loaded.percent)) {
    return select_percentage(loaded.percent);
  }

  if (!cfg_res.ok()) {
    set_status(cfg_res.status, cfg_res.message);
    return cfg_res;
  }

  set_status(FanStatus::Ok, "Listo (Stock / sin ejecutar payload)");
  return FanResult::success(state_.status_message);
}

FanResult FanController::select_percentage(int percent) {
  if (!is_valid_fan_percent(percent)) {
    const FanResult res = FanResult::make(
        FanStatus::NotSupported,
        "No disponible: solo hay .bin para 50,55,60,65,70,75,80");
    set_status(res.status, res.message);
    return res;
  }

  state_.desired.mode = FanMode::ManualPercent;
  state_.desired.percent = percent;

  const FanResult apply_res = backend_.apply_percentage(percent);
  if (!apply_res.ok()) {
    set_status(apply_res.status, apply_res.message);
    return apply_res;
  }

  state_.has_applied = true;
  state_.applied.mode = FanMode::ManualPercent;
  state_.applied.percent = percent;

  const FanResult save_res = config_store_.save(state_.applied);
  if (!save_res.ok()) {
    char msg[160]{};
    std::snprintf(msg, sizeof(msg), "Aplicado %d%% (error guardando cfg)",
                  percent);
    set_status(FanStatus::ConfigIoError, msg);
    return FanResult::make(FanStatus::ConfigIoError, msg);
  }

  char msg[160]{};
  std::snprintf(msg, sizeof(msg), "Aplicado %d%% y guardado", percent);
  set_status(FanStatus::Ok, msg);
  return FanResult::success(msg);
}

FanResult FanController::report_unavailable(const char* msg) {
  const FanResult res = FanResult::make(FanStatus::NotSupported, msg);
  set_status(res.status, res.message);
  return res;
}

FanResult FanController::select_stock() {
  state_.desired.mode = FanMode::Stock;
  state_.desired.percent = 0;

  const FanResult apply_res = backend_.apply_stock();
  if (!apply_res.ok()) {
    set_status(apply_res.status, apply_res.message);
    return apply_res;
  }

  state_.has_applied = true;
  state_.applied.mode = FanMode::Stock;
  state_.applied.percent = 0;

  const FanResult save_res = config_store_.save(state_.applied);
  if (!save_res.ok()) {
    set_status(FanStatus::ConfigIoError,
               "Stock aplicado (error guardando cfg)");
    return FanResult::make(FanStatus::ConfigIoError, state_.status_message);
  }

  set_status(FanStatus::Ok, "Stock Sony restaurado y guardado");
  return FanResult::success(state_.status_message);
}

}  // namespace fan
