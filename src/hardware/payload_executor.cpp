#include "hardware/payload_executor.hpp"

#include <cerrno>
#include <cstdio>
#include <cstring>

namespace fan {

FanResult Ps4PayloadExecutor::probe_asset(const char* file_path,
                                          size_t expected_size,
                                          PayloadProbeInfo& out_info) const {
  out_info = PayloadProbeInfo{};
  out_info.execution_supported = false;

  if (file_path == nullptr || file_path[0] == '\0') {
    return FanResult::make(FanStatus::InvalidArgument,
                           "Ruta de payload vacia");
  }

  FILE* fp = std::fopen(file_path, "rb");
  if (fp == nullptr) {
    const int err = errno;
    char msg[160]{};
    std::snprintf(msg, sizeof(msg), "No se pudo abrir %s: %s", file_path,
                  std::strerror(err));
    const FanStatus st = (err == EACCES || err == EPERM)
                             ? FanStatus::PermissionDenied
                             : FanStatus::DeviceUnavailable;
    return FanResult::make(st, msg);
  }

  if (std::fseek(fp, 0, SEEK_END) != 0) {
    std::fclose(fp);
    return FanResult::make(FanStatus::ConfigIoError,
                           "Error buscando tamano del payload");
  }

  const long raw_len = std::ftell(fp);
  std::fclose(fp);

  if (raw_len <= 0) {
    return FanResult::make(FanStatus::InvalidArgument,
                           "Payload vacio o ilegible");
  }

  const size_t size = static_cast<size_t>(raw_len);
  out_info.file_exists = true;
  out_info.file_size = size;

  if (size > kMaxPayloadBytes) {
    return FanResult::make(FanStatus::InvalidArgument,
                           "Payload excede limite de seguridad (1 MiB)");
  }

  if (expected_size > 0 && size != expected_size) {
    char msg[160]{};
    std::snprintf(msg, sizeof(msg),
                  "Tamano inesperado (%zu B, esperado %zu B)", size,
                  expected_size);
    return FanResult::make(FanStatus::InvalidArgument, msg);
  }

  out_info.size_ok = true;
  return FanResult::success("Asset .bin legible (ejecucion pendiente de HW)");
}

FanResult Ps4PayloadExecutor::execute_file(const char* file_path,
                                           size_t expected_size) {
  PayloadProbeInfo info{};
  const FanResult probe_res = probe_asset(file_path, expected_size, info);
  if (!probe_res.ok()) {
    return probe_res;
  }

  // ===========================================================================
  // TODO(hw-verify): IMPLEMENT VERIFIED OFFLINE EXECUTION PATH FOR .bin ASSETS
  //
  // Why execution is NOT enabled blindly here:
  //   - These prebuilt .bin files have NO source code in this repository.
  //   - We cannot assume whether fan50..fan80 represent PWM % or thermal
  //     threshold degC (classic PS4 7472B fan payloads often set degC!).
  //   - Running unknown machine code via PROT_EXEC inside a .pkg fails under
  //     OrbisOS sandbox/W^X or risks crashing/bricking if FW ABI mismatches.
  //   - Do NOT fall back to TCP/LAN (e.g. BinLoader 127.0.0.1:9090), because
  //     this app must stay 100% offline with zero network sockets.
  //
  // Before enabling execution on real PS4 hardware, verify:
  //   1. Exact firmware/model compatibility for each file in Fan/SHA256SUMS.txt.
  //   2. Whether each .bin sets fan PWM percentage or temperature target (degC).
  //   3. Required privileges/loader mechanism from inside the .pkg (e.g. local
  //      privileged helper, GoldHEN plugin IPC, or verified sandbox escape).
  //   4. Expected entry point ABI, stack alignment, and clean return behavior.
  //   5. Optional runtime SHA-256 verification before passing bytes to loader.
  // ===========================================================================
  const char* base = std::strrchr(file_path, '/');
  const char* fname = (base != nullptr) ? (base + 1) : file_path;

  char msg[160]{};
  std::snprintf(
      msg, sizeof(msg),
      "Asset OK (%s, %zuB); ejecucion bloqueada (TODO hw-verify)", fname,
      info.file_size);
  return FanResult::make(FanStatus::NotSupported, msg);
}

}  // namespace fan
