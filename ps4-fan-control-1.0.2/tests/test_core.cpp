#include <cassert>
#include <cstdio>
#include <cstring>

#include "core/fan_config.hpp"
#include "core/fan_controller.hpp"
#include "core/fan_types.hpp"
#include "hardware/mock_fan_backend.hpp"
#include "hardware/payload_executor.hpp"
#include "hardware/payload_fan_backend.hpp"
#include "ui/menu_model.hpp"

namespace {

void write_file(const char* path, const char* content) {
  FILE* fp = std::fopen(path, "w");
  assert(fp != nullptr);
  std::fputs(content, fp);
  std::fclose(fp);
}

void test_allowed_and_unavailable_percentages() {
  assert(fan::is_valid_fan_percent(50));
  assert(fan::is_valid_fan_percent(55));
  assert(fan::is_valid_fan_percent(60));
  assert(fan::is_valid_fan_percent(65));
  assert(fan::is_valid_fan_percent(70));
  assert(fan::is_valid_fan_percent(75));
  assert(fan::is_valid_fan_percent(80));

  assert(!fan::is_valid_fan_percent(40));
  assert(!fan::is_valid_fan_percent(90));
  assert(!fan::is_valid_fan_percent(100));
  assert(!fan::is_valid_fan_percent(0));
}

void test_safety_warning_exact_text() {
  assert(std::strcmp(
             fan::kSafetyWarningText,
             "Aviso: bajar mucho la velocidad puede subir la temperatura. "
             "Si falla o notas ruido raro, vuelve a Stock.") == 0);
}

void test_config_legacy_and_roundtrip() {
  const char* cfg_path = "test_ps4_fan.cfg";
  std::remove(cfg_path);

  fan::FanConfigStore store(cfg_path);
  fan::FanConfig cfg{};

  // Missing file -> Stock default.
  assert(store.load(cfg).ok());
  assert(cfg.mode == fan::FanMode::Stock);

  // Legacy temperature payload config must NOT be treated as percentage.
  write_file(cfg_path, "mode=1\ntarget=68\n");
  assert(store.load(cfg).ok());
  assert(cfg.mode == fan::FanMode::Stock);

  // Valid manual preset roundtrip (55 matches fan55.bin).
  cfg.mode = fan::FanMode::ManualPercent;
  cfg.percent = 55;
  assert(store.save(cfg).ok());

  fan::FanConfig loaded{};
  assert(store.load(loaded).ok());
  assert(loaded.mode == fan::FanMode::ManualPercent);
  assert(loaded.percent == 55);

  // Stock roundtrip.
  cfg.mode = fan::FanMode::Stock;
  cfg.percent = 0;
  assert(store.save(cfg).ok());
  assert(store.load(loaded).ok());
  assert(loaded.mode == fan::FanMode::Stock);

  std::remove(cfg_path);
}

void test_controller_does_not_persist_on_backend_error() {
  const char* cfg_path = "test_ps4_fan_ctrl.cfg";
  std::remove(cfg_path);

  fan::MockFanBackend mock;
  fan::FanConfigStore store(cfg_path);
  fan::FanController ctrl(mock, store);

  assert(ctrl.initialize().ok());
  assert(ctrl.select_percentage(60).ok());
  assert(ctrl.state().has_applied);
  assert(ctrl.state().applied.percent == 60);

  // Simulate unverified hardware returning NotSupported on 75%.
  mock.next_apply_status = fan::FanStatus::NotSupported;
  const fan::FanResult res = ctrl.select_percentage(75);
  assert(!res.ok());
  assert(res.status == fan::FanStatus::NotSupported);

  // Saved config must still be 60%, NOT 75%.
  fan::FanConfig check{};
  assert(store.load(check).ok());
  assert(check.mode == fan::FanMode::ManualPercent);
  assert(check.percent == 60);

  // Restore stock.
  mock.next_apply_status = fan::FanStatus::Ok;
  assert(ctrl.select_stock().ok());
  assert(mock.stock_called);
  assert(store.load(check).ok());
  assert(check.mode == fan::FanMode::Stock);

  std::remove(cfg_path);
}

void test_menu_navigation_and_unavailable_items() {
  const char* cfg_path = "test_ps4_fan_menu.cfg";
  std::remove(cfg_path);

  fan::MockFanBackend mock;
  fan::FanConfigStore store(cfg_path);
  fan::FanController ctrl(mock, store);
  fan::MenuModel menu;

  assert(ctrl.initialize().ok());
  // 40%, 50%, 55%, 60%, 65%, 70%, 75%, 80%, 90%, 100%, Stock
  assert(menu.item_count() == 11);

  // Default cursor is on Stock (index 10); move_down wraps to 40% (index 0).
  menu.move_down();
  assert(menu.selected_index() == 0);
  assert(menu.selected_item().percent == 40);
  assert(!menu.selected_item().available);

  // Activating 40% (no .bin) must fail safely without calling backend.
  const int before_calls = mock.apply_calls;
  const fan::FanResult res40 = menu.activate_selected(ctrl);
  assert(!res40.ok());
  assert(res40.status == fan::FanStatus::NotSupported);
  assert(mock.apply_calls == before_calls);

  // Move to 50% (index 1, mapped to fan50.bin).
  menu.move_down();
  assert(menu.selected_item().percent == 50);
  assert(menu.selected_item().available);
  assert(std::strcmp(menu.selected_item().asset_name, "fan50.bin") == 0);
  assert(menu.activate_selected(ctrl).ok());
  assert(menu.is_item_active(1, ctrl.state()));

  // Shortcut to Stock (fanDefault.bin).
  assert(menu.activate_stock(ctrl).ok());
  assert(menu.selected_index() == 10);
  assert(std::strcmp(menu.selected_item().asset_name, "fanDefault.bin") == 0);
  assert(menu.is_item_active(10, ctrl.state()));

  std::remove(cfg_path);
}

void test_payload_backend_real_fan_assets() {
  assert(std::strcmp(fan::PayloadFanBackend::filename_for_percent(50),
                     "fan50.bin") == 0);
  assert(std::strcmp(fan::PayloadFanBackend::filename_for_percent(75),
                     "fan75.bin") == 0);
  assert(fan::PayloadFanBackend::filename_for_percent(40) == nullptr);
  assert(fan::PayloadFanBackend::filename_for_percent(90) == nullptr);
  assert(fan::PayloadFanBackend::filename_for_percent(100) == nullptr);

  fan::Ps4PayloadExecutor executor;
  fan::PayloadFanBackend backend(executor, "Fan");

  fan::FanProbeInfo probe_info{};
  const fan::FanResult probe_res = backend.probe(probe_info);
  assert(probe_res.ok());
  assert(probe_info.device_accessible);
  assert(!probe_info.direct_percent_supported);

  // Execution must stay blocked until verified on real PS4 hardware.
  const fan::FanResult exec_res = backend.apply_percentage(60);
  assert(!exec_res.ok());
  assert(exec_res.status == fan::FanStatus::NotSupported);

  const fan::FanResult stock_res = backend.apply_stock();
  assert(!stock_res.ok());
  assert(stock_res.status == fan::FanStatus::NotSupported);
}

}  // namespace

int main() {
  test_allowed_and_unavailable_percentages();
  test_safety_warning_exact_text();
  test_config_legacy_and_roundtrip();
  test_controller_does_not_persist_on_backend_error();
  test_menu_navigation_and_unavailable_items();
  test_payload_backend_real_fan_assets();
  std::printf("OK: todas las pruebas core/menu/payload pasaron.\n");
  return 0;
}
