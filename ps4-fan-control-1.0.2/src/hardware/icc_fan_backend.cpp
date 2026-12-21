#include "hardware/icc_fan_backend.hpp"

#include <cerrno>
#include <cstdio>
#include <cstring>

#if defined(__ORBIS__) || defined(__unix__) || defined(__FreeBSD__)
#include <fcntl.h>
#include <sys/ioctl.h>
#include <unistd.h>
#define FAN_HAS_POSIX_IOCTL 1
#else
#define FAN_HAS_POSIX_IOCTL 0
#endif

namespace fan {

namespace {

FanStatus classify_open_errno(int err) {
  if (err == EACCES || err == EPERM) {
    return FanStatus::PermissionDenied;
  }
  if (err == ENOENT || err == ENXIO || err == ENODEV) {
    return FanStatus::DeviceUnavailable;
  }
  return FanStatus::IoctlFailed;
}

}  // namespace

FanResult IccFanBackend::probe(FanProbeInfo& out_info) {
  out_info = FanProbeInfo{};
  out_info.direct_percent_supported = false;

#if !FAN_HAS_POSIX_IOCTL
  return FanResult::make(
      FanStatus::DeviceUnavailable,
      "POSIX ioctl no disponible en esta plataforma (compilar con OpenOrbis)");
#else
  // TODO(hw-verify): Inside a sandboxed PS4 .pkg, opening /dev/icc_fan usually
  // fails with EACCES/EPERM/ENOENT unless the process has sandbox escape / root
  // credentials or delegates to a local privileged helper (no network ports).
  const int fd = ::open(kDevicePath, O_RDONLY, 0);
  if (fd < 0) {
    const int err = errno;
    out_info.last_errno = err;
    char msg[160]{};
    std::snprintf(msg, sizeof(msg), "open %s fallo: %s", kDevicePath,
                  std::strerror(err));
    return FanResult::make(classify_open_errno(err), msg);
  }

  uint8_t data[kPacketSize]{};
  const int rc = ::ioctl(fd, kFanGetIoctl, data);
  const int err = errno;
  ::close(fd);

  if (rc < 0) {
    out_info.last_errno = err;
    char msg[160]{};
    std::snprintf(msg, sizeof(msg), "ioctl GET (0x%lX) fallo: %s", kFanGetIoctl,
                  std::strerror(err));
    return FanResult::make(FanStatus::IoctlFailed, msg);
  }

  out_info.device_accessible = true;
  out_info.has_raw_packet = true;
  std::memcpy(out_info.raw_packet, data, kPacketSize);

  return FanResult::success(
      "/dev/icc_fan accesible (GET ok); mapeo PWM % pendiente de verificar");
#endif
}

FanResult IccFanBackend::apply_percentage(int percent) {
  if (!is_valid_fan_percent(percent)) {
    return FanResult::make(FanStatus::InvalidArgument,
                           "Porcentaje invalido (permitidos: 40..100)");
  }

  // First run a safe read-only probe so the user gets the real OS error if
  // /dev/icc_fan is blocked by sandbox/permissions on their console/firmware.
  FanProbeInfo info{};
  const FanResult probe_res = probe(info);
  if (!probe_res.ok()) {
    return probe_res;
  }

  // ===========================================================================
  // TODO(hw-verify): DIRECT PERCENTAGE / PWM CONTROL NOT YET VERIFIED
  //
  // DO NOT write `percent` into `data[5]`:
  //   In the base repository (ps4-fan-control v1.0.2), `data[5]` is a thermal
  //   threshold in degrees Celsius (clamped 45..85, stock=79), NOT a fan speed
  //   percentage.
  //
  // Before enabling writes here on real hardware, verify on target PS4 models
  // (Fat CUH-10xx/11xx/12xx, Slim CUH-20xx/21xx/22xx, Pro CUH-70xx/71xx/72xx)
  // and firmware versions (e.g. 5.05, 6.72, 9.00, 11.00+):
  //   1. Capture and compare the 28-byte GET buffer (0xC01C8F08UL) across states.
  //   2. Confirm whether /dev/icc_fan exposes a real manual PWM / duty-cycle
  //      command or byte layout in OrbisOS Syscon driver.
  //   3. Confirm safe minimum speed limits (avoid stalling / overheating).
  //   4. Confirm whether a .pkg can issue it directly or needs a local
  //      privileged helper/plugin (without TCP/HTTP network ports).
  //   5. Update `info.direct_percent_supported = true` only after real tests.
  // ===========================================================================
  char msg[160]{};
  std::snprintf(
      msg, sizeof(msg),
      "Pendiente HW: %d%% no aplicado (data[5] base es temp C, no PWM)",
      percent);
  return FanResult::make(FanStatus::NotSupported, msg);
}

FanResult IccFanBackend::apply_stock() {
#if !FAN_HAS_POSIX_IOCTL
  return FanResult::make(
      FanStatus::DeviceUnavailable,
      "POSIX ioctl no disponible en esta plataforma (compilar con OpenOrbis)");
#else
  // TODO(hw-verify): Confirm on real PS4 hardware that GET-modify-SET with
  // data[5] = kBaseStockTempThresholdC (79) restores full stock Sony control on
  // all models/firmwares, including after any manual PWM mode is implemented.
  const int fd = ::open(kDevicePath, O_RDONLY, 0);
  if (fd < 0) {
    const int err = errno;
    char msg[160]{};
    std::snprintf(msg, sizeof(msg), "open %s fallo: %s", kDevicePath,
                  std::strerror(err));
    return FanResult::make(classify_open_errno(err), msg);
  }

  uint8_t data[kPacketSize]{};
  if (::ioctl(fd, kFanGetIoctl, data) < 0) {
    const int err = errno;
    ::close(fd);
    char msg[160]{};
    std::snprintf(msg, sizeof(msg), "ioctl GET fallo: %s", std::strerror(err));
    return FanResult::make(FanStatus::IoctlFailed, msg);
  }

  // Avoid an unnecessary SET ioctl if data[5] already matches base stock.
  if (data[5] == kBaseStockTempThresholdC) {
    ::close(fd);
    return FanResult::success("Stock ya activo (data[5]=79C base)");
  }

  data[5] = kBaseStockTempThresholdC;
  const int rc = ::ioctl(fd, kFanSetIoctl, data);
  const int err = errno;
  ::close(fd);

  if (rc < 0) {
    char msg[160]{};
    std::snprintf(msg, sizeof(msg), "ioctl SET Stock fallo: %s",
                  std::strerror(err));
    return FanResult::make(FanStatus::IoctlFailed, msg);
  }

  return FanResult::success("Stock aplicado via data[5]=79C (base)");
#endif
}

}  // namespace fan
