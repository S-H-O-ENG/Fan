#include "ui/menu_model.hpp"

#include <cstdio>

#include "hardware/payload_fan_backend.hpp"

namespace fan {

MenuModel::MenuModel() {
  items_[0] = {MenuItemKind::Percentage, 40, false, "40%", nullptr};
  items_[1] = {MenuItemKind::Percentage, 50, true, "50%", "fan50.bin"};
  items_[2] = {MenuItemKind::Percentage, 55, true, "55%", "fan55.bin"};
  items_[3] = {MenuItemKind::Percentage, 60, true, "60%", "fan60.bin"};
  items_[4] = {MenuItemKind::Percentage, 65, true, "65%", "fan65.bin"};
  items_[5] = {MenuItemKind::Percentage, 70, true, "70%", "fan70.bin"};
  items_[6] = {MenuItemKind::Percentage, 75, true, "75%", "fan75.bin"};
  items_[7] = {MenuItemKind::Percentage, 80, true, "80%", "fan80.bin"};
  items_[8] = {MenuItemKind::Percentage, 90, false, "90%", nullptr};
  items_[9] = {MenuItemKind::Percentage, 100, false, "100%", nullptr};
  items_[10] = {MenuItemKind::Stock, 0, true, "Restaurar Stock Sony",
                PayloadFanBackend::kStockFilename};

  selected_index_ = kItemCount - 1;  // Safe default cursor on Stock.
}

const MenuItem& MenuModel::item_at(size_t index) const {
  if (index >= kItemCount) {
    return items_[kItemCount - 1];
  }
  return items_[index];
}

void MenuModel::sync_selection_with_config(const FanConfig& cfg) {
  if (cfg.mode == FanMode::Stock) {
    selected_index_ = kItemCount - 1;
    return;
  }
  for (size_t i = 0; i < kItemCount; ++i) {
    if (items_[i].kind == MenuItemKind::Percentage &&
        items_[i].percent == cfg.percent && items_[i].available) {
      selected_index_ = i;
      return;
    }
  }
  selected_index_ = kItemCount - 1;
}

void MenuModel::move_up() {
  if (selected_index_ == 0) {
    selected_index_ = kItemCount - 1;
  } else {
    --selected_index_;
  }
}

void MenuModel::move_down() {
  selected_index_ = (selected_index_ + 1) % kItemCount;
}

FanResult MenuModel::activate_selected(FanController& controller) {
  const MenuItem& item = selected_item();
  if (!item.available) {
    char msg[160]{};
    std::snprintf(msg, sizeof(msg),
                  "No disponible: no hay archivo .bin para %s", item.label);
    return controller.report_unavailable(msg);
  }
  if (item.kind == MenuItemKind::Stock) {
    return controller.select_stock();
  }
  return controller.select_percentage(item.percent);
}

FanResult MenuModel::activate_stock(FanController& controller) {
  selected_index_ = kItemCount - 1;
  return controller.select_stock();
}

bool MenuModel::is_item_active(size_t index,
                               const FanControllerState& state) const {
  if (!state.has_applied || index >= kItemCount) {
    return false;
  }
  const MenuItem& item = items_[index];
  if (!item.available) {
    return false;
  }
  if (item.kind == MenuItemKind::Stock) {
    return state.applied.mode == FanMode::Stock;
  }
  return state.applied.mode == FanMode::ManualPercent &&
         state.applied.percent == item.percent;
}

void MenuModel::format_current_value(const FanControllerState& state, char* out,
                                     size_t out_size) const {
  if (out == nullptr || out_size == 0) {
    return;
  }
  if (!state.has_applied) {
    std::snprintf(out, out_size, "Sin aplicar (guardado: %s)",
                  (state.desired.mode == FanMode::ManualPercent) ? "Manual"
                                                                 : "Stock");
    return;
  }
  if (state.applied.mode == FanMode::Stock) {
    std::snprintf(out, out_size, "Stock Sony (%s)",
                  PayloadFanBackend::kStockFilename);
    return;
  }
  std::snprintf(out, out_size, "%d%%", state.applied.percent);
}

}  // namespace fan
