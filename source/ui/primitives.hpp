#pragma once

#include "theme.hpp"

#include <cstdint>

namespace ekg3ds {

struct Rect {
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;

    constexpr bool contains(int px, int py) const noexcept {
        return px >= x && px < (x + w) && py >= y && py < (y + h);
    }
};

namespace ui {

void set_stereo_offset(int dx) noexcept;
void fill_rect(int x, int y, int w, int h, Color c);
void outline_rect(int x, int y, int w, int h, Color border, Color fill);
void draw_card(int x, int y, int w, int h, Color border, Color fill, Color outer_bg);
void hline(int x, int y, int w, Color c);
void vline(int x, int y, int h, Color c);
void fill_circle(int cx, int cy, int r, Color c);

// Crisp gapless line drawing (Bresenham integer line for axis arrows & diagonal shapes)
void draw_line(int x0, int y0, int x1, int y1, int thickness, Color c);

// Authentic millimetric ECG grid (minor_px = 1mm, major = 5*minor_px) + optional 10mm/mV calibration pulse
void draw_ecg_grid(int x, int y, int w, int h, int minor_px, const ThemeTokens& t, bool draw_minor = true);
void draw_calibration_pulse(int x, int baseline_y, int mm_px, int gain_idx, Color c);

// Gapless vertical-span ECG sample connector (1px horizontal step, crisp R/S spikes)
void draw_trace_step(int x, int y_prev, int y_cur, int min_y, int max_y, int thickness, Color c);

// Clinical micro-icons
void draw_battery(int x, int y, uint8_t level_0_to_5, bool charging, const ThemeTokens& t);
void draw_heart(int x, int y, Color c);
void draw_star(int x, int y, bool filled, Color c, Color bg);

} // namespace ui
} // namespace ekg3ds
