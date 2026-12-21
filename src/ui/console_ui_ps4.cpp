#include "ui/console_ui_ps4.hpp"

#include <cstdio>
#include <cstring>

#include "ui/bitmap_font_8x8.hpp"

#if defined(__ORBIS__)
#include <orbis/Pad.h>
#include <orbis/UserService.h>
#include <orbis/VideoOut.h>
#include <orbis/libkernel.h>
#ifndef ORBIS_VIDEO_OUT_PIXEL_FORMAT_A8R8G8B8_SRGB
#define ORBIS_VIDEO_OUT_PIXEL_FORMAT_A8R8G8B8_SRGB 0
#endif
#else
#include <unistd.h>
#endif

namespace fan {

namespace {

// Palette (ARGB 0xAARRGGBB)
constexpr uint32_t kColBg = 0xFF0B1020;
constexpr uint32_t kColCard = 0xFF131B2E;
constexpr uint32_t kColBorder = 0xFF26344F;
constexpr uint32_t kColItem = 0xFF1A243D;
constexpr uint32_t kColItemDisabled = 0xFF121826;
constexpr uint32_t kColItemSelected = 0xFF0284C7;
constexpr uint32_t kColItemDisabledSelected = 0xFF334155;
constexpr uint32_t kColStockBtn = 0xFF334155;
constexpr uint32_t kColStockSelected = 0xFFD97706;
constexpr uint32_t kColText = 0xFFF1F5F9;
constexpr uint32_t kColMuted = 0xFF94A3B8;
constexpr uint32_t kColAccent = 0xFF38BDF8;
constexpr uint32_t kColOk = 0xFF22C55E;
constexpr uint32_t kColWarn = 0xFFF59E0B;
constexpr uint32_t kColErr = 0xFFEF4444;
constexpr uint32_t kColWarnBg = 0xFF2B2112;

uint32_t status_color(FanStatus status) {
  if (status == FanStatus::Ok) {
    return kColOk;
  }
  if (status == FanStatus::NotSupported) {
    return kColWarn;
  }
  return kColErr;
}

}  // namespace

ConsoleUiPs4::~ConsoleUiPs4() { shutdown(); }

bool ConsoleUiPs4::init() {
#if !defined(__ORBIS__)
  return false;
#else
  // TODO(sdk-verify): Verify exact OpenOrbis header names, enum spellings, and
  // link libraries against your installed OpenOrbis PS4 Toolchain version.
  int rc = sceUserServiceInitialize(nullptr);
  if (rc < 0) {
    return false;
  }

  rc = sceUserServiceGetInitialUser(&user_id_);
  if (rc < 0) {
    return false;
  }

  rc = scePadInit();
  if (rc < 0) {
    return false;
  }

  pad_handle_ = scePadOpen(user_id_, 0, 0, nullptr);
  if (pad_handle_ < 0) {
    return false;
  }

  // Open main TV video output (userId 0 = system main display).
  video_handle_ = sceVideoOutOpen(0, ORBIS_VIDEO_OUT_BUS_MAIN, 0, nullptr);
  if (video_handle_ < 0) {
    return false;
  }

  const uint64_t one_fb_size =
      static_cast<uint64_t>(kWidth) * static_cast<uint64_t>(kHeight) * 4ULL;
  // Align total allocation to 2 MiB boundary required by Orbis direct memory.
  constexpr uint64_t kAlign = 2ULL * 1024ULL * 1024ULL;
  const uint64_t raw_total = one_fb_size * static_cast<uint64_t>(kBufferCount);
  dmem_size_ = (raw_total + kAlign - 1ULL) & ~(kAlign - 1ULL);

  rc = sceKernelAllocateDirectMemory(0, sceKernelGetDirectMemorySize(),
                                     dmem_size_, kAlign,
                                     ORBIS_KERNEL_WC_GARLIC, &dmem_phys_);
  if (rc < 0) {
    return false;
  }

  rc = sceKernelMapDirectMemory(&dmem_virt_, dmem_size_,
                                ORBIS_KERNEL_PROT_CPU_READ |
                                    ORBIS_KERNEL_PROT_CPU_WRITE |
                                    ORBIS_KERNEL_PROT_GPU_ALL,
                                0, dmem_phys_, kAlign);
  if (rc < 0 || dmem_virt_ == nullptr) {
    return false;
  }

  uint8_t* base = static_cast<uint8_t*>(dmem_virt_);
  void* buf_addrs[kBufferCount]{};
  for (int i = 0; i < kBufferCount; ++i) {
    buf_addrs[i] = base + (one_fb_size * static_cast<uint64_t>(i));
    framebuffers_[i] = static_cast<uint32_t*>(buf_addrs[i]);
    std::memset(buf_addrs[i], 0, static_cast<size_t>(one_fb_size));
  }

  // TODO(sdk-verify): Confirm pixel format constant name in your OpenOrbis SDK
  // (e.g. ORBIS_VIDEO_OUT_PIXEL_FORMAT_A8R8G8B8_SRGB vs B8_G8_R8_A8_SRGB).
  OrbisVideoOutBufferAttribute attr{};
  sceVideoOutSetBufferAttribute(
      &attr, ORBIS_VIDEO_OUT_PIXEL_FORMAT_A8R8G8B8_SRGB,
      ORBIS_VIDEO_OUT_TILING_MODE_LINEAR, ORBIS_VIDEO_OUT_ASPECT_RATIO_16_9,
      kWidth, kHeight, kWidth);

  rc = sceVideoOutRegisterBuffers(video_handle_, 0, buf_addrs, kBufferCount,
                                  &attr);
  if (rc < 0) {
    return false;
  }

  sceVideoOutSetFlipRate(video_handle_, 0);
  initialized_ = true;
  return true;
#endif
}

void ConsoleUiPs4::run(FanController& controller, MenuModel& menu) {
#if !defined(__ORBIS__)
  (void)controller;
  (void)menu;
#else
  if (!initialized_) {
    return;
  }

  bool running = true;
  while (running) {
    OrbisPadData pad{};
    if (scePadReadState(pad_handle_, &pad) == 0 && pad.connected) {
      const uint32_t cur = pad.buttons;
      const uint32_t pressed = cur & ~prev_buttons_;
      prev_buttons_ = cur;

      if (pressed & ORBIS_PAD_BUTTON_UP) {
        menu.move_up();
      } else if (pressed & ORBIS_PAD_BUTTON_DOWN) {
        menu.move_down();
      } else if (pressed & ORBIS_PAD_BUTTON_CROSS) {
        (void)menu.activate_selected(controller);
      } else if (pressed & ORBIS_PAD_BUTTON_TRIANGLE) {
        (void)menu.activate_stock(controller);
      } else if (pressed & ORBIS_PAD_BUTTON_OPTIONS) {
        running = false;
      }
    }

    render_frame(controller.state(), menu);

    // Submit flip and wait briefly for next frame (~60Hz cap fallback).
    ++flip_arg_;
    (void)sceVideoOutSubmitFlip(video_handle_, active_buffer_,
                                ORBIS_VIDEO_OUT_FLIP_VSYNC,
                                static_cast<int64_t>(flip_arg_));
    active_buffer_ = (active_buffer_ + 1) % kBufferCount;

    // Simple pacing so the loop never burns 100% CPU if VSYNC returns early.
    sceKernelUsleep(16000);
  }
#endif
}

void ConsoleUiPs4::shutdown() {
#if defined(__ORBIS__)
  if (video_handle_ >= 0) {
    sceVideoOutClose(video_handle_);
    video_handle_ = -1;
  }
  if (dmem_virt_ != nullptr && dmem_size_ > 0) {
    sceKernelMunmap(dmem_virt_, dmem_size_);
    dmem_virt_ = nullptr;
  }
  if (dmem_phys_ != 0 && dmem_size_ > 0) {
    sceKernelReleaseDirectMemory(dmem_phys_, dmem_size_);
    dmem_phys_ = 0;
  }
  if (pad_handle_ >= 0) {
    scePadClose(pad_handle_);
    pad_handle_ = -1;
  }
  sceUserServiceTerminate();
#endif
  initialized_ = false;
}

void ConsoleUiPs4::draw_rect(uint32_t* fb, int x, int y, int w, int h,
                             uint32_t argb) {
  if (fb == nullptr) {
    return;
  }
  const int x0 = (x < 0) ? 0 : x;
  const int y0 = (y < 0) ? 0 : y;
  const int x1 = (x + w > kWidth) ? kWidth : (x + w);
  const int y1 = (y + h > kHeight) ? kHeight : (y + h);
  for (int py = y0; py < y1; ++py) {
    uint32_t* row = fb + (py * kWidth);
    for (int px = x0; px < x1; ++px) {
      row[px] = argb;
    }
  }
}

void ConsoleUiPs4::draw_text(uint32_t* fb, int x, int y, const char* text,
                             uint32_t argb, int scale) {
  if (fb == nullptr || text == nullptr || scale <= 0) {
    return;
  }
  int cursor_x = x;
  const char* p = text;
  while (*p != '\0') {
    const char ch = ui::next_ascii_char(p);
    const uint8_t* glyph = ui::glyph_8x8(ch);
    for (int row = 0; row < 8; ++row) {
      const uint8_t bits = glyph[row];
      for (int col = 0; col < 8; ++col) {
        if ((bits & (0x80U >> col)) != 0) {
          draw_rect(fb, cursor_x + col * scale, y + row * scale, scale, scale,
                    argb);
        }
      }
    }
    cursor_x += 8 * scale;
  }
}

void ConsoleUiPs4::draw_text_wrapped(uint32_t* fb, int x, int y, int max_chars,
                                     const char* text, uint32_t argb, int scale,
                                     int line_gap) {
  if (fb == nullptr || text == nullptr || max_chars <= 0) {
    return;
  }
  const char* p = text;
  int line_y = y;
  while (*p != '\0') {
    while (*p == ' ') {
      ++p;
    }
    if (*p == '\0') {
      break;
    }

    char line[160]{};
    int len = 0;
    int last_space = -1;
    const char* scan = p;
    while (*scan != '\0' && len < max_chars && len < 159) {
      line[len] = *scan;
      if (*scan == ' ') {
        last_space = len;
      }
      ++len;
      ++scan;
    }
    if (*scan != '\0' && last_space > 0) {
      line[last_space] = '\0';
      p += last_space + 1;
    } else {
      line[len] = '\0';
      p = scan;
    }

    draw_text(fb, x, line_y, line, argb, scale);
    line_y += (8 * scale) + line_gap;
  }
}

void ConsoleUiPs4::render_frame(const FanControllerState& state,
                                const MenuModel& menu) {
  uint32_t* fb = framebuffers_[active_buffer_];
  if (fb == nullptr) {
    return;
  }

  // Clear background
  draw_rect(fb, 0, 0, kWidth, kHeight, kColBg);

  // Main centered panel
  const int px = 220;
  const int py = 70;
  const int pw = 1480;
  const int ph = 940;
  draw_rect(fb, px - 3, py - 3, pw + 6, ph + 6, kColBorder);
  draw_rect(fb, px, py, pw, ph, kColCard);

  // Header
  draw_text(fb, px + 56, py + 42, "PS4 FAN CONTROL  (100% OFFLINE)", kColAccent,
            4);
  draw_text(fb, px + 56, py + 90,
            "Control manual por porcentaje  |  Sin red / sin servidor web",
            kColMuted, 2);

  // Status summary box
  const int sx = px + 56;
  const int sy = py + 132;
  const int sw = pw - 112;
  const int sh = 142;
  draw_rect(fb, sx - 2, sy - 2, sw + 4, sh + 4, kColBorder);
  draw_rect(fb, sx, sy, sw, sh, kColBg);

  char current_buf[96]{};
  menu.format_current_value(state, current_buf, sizeof(current_buf));
  char line_current[128]{};
  std::snprintf(line_current, sizeof(line_current), "Actual: %s", current_buf);
  draw_text(fb, sx + 28, sy + 20, line_current, kColText, 3);

  char line_status[192]{};
  std::snprintf(line_status, sizeof(line_status), "Estado: [%s] %s",
                status_to_short_label(state.last_status), state.status_message);
  draw_text_wrapped(fb, sx + 28, sy + 64, 80, line_status,
                    status_color(state.last_status), 2, 6);

  char line_backend[128]{};
  std::snprintf(line_backend, sizeof(line_backend), "Backend: %s  |  Cfg: %s",
                state.backend_name, kDefaultConfigPath);
  draw_text(fb, sx + 28, sy + 112, line_backend, kColMuted, 2);

  // Menu items: 40% (no .bin), 50..80% (7 .bin), 90%/100% (no .bin), Stock
  const int ix = px + 56;
  int iy = py + 300;
  const int iw = pw - 112;
  const int ih = 38;
  const int gap = 6;

  for (size_t i = 0; i < menu.item_count(); ++i) {
    const MenuItem& item = menu.item_at(i);
    const bool selected = (i == menu.selected_index());
    const bool active = menu.is_item_active(i, state);
    const bool is_stock = (item.kind == MenuItemKind::Stock);

    uint32_t bg = kColItem;
    if (!item.available) {
      bg = selected ? kColItemDisabledSelected : kColItemDisabled;
    } else if (is_stock) {
      bg = selected ? kColStockSelected : kColStockBtn;
    } else if (selected) {
      bg = kColItemSelected;
    }

    draw_rect(fb, ix, iy, iw, ih, bg);
    if (active) {
      draw_rect(fb, ix, iy, 10, ih, kColOk);
    }

    char label[128]{};
    if (!item.available) {
      std::snprintf(label, sizeof(label), "%s %-22s [NO DISPONIBLE - sin .bin]",
                    selected ? ">" : " ", item.label);
    } else {
      std::snprintf(label, sizeof(label), "%s %-22s [%s]%s",
                    selected ? ">" : " ", item.label,
                    (item.asset_name != nullptr) ? item.asset_name : "",
                    active ? "  [ACTIVO]" : "");
    }
    draw_text(fb, ix + 24, iy + 11, label, item.available ? kColText : kColMuted,
              2);

    iy += ih + gap;
  }

  // Exact safety warning banner
  const int wx = px + 56;
  const int wy = py + 806;
  const int ww = pw - 112;
  const int wh = 76;
  draw_rect(fb, wx - 2, wy - 2, ww + 4, wh + 4, kColWarn);
  draw_rect(fb, wx, wy, ww, wh, kColWarnBg);
  draw_text_wrapped(fb, wx + 22, wy + 18, 78, kSafetyWarningText, kColWarn, 2,
                    8);

  // Footer controls hint
  draw_text(fb, px + 56, py + 898,
            "[ARRIBA/ABAJO] Elegir   [X] Aplicar   [TRIANGULO] Stock   "
            "[OPTIONS] Salir",
            kColMuted, 2);
}

}  // namespace fan
