#ifndef PS4_FAN_CONTROL_CORE_FAN_CONFIG_HPP
#define PS4_FAN_CONTROL_CORE_FAN_CONFIG_HPP

#include "core/fan_types.hpp"

namespace fan {

class FanConfigStore {
 public:
  explicit FanConfigStore(const char* path = kDefaultConfigPath);

  const char* path() const { return path_; }

  // Loads saved config. If the file does not exist, falls back to Stock.
  // Legacy temperature-based entries (e.g. mode=0 / target=68 from v1.0.2)
  // are safely ignored and default to Stock so a temperature is never
  // misinterpreted as a fan percentage.
  FanResult load(FanConfig& out_config) const;

  // Writes config atomically (write temp file + rename) when possible.
  FanResult save(const FanConfig& config) const;

 private:
  char path_[256]{};
};

}  // namespace fan

#endif  // PS4_FAN_CONTROL_CORE_FAN_CONFIG_HPP
