#include "hardware/payload_fan_backend.hpp"

#include <cstdio>

namespace fan {

namespace {

// Explicit mapping of bundled prebuilt payloads in Fan/.
// NOTE: Because these .bin files have no source code, verify on real hardware
// whether each value configures direct fan speed (%) or thermal threshold (C).
// Values without a .bin (40, 90, 100) are intentionally omitted here and
// reported as unavailable in the UI.
constexpr PayloadPresetEntry kPayloadMap[] = {
    {50, "fan50.bin", PayloadFanBackend::kKnownBinSize},
    {55, "fan55.bin", PayloadFanBackend::kKnownBinSize},
    {60, "fan60.bin", PayloadFanBackend::kKnownBinSize},
    {65, "fan65.bin", PayloadFanBackend::kKnownBinSize},
    {70, "fan70.bin", PayloadFanBackend::kKnownBinSize},
    {75, "fan75.bin", PayloadFanBackend::kKnownBinSize},
    {80, "fan80.bin", PayloadFanBackend::kKnownBinSize},
};

const PayloadPresetEntry* find_entry(int percent) {
  for (const auto& entry : kPayloadMap) {
    if (entry.value == percent) {
      return &entry;
    }
  }
  return nullptr;
}

}  // namespace

PayloadFanBackend::PayloadFanBackend(IPayloadExecutor& executor,
                                     const char* assets_dir)
    : executor_(executor) {
  const char* dir = (assets_dir != nullptr && assets_dir[0] != '\0')
                        ? assets_dir
                        : kDefaultPayloadAssetsDir;
  std::snprintf(assets_dir_, sizeof(assets_dir_), "%s", dir);
}

const char* PayloadFanBackend::filename_for_percent(int percent) {
  const PayloadPresetEntry* entry = find_entry(percent);
  return (entry != nullptr) ? entry->filename : nullptr;
}

bool PayloadFanBackend::is_percent_available(int percent) {
  return find_entry(percent) != nullptr;
}

void PayloadFanBackend::build_path(const char* filename, char* out,
                                   size_t out_size) const {
  if (out == nullptr || out_size == 0) {
    return;
  }
  std::snprintf(out, out_size, "%s/%s", assets_dir_,
                (filename != nullptr) ? filename : "");
}

FanResult PayloadFanBackend::probe(FanProbeInfo& out_info) {
  out_info = FanProbeInfo{};

  // Verify the Stock payload asset exists and is readable as a sanity check.
  char stock_path[256]{};
  build_path(kStockFilename, stock_path, sizeof(stock_path));

  PayloadProbeInfo stock_info{};
  const FanResult stock_res =
      executor_.probe_asset(stock_path, kKnownBinSize, stock_info);
  if (!stock_res.ok()) {
    return stock_res;
  }

  // Also count how many mapped fanXX.bin assets are readable.
  size_t found_count = 0;
  for (const auto& entry : kPayloadMap) {
    char p[256]{};
    build_path(entry.filename, p, sizeof(p));
    PayloadProbeInfo entry_info{};
    if (executor_.probe_asset(p, entry.expected_size, entry_info).ok()) {
      ++found_count;
    }
  }

  out_info.device_accessible = (found_count > 0);
  out_info.direct_percent_supported = stock_info.execution_supported;

  char msg[160]{};
  if (found_count == 0) {
    std::snprintf(msg, sizeof(msg), "No se encontraron fanXX.bin en %s",
                  assets_dir_);
    return FanResult::make(FanStatus::DeviceUnavailable, msg);
  }

  if (!stock_info.execution_supported) {
    std::snprintf(
        msg, sizeof(msg),
        "%zu/7 .bin + Stock listos; ejecucion pendiente (TODO hw-verify)",
        found_count);
    return FanResult::success(msg);
  }

  std::snprintf(msg, sizeof(msg), "%zu/7 .bin + Stock verificados",
                found_count);
  return FanResult::success(msg);
}

FanResult PayloadFanBackend::apply_percentage(int percent) {
  const PayloadPresetEntry* entry = find_entry(percent);
  if (entry == nullptr) {
    char msg[160]{};
    std::snprintf(msg, sizeof(msg),
                  "No disponible: no hay archivo .bin para %d%%", percent);
    return FanResult::make(FanStatus::NotSupported, msg);
  }

  char path[256]{};
  build_path(entry->filename, path, sizeof(path));
  return executor_.execute_file(path, entry->expected_size);
}

FanResult PayloadFanBackend::apply_stock() {
  char path[256]{};
  build_path(kStockFilename, path, sizeof(path));
  return executor_.execute_file(path, kKnownBinSize);
}

}  // namespace fan
