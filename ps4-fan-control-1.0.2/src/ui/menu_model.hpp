#ifndef PS4_FAN_CONTROL_UI_MENU_MODEL_HPP
#define PS4_FAN_CONTROL_UI_MENU_MODEL_HPP

#include <cstddef>

#include "core/fan_controller.hpp"
#include "core/fan_types.hpp"

namespace fan {

enum class MenuItemKind : uint8_t {
  Percentage = 0,
  Stock = 1,
};

struct MenuItem {
  MenuItemKind kind = MenuItemKind::Percentage;
  int percent = 0;
  bool available = false;
  const char* label = "";
  const char* asset_name = nullptr;  // e.g. "fan60.bin" or "fanDefault.bin"
};

// Pure UI state & navigation logic, completely decoupled from rendering and
// DualShock 4 SDK calls so it can be unit-tested on any host machine.
class MenuModel {
 public:
  // 40% (no bin), 50..80% (7 bins), 90% (no bin), 100% (no bin), Stock (1 bin)
  static constexpr size_t kItemCount =
      kAllowedPercentages.size() + kUnavailablePercentages.size() + 1;

  MenuModel();

  size_t item_count() const { return kItemCount; }
  size_t selected_index() const { return selected_index_; }
  const MenuItem& item_at(size_t index) const;
  const MenuItem& selected_item() const { return item_at(selected_index_); }

  void sync_selection_with_config(const FanConfig& cfg);

  void move_up();
  void move_down();

  FanResult activate_selected(FanController& controller);
  FanResult activate_stock(FanController& controller);

  bool is_item_active(size_t index, const FanControllerState& state) const;
  void format_current_value(const FanControllerState& state, char* out,
                            size_t out_size) const;

 private:
  size_t selected_index_ = 0;
  MenuItem items_[kItemCount]{};
};

}  // namespace fan

#endif  // PS4_FAN_CONTROL_UI_MENU_MODEL_HPP
