#ifndef PS4_FAN_CONTROL_CORE_FAN_TYPES_HPP
#define PS4_FAN_CONTROL_CORE_FAN_TYPES_HPP

#if defined(__ORBIS__)
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#else
#include <cstddef>
#include <cstdint>
#include <cstdio>
#endif

namespace fan {

// Exact warning text required by the community UI.
constexpr const char* kSafetyWarningText =
    "Aviso: bajar mucho la velocidad puede subir la temperatura. "
    "Si falla o notas ruido raro, vuelve a Stock.";

// Discrete values mapped to bundled local .bin payloads in Fan/:
//   fan50.bin, fan55.bin, fan60.bin, fan65.bin, fan70.bin, fan75.bin, fan80.bin
// Stock maps to Fan/fanDefault.bin.
// NOTE: Without source code for these .bin files, verify on real hardware
// whether they represent fan duty % or thermal threshold (degC).
constexpr int kAllowedPercentages[] = {
    50, 55, 60, 65, 70, 75, 80
};
constexpr size_t kAllowedPercentagesCount =
    sizeof(kAllowedPercentages) / sizeof(kAllowedPercentages[0]);

// Percentages shown in the UI as unavailable because no matching .bin exists.
constexpr int kUnavailablePercentages[] = {
    40, 90, 100
};
constexpr size_t kUnavailablePercentagesCount =
    sizeof(kUnavailablePercentages) / sizeof(kUnavailablePercentages[0]);

// Default local config file path on PS4.
// NOTE: Inside a standard retail/homebrew .pkg sandbox, /data may not be
// writable unless the app has sandbox escape (e.g. libjbc / GoldHEN patches)
// or writes to a mounted save/temp path. Documented in docs/ARCHITECTURE.md.
constexpr const char* kDefaultConfigPath = "/data/ps4_fan.cfg";

enum class FanMode : uint8_t {
  Stock = 0,
  ManualPercent = 1,
};

struct FanConfig {
  FanMode mode = FanMode::Stock;
  int percent = 0;  // Valid only when mode == ManualPercent.
};

enum class FanStatus : uint8_t {
  Ok = 0,
  InvalidArgument,
  DeviceUnavailable,
  PermissionDenied,
  IoctlFailed,
  NotSupported,
  ConfigIoError,
};

struct FanResult {
  FanStatus status = FanStatus::Ok;
  char message[160]{};

  bool ok() const { return status == FanStatus::Ok; }

  static FanResult make(FanStatus st, const char* msg) {
    FanResult r{};
    r.status = st;
    if (msg != nullptr) {
#if defined(__ORBIS__)
      snprintf(r.message, sizeof(r.message), "%s", msg);
#else
      std::snprintf(r.message, sizeof(r.message), "%s", msg);
#endif
    }
    return r;
  }

  static FanResult success(const char* msg) {
    return make(FanStatus::Ok, msg);
  }
};

constexpr bool is_valid_fan_percent(int percent) {
  for (size_t i = 0; i < kAllowedPercentagesCount; ++i) {
    if (kAllowedPercentages[i] == percent) {
      return true;
    }
  }
  return false;
}

inline const char* status_to_short_label(FanStatus status) {
  switch (status) {
    case FanStatus::Ok:
      return "APLICADO";
    case FanStatus::NotSupported:
      return "NO SOPORTADO";
    case FanStatus::PermissionDenied:
      return "SIN PERMISOS";
    case FanStatus::DeviceUnavailable:
      return "NO DISPONIBLE";
    case FanStatus::IoctlFailed:
      return "ERROR IOCTL";
    case FanStatus::InvalidArgument:
      return "VALOR INVALIDO";
    case FanStatus::ConfigIoError:
      return "ERROR CONFIG";
  }
  return "ERROR";
}

}  // namespace fan

#endif  // PS4_FAN_CONTROL_CORE_FAN_TYPES_HPP
