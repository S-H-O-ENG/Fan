#ifndef PS4_FAN_CONTROL_HARDWARE_PAYLOAD_EXECUTOR_HPP
#define PS4_FAN_CONTROL_HARDWARE_PAYLOAD_EXECUTOR_HPP

#include <cstddef>

#include "core/fan_types.hpp"

namespace fan {

// Default read-only asset location inside an installed PS4 .pkg (/app0).
constexpr const char* kDefaultPayloadAssetsDir = "/app0/assets/fan";

struct PayloadProbeInfo {
  bool file_exists = false;
  bool size_ok = false;
  size_t file_size = 0;
  bool execution_supported = false;
};

// Strictly isolated boundary for validating and executing prebuilt .bin
// payloads stored locally inside the .pkg (100% offline, NO network sockets).
class IPayloadExecutor {
 public:
  virtual ~IPayloadExecutor() = default;

  virtual const char* name() const = 0;

  // Checks that the local .bin asset exists, is readable, and passes basic
  // size checks without executing it.
  virtual FanResult probe_asset(const char* file_path,
                                size_t expected_size,
                                PayloadProbeInfo& out_info) const = 0;

  // Validates and attempts to execute the local .bin payload.
  virtual FanResult execute_file(const char* file_path,
                                 size_t expected_size) = 0;
};

// PS4 implementation stub with explicit safety boundaries.
//
// TODO(hw-verify): Prebuilt .bin payloads WITHOUT source code cannot be safely
// executed blindly from a sandboxed .pkg via mmap(PROT_EXEC) + jump:
//   1. Firmware compatibility is unknown until tested per FW (5.05 / 6.72 /
//      9.00 / 11.00+ / etc.) and PS4 SKU (Fat/Slim/Pro).
//   2. Standard .pkg userland processes are sandboxed (W^X / no arbitrary
//      PROT_EXEC, no root/kernel credentials).
//   3. The loader ABI expected by these 7472-byte .bin blobs (e.g. GoldHEN /
//      elfldr payload entry, args, cleanup/return contract) is unverified.
//   4. Confirm whether the blobs expect to return cleanly or spawn a resident
//      thread/loop.
//   5. Keep execution 100% offline (do NOT send via TCP :9090 BinLoader).
class Ps4PayloadExecutor final : public IPayloadExecutor {
 public:
  static constexpr size_t kMaxPayloadBytes = 1024 * 1024;  // 1 MiB sanity cap

  const char* name() const override {
    return "Ps4PayloadExecutor (local /app0 .bin, TODO hw-verify)";
  }

  FanResult probe_asset(const char* file_path,
                        size_t expected_size,
                        PayloadProbeInfo& out_info) const override;

  FanResult execute_file(const char* file_path,
                         size_t expected_size) override;
};

}  // namespace fan

#endif  // PS4_FAN_CONTROL_HARDWARE_PAYLOAD_EXECUTOR_HPP
