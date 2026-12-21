/*
 * PS4 Fan Control (Offline Homebrew .pkg)
 *
 * Self-contained console application:
 *   - No HTTP server / Web UI
 *   - No TCP/UDP sockets or network APIs
 *   - No per-change on-screen OS notifications
 *   - Bundled local .bin payload assets under /app0/assets/fan/ (from Fan/)
 *
 * Layered architecture:
 *   ConsoleUiPs4 <-> MenuModel <-> FanController <-> {FanConfigStore, IFanBackend}
 *   Active backend: PayloadFanBackend -> IPayloadExecutor (Ps4PayloadExecutor)
 *   Alternative backend retained in src/hardware/: IccFanBackend (/dev/icc_fan)
 */

#include "core/fan_config.hpp"
#include "core/fan_controller.hpp"
#include "core/fan_types.hpp"
#include "hardware/payload_executor.hpp"
#include "hardware/payload_fan_backend.hpp"
#include "ui/console_ui_ps4.hpp"
#include "ui/menu_model.hpp"

int main() {
  fan::Ps4PayloadExecutor executor;
  fan::PayloadFanBackend backend(executor, fan::kDefaultPayloadAssetsDir);
  fan::FanConfigStore config_store(fan::kDefaultConfigPath);
  fan::FanController controller(backend, config_store);
  fan::MenuModel menu;

  (void)controller.initialize();
  menu.sync_selection_with_config(controller.state().desired);

  fan::ConsoleUiPs4 ui;
  if (!ui.init()) {
    // Hardware/video initialization failed (e.g. unsupported FW/SDK mismatch).
    return 1;
  }

  ui.run(controller, menu);
  ui.shutdown();
  return 0;
}
