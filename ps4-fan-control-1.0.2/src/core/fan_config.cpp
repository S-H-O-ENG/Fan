#include "core/fan_config.hpp"

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace fan {

namespace {

void trim_trailing(char* line) {
  size_t len = std::strlen(line);
  while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r' ||
                     line[len - 1] == ' ' || line[len - 1] == '\t')) {
    line[len - 1] = '\0';
    --len;
  }
}

bool parse_int_strict(const char* text, int& out_value) {
  if (text == nullptr || text[0] == '\0') {
    return false;
  }
  char* end = nullptr;
  errno = 0;
  const long val = std::strtol(text, &end, 10);
  if (errno != 0 || end == text || *end != '\0') {
    return false;
  }
  out_value = static_cast<int>(val);
  return true;
}

}  // namespace

FanConfigStore::FanConfigStore(const char* path) {
  const char* chosen = (path != nullptr && path[0] != '\0')
                           ? path
                           : kDefaultConfigPath;
  std::snprintf(path_, sizeof(path_), "%s", chosen);
}

FanResult FanConfigStore::load(FanConfig& out_config) const {
  out_config = FanConfig{};

  FILE* fp = std::fopen(path_, "r");
  if (fp == nullptr) {
    if (errno == ENOENT) {
      return FanResult::success("Sin config previa; iniciando en Stock");
    }
    char msg[160]{};
    std::snprintf(msg, sizeof(msg), "No se pudo leer %s: %s", path_,
                  std::strerror(errno));
    return FanResult::make(FanStatus::ConfigIoError, msg);
  }

  bool saw_v2_mode = false;
  FanMode parsed_mode = FanMode::Stock;
  int parsed_percent = 0;

  char line[128]{};
  while (std::fgets(line, sizeof(line), fp) != nullptr) {
    trim_trailing(line);
    if (line[0] == '\0' || line[0] == '#') {
      continue;
    }

    if (std::strcmp(line, "mode=stock") == 0) {
      saw_v2_mode = true;
      parsed_mode = FanMode::Stock;
    } else if (std::strcmp(line, "mode=percent") == 0) {
      saw_v2_mode = true;
      parsed_mode = FanMode::ManualPercent;
    } else if (std::strncmp(line, "percent=", 8) == 0) {
      int value = 0;
      if (parse_int_strict(line + 8, value) && is_valid_fan_percent(value)) {
        parsed_percent = value;
      }
    }
    // Intentionally ignore legacy temperature keys (target=, numeric mode=0/1/2).
  }

  std::fclose(fp);

  if (saw_v2_mode && parsed_mode == FanMode::ManualPercent &&
      is_valid_fan_percent(parsed_percent)) {
    out_config.mode = FanMode::ManualPercent;
    out_config.percent = parsed_percent;
    return FanResult::success("Configuracion cargada");
  }

  out_config.mode = FanMode::Stock;
  out_config.percent = 0;
  return FanResult::success("Config invalida o antigua; usando Stock");
}

FanResult FanConfigStore::save(const FanConfig& config) const {
  if (config.mode == FanMode::ManualPercent &&
      !is_valid_fan_percent(config.percent)) {
    return FanResult::make(FanStatus::InvalidArgument,
                           "Porcentaje invalido al guardar config");
  }

  char tmp_path[272]{};
  std::snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", path_);

  FILE* fp = std::fopen(tmp_path, "w");
  if (fp == nullptr) {
    char msg[160]{};
    std::snprintf(msg, sizeof(msg), "No se pudo escribir %s: %s", path_,
                  std::strerror(errno));
    return FanResult::make(FanStatus::ConfigIoError, msg);
  }

  int written = 0;
  if (config.mode == FanMode::Stock) {
    written = std::fprintf(fp, "# ps4-fan-control offline\nmode=stock\n");
  } else {
    written = std::fprintf(fp,
                           "# ps4-fan-control offline\nmode=percent\npercent=%d\n",
                           config.percent);
  }

  const int flush_rc = std::fflush(fp);
  const int close_rc = std::fclose(fp);
  if (written < 0 || flush_rc != 0 || close_rc != 0) {
    std::remove(tmp_path);
    return FanResult::make(FanStatus::ConfigIoError,
                           "Error al escribir archivo temporal de config");
  }

  if (std::rename(tmp_path, path_) != 0) {
    const int err = errno;
    std::remove(tmp_path);
    char msg[160]{};
    std::snprintf(msg, sizeof(msg), "Error al reemplazar %s: %s", path_,
                  std::strerror(err));
    return FanResult::make(FanStatus::ConfigIoError, msg);
  }

  return FanResult::success("Configuracion guardada");
}

}  // namespace fan
