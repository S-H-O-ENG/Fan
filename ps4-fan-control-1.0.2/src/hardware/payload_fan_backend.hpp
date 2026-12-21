#ifndef PS4_FAN_CONTROL_HARDWARE_PAYLOAD_FAN_BACKEND_HPP
#define PS4_FAN_CONTROL_HARDWARE_PAYLOAD_FAN_BACKEND_HPP

#include <cstddef>

#include "hardware/i_fan_backend.hpp"
#include "hardware/payload_executor.hpp"

namespace fan {

struct PayloadPresetEntry {
  int value = 0;                 // Menu value (e.g. 50..80)
  const char* filename = nullptr;  // Relative asset name under assets dir
  size_t expected_size = 0;      // Known size in bytes from Fan/*.bin
};

// IFanBackend implementation that maps discrete menu selections to local
// prebuilt .bin payloads bundled inside the .pkg (/app0/assets/fan/*.bin),
// delegating validation/execution to an isolated IPayloadExecutor.
class PayloadFanBackend final : public IFanBackend {
 public:
  static constexpr size_t kKnownBinSize = 7472;
  static constexpr const char* kStockFilename = "fanDefault.bin";

  PayloadFanBackend(IPayloadExecutor& executor,
                    const char* assets_dir = kDefaultPayloadAssetsDir);

  const char* name() const override { return "Local .bin payloads (Fan/)"; }
  FanResult probe(FanProbeInfo& out_info) override;
  FanResult apply_percentage(int percent) override;
  FanResult apply_stock() override;

  // Returns mapped filename (e.g. "fan60.bin") or nullptr if unavailable.
  static const char* filename_for_percent(int percent);
  static bool is_percent_available(int percent);

 private:
  void build_path(const char* filename, char* out, size_t out_size) const;

  IPayloadExecutor& executor_;
  char assets_dir_[200]{};
};

}  // namespace fan

#endif  // PS4_FAN_CONTROL_HARDWARE_PAYLOAD_FAN_BACKEND_HPP
