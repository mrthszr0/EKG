#pragma once

#include "../audio/audio.hpp"
#include "../core/ecg_catalog.hpp"
#include "../core/ecg_engine.hpp"
#include "../core/ecg_models.hpp"
#include "../core/fundamentals.hpp"
#include "../core/quiz_engine.hpp"
#include "../input/input.hpp"
#include "../storage/storage.hpp"
#include "font.hpp"
#include "primitives.hpp"
#include "theme.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace ekg3ds {

enum class UiModal : uint8_t {
    None         = 0,
    Settings     = 1,
    GlobalSearch = 2,
    Caliper      = 3
};

enum class ToolSubMode : uint8_t {
    Sandbox = 0, // Live K+ / HR / PR / QRS / ST interactive simulator
    Axis    = 1, // 360 deg Hexaxial Axis Wheel
    Qtc     = 2  // Bazett & Fridericia QTc Calculator
};

struct CaliperState {
    int  x1       = 110; // Top-screen X position 1 (in strip coordinates 24..388)
    int  x2       = 190; // Top-screen X position 2
    int  active_h = 0;   // 0 = moving x1, 1 = moving x2
    bool dragging = false;
};

struct UiContext {
    AppConfig   config{};
    UserStats   stats{};
    InputState  input{};
    std::string storage_root = storage::kDefaultRoot;

    bool        should_exit   = false;
    bool        ptmu_ready    = false;
    bool        dirty_save    = false;
    uint32_t    frame_tick    = 0;
    uint8_t     battery_level = 5;
    bool        charging      = false;
    int         clock_hour    = 12;
    int         clock_min     = 0;

    // Live ECG playback clock (seconds) & beat pulse flash
    double      sim_time      = 0.0;
    bool        frozen        = false;
    int         pulse_flash   = 0;
    int64_t     last_sec_tick = 0;

    // Navigation
    MainTab     active_tab    = MainTab::Library;
    UiModal     modal         = UiModal::None;
    int         modal_cursor  = 0;
    int         modal_scroll  = 0;

    // Tab 1: Basics
    int         basics_cursor = 0;
    int         basics_scroll = 0;
    bool        basics_detail = false;

    // Tab 2: Library (52 patterns across 9 categories + All + Favorites)
    int         lib_cat       = -1; // -1 = Tümü, -2 = Favoriler, 0..8 = EcgCategory
    int         lib_cursor    = 0;
    int         lib_scroll    = 0;
    bool        lib_12lead    = false;
    bool        lib_show_info = false;
    LeadId      lib_lead      = LeadId::II;
    size_t      active_pat_idx = 0;

    // Tab 3: Quiz
    QuizSession quiz{};
    int         quiz_menu_cursor = 0;

    // Tab 4: Tools
    ToolSubMode   tool_mode    = ToolSubMode::Sandbox;
    int           tool_cursor  = 0;
    SandboxParams sandbox{};
    int           axis_i_sign   = 1;   // -1, 0, +1
    int           axis_avf_sign = 1;   // -1, 0, +1
    int           qtc_qt_ms     = 410;
    int           qtc_bpm       = 72;

    // Caliper & Global Search
    CaliperState        caliper{};
    std::string         search_query;
    std::vector<size_t> search_hits;

    std::string toast_msg;
    uint32_t    toast_frames = 0;

    void show_toast(const std::string& msg) {
        toast_msg    = msg;
        toast_frames = 110;
    }

    const EcgPattern& current_display_pattern() const noexcept {
        if (active_tab == MainTab::Basics) {
            const auto& fc = kFundamentals[static_cast<size_t>(basics_cursor) % kFundamentalCount];
            if (const auto* p = find_pattern_by_id(fc.demo_pattern_id)) return *p;
        }
        if (active_tab == MainTab::Quiz && quiz.active) {
            if (const auto* p = find_pattern_by_id(quiz.current.correct_id)) return *p;
        }
        if (active_tab == MainTab::Tools && tool_mode == ToolSubMode::Sandbox) {
            return kEcgCatalog[0]; // Driven live by sandbox params!
        }
        return get_pattern_by_index(active_pat_idx);
    }

    bool current_use_12lead() const noexcept {
        if (modal == UiModal::Caliper) return false; // Always single crisp strip when measuring with Caliper!
        if (active_tab == MainTab::Basics) {
            return kFundamentals[static_cast<size_t>(basics_cursor) % kFundamentalCount].show_12lead;
        }
        if (active_tab == MainTab::Quiz && quiz.active) {
            return quiz.current.force_12lead && !lib_12lead ? true : lib_12lead;
        }
        if (active_tab == MainTab::Tools) return false;
        return lib_12lead;
    }

    LeadId current_lead() const noexcept {
        if (active_tab == MainTab::Library) return lib_lead;
        return current_display_pattern().showcase_lead;
    }
};

namespace app_ui {

inline const char* urgency_name_tr(Urgency u) noexcept {
    if (u == Urgency::Critical) return "ACİL";
    if (u == Urgency::Caution)  return "DİKKAT";
    return "NORMAL";
}

inline Color urgency_color(Urgency u, const ThemeTokens& t) noexcept {
    if (u == Urgency::Critical) return t.danger;
    if (u == Urgency::Caution)  return t.warn;
    return t.ok;
}

inline const char* gain_label(uint8_t g) noexcept {
    if (g == 0) return "5 mm/mV";
    if (g == 2) return "20 mm/mV";
    return "10 mm/mV";
}

void init(UiContext& ctx, const std::string& root_dir);
void shutdown(UiContext& ctx);
void on_suspend(UiContext& ctx);
void update(UiContext& ctx);
void render_top(const UiContext& ctx, int stereo_px = 0);
void render_bottom(const UiContext& ctx);

} // namespace app_ui
} // namespace ekg3ds
