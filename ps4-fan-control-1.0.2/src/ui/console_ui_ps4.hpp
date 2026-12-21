#ifndef PS4_FAN_CONTROL_UI_CONSOLE_UI_PS4_HPP
#define PS4_FAN_CONTROL_UI_CONSOLE_UI_PS4_HPP

#include <cstdint>

#include "core/fan_controller.hpp"
#include "ui/menu_model.hpp"

namespace fan {

// Self-contained offline UI for PS4 (.pkg) using OpenOrbis video output
// (software 32-bit framebuffer) and DualShock 4 input (scePad).
// No network, no browser, no external font/image assets required.
class ConsoleUiPs4 {
 public:
  static constexpr int kWidth = 1920;
  static constexpr int kHeight = 1080;
  static constexpr int kBufferCount = 2;

  ConsoleUiPs4() = default;
  ~ConsoleUiPs4();

  ConsoleUiPs4(const ConsoleUiPs4&) = delete;
  ConsoleUiPs4& operator=(const ConsoleUiPs4&) = delete;

  // Initializes sceVideoOut, direct memory framebuffers, UserService, and Pad.
  bool init();

  // Runs the blocking controller + render loop until Options is pressed.
  void run(FanController& controller, MenuModel& menu);

  void shutdown();

 private:
  void render_frame(const FanControllerState& state, const MenuModel& menu);
  void draw_rect(uint32_t* fb, int x, int y, int w, int h, uint32_t argb);
  void draw_text(uint32_t* fb, int x, int y, const char* text, uint32_t argb,
                 int scale);
  void draw_text_wrapped(uint32_t* fb, int x, int y, int max_chars,
                         const char* text, uint32_t argb, int scale,
                         int line_gap);

  int video_handle_ = -1;
  int pad_handle_ = -1;
  int user_id_ = -1;
  int active_buffer_ = 0;
  uint64_t flip_arg_ = 0;

  void* dmem_virt_ = nullptr;
  int64_t dmem_phys_ = 0;
  uint64_t dmem_size_ = 0;
  uint32_t* framebuffers_[kBufferCount]{};

  uint32_t prev_buttons_ = 0;
  bool initialized_ = false;
};

}  // namespace fan

#endif  // PS4_FAN_CONTROL_UI_CONSOLE_UI_PS4_HPP
