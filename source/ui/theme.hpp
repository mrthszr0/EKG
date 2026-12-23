#pragma once

#include "../core/ecg_models.hpp"

#include <cstdint>

namespace ekg3ds {

struct Color {
    uint32_t abgr = 0xFF000000u;

    constexpr Color() noexcept = default;
    constexpr explicit Color(uint32_t raw_abgr) noexcept : abgr(raw_abgr) {}

    static constexpr Color rgba(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 0xFF) noexcept {
        return Color(
            static_cast<uint32_t>(r) |
            (static_cast<uint32_t>(g) << 8) |
            (static_cast<uint32_t>(b) << 16) |
            (static_cast<uint32_t>(a) << 24)
        );
    }

    static constexpr Color hex(uint32_t rgb, uint8_t a = 0xFF) noexcept {
        return rgba(
            static_cast<uint8_t>((rgb >> 16) & 0xFFu),
            static_cast<uint8_t>((rgb >> 8) & 0xFFu),
            static_cast<uint8_t>(rgb & 0xFFu),
            a
        );
    }

    constexpr uint8_t r() const noexcept { return static_cast<uint8_t>(abgr & 0xFFu); }
    constexpr uint8_t g() const noexcept { return static_cast<uint8_t>((abgr >> 8) & 0xFFu); }
    constexpr uint8_t b() const noexcept { return static_cast<uint8_t>((abgr >> 16) & 0xFFu); }
    constexpr uint8_t a() const noexcept { return static_cast<uint8_t>((abgr >> 24) & 0xFFu); }

    constexpr bool operator==(Color o) const noexcept { return abgr == o.abgr; }
    constexpr bool operator!=(Color o) const noexcept { return abgr != o.abgr; }
};

constexpr Color blend_color(Color base, Color target, uint8_t w) noexcept {
    uint32_t inv = 255u - w;
    uint8_t nr = static_cast<uint8_t>((base.r() * inv + target.r() * w + 127u) / 255u);
    uint8_t ng = static_cast<uint8_t>((base.g() * inv + target.g() * w + 127u) / 255u);
    uint8_t nb = static_cast<uint8_t>((base.b() * inv + target.b() * w + 127u) / 255u);
    return Color::rgba(nr, ng, nb, 0xFF);
}

struct ThemeTokens {
    ThemeMode mode;

    Color bg;
    Color surface;
    Color surface_alt;
    Color border;
    Color border_strong;

    Color text_primary;
    Color text_secondary;
    Color text_muted;

    Color accent;
    Color accent_subtle;
    Color ok;
    Color warn;
    Color danger;

    // ECG Strip specialized colors
    Color ecg_bg;
    Color ecg_grid_minor;
    Color ecg_grid_major;
    Color ecg_trace;
    Color ecg_trace_glow;
    Color ecg_caliper;
};

namespace theme {

inline constexpr int kTopWidth     = 400;
inline constexpr int kTopHeight    = 240;
inline constexpr int kBottomWidth  = 320;
inline constexpr int kBottomHeight = 240;
inline constexpr int kHeaderHeight = 26;
inline constexpr int kTabBarHeight = 30;

constexpr bool is_light(ThemeMode m) noexcept {
    return m == ThemeMode::PaperPink || m == ThemeMode::ClinicLight;
}

constexpr Color ink_on_accent(ThemeMode m) noexcept {
    return is_light(m) ? Color::hex(0xFFFFFF) : Color::hex(0x091216);
}

inline const char* theme_name_tr(ThemeMode m) noexcept {
    switch (m) {
        case ThemeMode::PaperPink:   return "EKG Kağıdı";
        case ThemeMode::IcuMonitor:  return "Yoğun Bakım";
        case ThemeMode::ClinicLight: return "Klinik Beyaz";
        case ThemeMode::NightShift:
        default:                     return "Gece Nöbeti";
    }
}

constexpr ThemeTokens make_tokens(ThemeMode m) noexcept {
    if (m == ThemeMode::PaperPink) {
        // Authentic Warm Pink-Red Millimetric Thermal ECG Paper
        Color surf = Color::hex(0xFFFBF9);
        Color acc  = Color::hex(0xC83E4D);
        return ThemeTokens{
            ThemeMode::PaperPink,
            Color::hex(0xF8ECE9), surf, Color::hex(0xF2DFDC),
            Color::hex(0xE2C4C0), Color::hex(0xBC928D),
            Color::hex(0x1E1B20), Color::hex(0x5F4D50), Color::hex(0x927E81),
            acc, blend_color(surf, acc, 32),
            Color::hex(0x277A52), Color::hex(0xC27B1A), Color::hex(0xC8323F),
            Color::hex(0xFFF6F4), Color::hex(0xF5D7D3), Color::hex(0xE6ABA4),
            Color::hex(0x1B1921), Color::hex(0x746C7E), Color::hex(0x1E6BB8)
        };
    }
    if (m == ThemeMode::ClinicLight) {
        // Ultra-Clean Modern Clinical Tablet UI
        Color surf = Color::hex(0xFFFFFF);
        Color acc  = Color::hex(0x1D65A6);
        return ThemeTokens{
            ThemeMode::ClinicLight,
            Color::hex(0xEEF2F7), surf, Color::hex(0xE3EBF3),
            Color::hex(0xCFD9E5), Color::hex(0x9BB0C6),
            Color::hex(0x15202E), Color::hex(0x4E6178), Color::hex(0x8295AB),
            acc, blend_color(surf, acc, 28),
            Color::hex(0x1F8A5B), Color::hex(0xC9821E), Color::hex(0xCC3A47),
            Color::hex(0xFCFDFE), Color::hex(0xE8EFF6), Color::hex(0xC8D8E8),
            Color::hex(0x183E73), Color::hex(0x6D94C4), Color::hex(0xD4523B)
        };
    }
    if (m == ThemeMode::NightShift) {
        // Warm Low-Glare Late-Night Studying Console
        Color surf = Color::hex(0x1C1E26);
        Color acc  = Color::hex(0xEEB35B);
        return ThemeTokens{
            ThemeMode::NightShift,
            Color::hex(0x13151B), surf, Color::hex(0x252833),
            Color::hex(0x303442), Color::hex(0x52586D),
            Color::hex(0xF0ECE4), Color::hex(0x9FA4B2), Color::hex(0x6D7282),
            acc, blend_color(surf, acc, 42),
            Color::hex(0x5AD08E), Color::hex(0xF2B857), Color::hex(0xEE666E),
            Color::hex(0x101218), Color::hex(0x1C202A), Color::hex(0x2B3140),
            Color::hex(0xF5BE68), Color::hex(0x7E6034), Color::hex(0x5CD6E8)
        };
    }

    // Default: Authentic Dark ICU Cardiac Monitor (Luminous Phosphor Green + Cyan)
    Color surf = Color::hex(0x0E1A20);
    Color acc  = Color::hex(0x3EE68E);
    return ThemeTokens{
        ThemeMode::IcuMonitor,
        Color::hex(0x071014), surf, Color::hex(0x15262E),
        Color::hex(0x1F3640), Color::hex(0x3A5E6E),
        Color::hex(0xEAF5F2), Color::hex(0x8CB0B8), Color::hex(0x587982),
        acc, blend_color(surf, acc, 40),
        Color::hex(0x45F296), Color::hex(0xF5BE55), Color::hex(0xF25F6C),
        Color::hex(0x050C0F), Color::hex(0x0D1E24), Color::hex(0x17353D),
        Color::hex(0x48F598), Color::hex(0x1B6D48), Color::hex(0x4CD9EE)
    };
}

} // namespace theme
} // namespace ekg3ds
