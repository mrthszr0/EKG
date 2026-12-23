#include "app_ui.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <string>
#include <vector>

#ifdef __3DS__
#include <3ds.h>
#else
#define KEY_A      (1u << 0)
#define KEY_B      (1u << 1)
#define KEY_SELECT (1u << 2)
#define KEY_START  (1u << 3)
#define KEY_DRIGHT (1u << 4)
#define KEY_DLEFT  (1u << 5)
#define KEY_DUP    (1u << 6)
#define KEY_DDOWN  (1u << 7)
#define KEY_R      (1u << 8)
#define KEY_L      (1u << 9)
#define KEY_X      (1u << 10)
#define KEY_Y      (1u << 11)
#define KEY_ZL     (1u << 14)
#define KEY_ZR     (1u << 15)
#endif

namespace ekg3ds {
namespace app_ui {

namespace {

constexpr int kRowH       = 38;
constexpr int kRowStep    = 40;
constexpr int kListY      = 54;
constexpr int kVisRows    = 3;

void poll_telemetry(UiContext& ctx) {
    std::time_t now = std::time(nullptr);
    std::tm* lt = std::localtime(&now);
    if (lt) {
        ctx.clock_hour = lt->tm_hour;
        ctx.clock_min  = lt->tm_min;
    }
#ifdef __3DS__
    if (ctx.ptmu_ready) {
        u8 lvl = 5, chg = 0;
        if (R_SUCCEEDED(PTMU_GetBatteryLevel(&lvl))) ctx.battery_level = lvl;
        if (R_SUCCEEDED(PTMU_GetBatteryChargeState(&chg))) ctx.charging = (chg != 0);
    }
#endif
}

void save_if_dirty(UiContext& ctx) {
    if (ctx.dirty_save) {
        storage::save_all(ctx.config, ctx.stats, ctx.storage_root);
        ctx.dirty_save = false;
    }
}

std::vector<size_t> filtered_library(const UiContext& ctx) {
    if (ctx.lib_cat == -2) {
        std::vector<size_t> favs;
        for (size_t i = 0; i < kCatalogSize; ++i) {
            if (ctx.stats.is_favorite(kEcgCatalog[i].id)) favs.push_back(i);
        }
        return favs;
    }
    return patterns_in_category(ctx.lib_cat);
}

const char* lib_cat_label(int cat) noexcept {
    if (cat == -1) return "Tümü (52)";
    if (cat == -2) return "Favoriler";
    return category_name_tr(static_cast<EcgCategory>(cat));
}

void sync_library_selection(UiContext& ctx) {
    auto list = filtered_library(ctx);
    int cnt = static_cast<int>(list.size());
    if (cnt == 0) {
        ctx.lib_cursor = 0;
        ctx.lib_scroll = 0;
        return;
    }
    if (ctx.lib_cursor >= cnt) ctx.lib_cursor = cnt - 1;
    if (ctx.lib_cursor < 0)    ctx.lib_cursor = 0;
    if (ctx.lib_scroll > ctx.lib_cursor) ctx.lib_scroll = ctx.lib_cursor;
    if (ctx.lib_cursor >= ctx.lib_scroll + kVisRows) ctx.lib_scroll = ctx.lib_cursor - (kVisRows - 1);
    if (ctx.lib_scroll < 0) ctx.lib_scroll = 0;

    size_t new_idx = list[static_cast<size_t>(ctx.lib_cursor)];
    if (new_idx != ctx.active_pat_idx) {
        ctx.active_pat_idx = new_idx;
        ctx.lib_lead = kEcgCatalog[new_idx].showcase_lead;
    }
}

void open_caliper(UiContext& ctx) {
    ctx.frozen = true;
    ctx.caliper.active_h = 0;
    ctx.modal = UiModal::Caliper;
}

void open_search(UiContext& ctx, bool prompt_now) {
    ctx.modal        = UiModal::GlobalSearch;
    ctx.modal_cursor = 0;
    ctx.modal_scroll = 0;
    if (prompt_now) {
        std::string q;
        if (input::swkbd_prompt("EKG ara (örn. STEMI, AF, Brugada, blok...)", ctx.search_query, q, 48)) {
            ctx.search_query = q;
        }
    }
    ctx.search_hits = search::query_catalog(ctx.search_query);
}

void jump_to_pattern(UiContext& ctx, size_t cat_idx) {
    if (cat_idx >= kCatalogSize) return;
    ctx.active_tab     = MainTab::Library;
    ctx.lib_cat        = -1;
    ctx.lib_cursor     = static_cast<int>(cat_idx);
    ctx.lib_scroll     = std::max(0, ctx.lib_cursor - 1);
    ctx.active_pat_idx = cat_idx;
    ctx.lib_lead       = kEcgCatalog[cat_idx].showcase_lead;
    ctx.lib_12lead     = kEcgCatalog[cat_idx].prefer_12lead;
    ctx.lib_show_info  = true;
    ctx.modal          = UiModal::None;
    sync_library_selection(ctx);
}

// ---- Modal Updaters ----
void update_settings_modal(UiContext& ctx) {
    constexpr int kCount = 8;
    constexpr int kVis   = 6;
    const InputState& in = ctx.input;
    if (in.down & (KEY_B | KEY_START)) { save_if_dirty(ctx); ctx.modal = UiModal::None; return; }
    if ((in.repeat & KEY_DDOWN) && ctx.modal_cursor + 1 < kCount) { ++ctx.modal_cursor; audio::play_tick(ctx.config.sound_enabled); }
    if ((in.repeat & KEY_DUP)   && ctx.modal_cursor > 0)          { --ctx.modal_cursor; audio::play_tick(ctx.config.sound_enabled); }
    if (ctx.modal_cursor < ctx.modal_scroll) ctx.modal_scroll = ctx.modal_cursor;
    if (ctx.modal_cursor >= ctx.modal_scroll + kVis) ctx.modal_scroll = ctx.modal_cursor - (kVis - 1);

    int dir = (in.down & (KEY_A | KEY_DRIGHT)) ? 1 : ((in.down & KEY_DLEFT) ? -1 : 0);
    if (in.touch_up) {
        Rect r_back{8, 4, 52, 20};
        if (r_back.contains(in.last_tx, in.last_ty)) { save_if_dirty(ctx); ctx.modal = UiModal::None; return; }
        for (int v = 0; v < kVis; ++v) {
            int idx = ctx.modal_scroll + v;
            if (idx >= kCount) break;
            Rect rr{14, 32 + v * 31, 292, 27};
            if (rr.contains(in.last_tx, in.last_ty)) { ctx.modal_cursor = idx; dir = 1; break; }
        }
    }
    if (dir != 0) {
        audio::play_tick(ctx.config.sound_enabled);
        if (ctx.modal_cursor == 0) {
            int tm = (static_cast<int>(ctx.config.theme) + (dir > 0 ? 1 : (kThemeCount - 1))) % kThemeCount;
            ctx.config.theme = static_cast<ThemeMode>(tm);
            ctx.dirty_save = true;
        } else if (ctx.modal_cursor == 1) {
            ctx.config.speed_50mm = !ctx.config.speed_50mm;
            ctx.dirty_save = true;
        } else if (ctx.modal_cursor == 2) {
            ctx.config.gain_idx = static_cast<uint8_t>((ctx.config.gain_idx + (dir > 0 ? 1 : 2)) % 3);
            ctx.dirty_save = true;
        } else if (ctx.modal_cursor == 3) {
            ctx.config.monitor_beep = !ctx.config.monitor_beep;
            ctx.dirty_save = true;
        } else if (ctx.modal_cursor == 4) {
            ctx.config.sound_enabled = !ctx.config.sound_enabled;
            ctx.dirty_save = true;
        } else if (ctx.modal_cursor == 5) {
            ctx.config.depth_3d = !ctx.config.depth_3d;
            ctx.dirty_save = true;
        } else if (ctx.modal_cursor == 6) {
            ctx.stats = UserStats{};
            ctx.dirty_save = true;
            ctx.show_toast("Quiz istatistikleri sıfırlandı.");
        } else if (ctx.modal_cursor == 7) {
            save_if_dirty(ctx);
            ctx.should_exit = true;
        }
        save_if_dirty(ctx);
    }
}

void update_search_modal(UiContext& ctx) {
    const InputState& in = ctx.input;
    if (in.down & KEY_B) { ctx.modal = UiModal::None; return; }
    if (in.down & KEY_X) {
        audio::play_tick(ctx.config.sound_enabled);
        std::string q;
        if (input::swkbd_prompt("EKG ara (örn. STEMI, AF, Brugada, blok...)", ctx.search_query, q, 48)) {
            ctx.search_query = q;
            ctx.search_hits  = search::query_catalog(ctx.search_query);
            ctx.modal_cursor = 0;
            ctx.modal_scroll = 0;
        }
        return;
    }

    int cnt = static_cast<int>(ctx.search_hits.size());
    if (ctx.modal_cursor >= cnt) ctx.modal_cursor = std::max(0, cnt - 1);
    if ((in.repeat & KEY_DDOWN) && ctx.modal_cursor + 1 < cnt) { ++ctx.modal_cursor; audio::play_tick(ctx.config.sound_enabled); }
    if ((in.repeat & KEY_DUP)   && ctx.modal_cursor > 0)       { --ctx.modal_cursor; audio::play_tick(ctx.config.sound_enabled); }
    if (ctx.modal_cursor < ctx.modal_scroll) ctx.modal_scroll = ctx.modal_cursor;
    if (ctx.modal_cursor >= ctx.modal_scroll + 4) ctx.modal_scroll = ctx.modal_cursor - 3;

    if (cnt > 0) {
        ctx.active_pat_idx = ctx.search_hits[static_cast<size_t>(ctx.modal_cursor)];
    }

    if ((in.down & KEY_A) && cnt > 0) {
        audio::play_confirm(ctx.config.sound_enabled);
        jump_to_pattern(ctx, ctx.search_hits[static_cast<size_t>(ctx.modal_cursor)]);
        return;
    }
    if (in.touch_up) {
        Rect r_back{8, 4, 52, 20};
        Rect r_box{64, 4, 248, 20};
        if (r_back.contains(in.last_tx, in.last_ty)) { ctx.modal = UiModal::None; return; }
        if (r_box.contains(in.last_tx, in.last_ty)) {
            audio::play_tick(ctx.config.sound_enabled);
            std::string q;
            if (input::swkbd_prompt("EKG ara...", ctx.search_query, q, 48)) {
                ctx.search_query = q;
                ctx.search_hits  = search::query_catalog(ctx.search_query);
                ctx.modal_cursor = 0;
                ctx.modal_scroll = 0;
            }
            return;
        }
        for (int v = 0; v < 4; ++v) {
            int idx = ctx.modal_scroll + v;
            if (idx >= cnt) break;
            Rect rr{10, 32 + v * 44, 300, 38};
            if (rr.contains(in.last_tx, in.last_ty)) {
                if (ctx.modal_cursor == idx) {
                    audio::play_confirm(ctx.config.sound_enabled);
                    jump_to_pattern(ctx, ctx.search_hits[static_cast<size_t>(idx)]);
                } else {
                    ctx.modal_cursor = idx;
                    audio::play_tick(ctx.config.sound_enabled);
                }
                break;
            }
        }
    }
}

void update_caliper_modal(UiContext& ctx) {
    const InputState& in = ctx.input;
    if (in.down & (KEY_B | KEY_Y)) { ctx.modal = UiModal::None; return; }
    if (in.down & (KEY_L | KEY_R | KEY_A)) {
        ctx.caliper.active_h = 1 - ctx.caliper.active_h;
        audio::play_tick(ctx.config.sound_enabled);
    }
    int& cur_x = (ctx.caliper.active_h == 0) ? ctx.caliper.x1 : ctx.caliper.x2;
    if (in.repeat & KEY_DLEFT)  cur_x = std::max(34,  cur_x - 2);
    if (in.repeat & KEY_DRIGHT) cur_x = std::min(388, cur_x + 2);
    if (in.down & KEY_X) {
        ctx.config.speed_50mm = !ctx.config.speed_50mm;
        ctx.dirty_save = true;
        audio::play_tick(ctx.config.sound_enabled);
    }

    // Smooth Stylus Drag Pad on Bottom Screen maps directly onto Top Screen ECG strip!
    Rect pad{12, 62, 296, 104};
    if (in.touch_held && pad.contains(in.touch_x, in.touch_y)) {
        int mapped_x = 34 + ((in.touch_x - pad.x) * (388 - 34)) / pad.w;
        mapped_x = std::clamp(mapped_x, 34, 388);
        if (in.touch_down) {
            // Automatically grab whichever marker is closer to stylus!
            if (std::abs(mapped_x - ctx.caliper.x1) <= std::abs(mapped_x - ctx.caliper.x2)) {
                ctx.caliper.active_h = 0;
            } else {
                ctx.caliper.active_h = 1;
            }
        }
        if (ctx.caliper.active_h == 0) ctx.caliper.x1 = mapped_x;
        else ctx.caliper.x2 = mapped_x;
    }

    if (in.touch_up) {
        Rect r_m1{12,  32, 92,  24};
        Rect r_m2{110, 32, 92,  24};
        Rect r_sp{208, 32, 100, 24};
        Rect r_cl{80, 178, 160, 32};
        if (r_m1.contains(in.last_tx, in.last_ty)) { ctx.caliper.active_h = 0; audio::play_tick(ctx.config.sound_enabled); }
        if (r_m2.contains(in.last_tx, in.last_ty)) { ctx.caliper.active_h = 1; audio::play_tick(ctx.config.sound_enabled); }
        if (r_sp.contains(in.last_tx, in.last_ty)) { ctx.config.speed_50mm = !ctx.config.speed_50mm; audio::play_tick(ctx.config.sound_enabled); }
        if (r_cl.contains(in.last_tx, in.last_ty)) { ctx.modal = UiModal::None; audio::play_tick(ctx.config.sound_enabled); }
    }
}

// ---- Renderers ----
void render_header(const UiContext& ctx, const ThemeTokens& t) {
    ui::fill_rect(0, 0, theme::kBottomWidth, theme::kHeaderHeight, t.surface);
    ui::hline(0, theme::kHeaderHeight - 1, theme::kBottomWidth, t.border);

    const char* title = "EKG Kütüphanesi";
    if (ctx.active_tab == MainTab::Basics) title = ctx.basics_detail ? "Temel Kart Detayı" : "Temel EKG Rehberi";
    else if (ctx.active_tab == MainTab::Quiz) title = ctx.quiz.active ? "EKG Okuma Quiz" : "Quiz Oyun Modları";
    else if (ctx.active_tab == MainTab::Tools) title = "Klinik Lab & Araçlar";
    font::draw_line(title, 10.0f, 6.0f, 0.68f, true, t.text_primary, font::Align::Left, 176.0f);

    // Quick Header Buttons: [Bip] [Ara] [Ayar]
    ui::draw_card(192, 3, 36, 20, ctx.config.monitor_beep ? t.accent : t.border,
                  ctx.config.monitor_beep ? t.accent_subtle : t.bg, t.surface);
    font::draw_line("Bip", 210.0f, 6.0f, 0.52f, ctx.config.monitor_beep,
                    ctx.config.monitor_beep ? t.accent : t.text_muted, font::Align::Center, 32.0f);

    ui::draw_card(232, 3, 38, 20, t.border, t.bg, t.surface);
    font::draw_line("Ara", 251.0f, 6.0f, 0.52f, true, t.text_secondary, font::Align::Center, 34.0f);

    ui::draw_card(274, 3, 40, 20, t.border, t.bg, t.surface);
    font::draw_line("Ayar", 294.0f, 6.0f, 0.52f, true, t.text_secondary, font::Align::Center, 36.0f);
}

void render_tab_bar(const UiContext& ctx, const ThemeTokens& t) {
    const int y = theme::kBottomHeight - theme::kTabBarHeight;
    ui::fill_rect(0, y, theme::kBottomWidth, theme::kTabBarHeight, t.surface);
    ui::hline(0, y, theme::kBottomWidth, t.border);

    static constexpr const char* kTabs[kMainTabCount] = {"Temel", "Kütüphane", "Quiz", "Araçlar"};
    const int tw = theme::kBottomWidth / kMainTabCount;
    for (int i = 0; i < kMainTabCount; ++i) {
        bool act = (static_cast<int>(ctx.active_tab) == i);
        int x = i * tw;
        if (act) ui::fill_rect(x + 8, y, tw - 16, 3, t.accent);
        font::draw_line(kTabs[i], static_cast<float>(x + tw / 2), static_cast<float>(y + 8),
                        0.64f, act, act ? t.accent : t.text_secondary, font::Align::Center, static_cast<float>(tw - 4));
    }
}

void render_basics_tab(const UiContext& ctx, const ThemeTokens& t) {
    if (ctx.basics_detail) {
        const auto& fc = kFundamentals[static_cast<size_t>(ctx.basics_cursor) % kFundamentalCount];
        ui::draw_card(8, 30, 56, 20, t.border, t.surface, t.bg);
        font::draw_line("← Liste", 36.0f, 34.0f, 0.54f, true, t.text_primary, font::Align::Center, 52.0f);

        font::draw_line(fc.title, 154.0f, 34.0f, 0.58f, true, t.accent, font::Align::Center, 168.0f);

        Color ink = theme::ink_on_accent(t.mode);
        ui::draw_card(242, 30, 70, 20, t.accent, t.accent, t.bg);
        font::draw_line("Örneği Aç", 277.0f, 34.0f, 0.52f, true, ink, font::Align::Center, 66.0f);

        ui::draw_card(8, 54, 304, 148, t.border, t.surface, t.bg);
        float y = 62.0f;
        for (int i = 0; i < 4; ++i) {
            ui::fill_rect(16, static_cast<int>(y + 4), 4, 4, t.accent);
            float h = font::draw_wrapped(fc.points[i], 26.0f, y, 276.0f, 56.0f, 198.0f, 0.58f, false, t.text_primary);
            y += h + 5.0f;
        }
        return;
    }

    // 7 concise topic cards (4 visible at once, zero clutter!)
    int vis_rows = 4;
    int cnt = static_cast<int>(kFundamentalCount);
    for (int v = 0; v < vis_rows; ++v) {
        int idx = ctx.basics_scroll + v;
        if (idx >= cnt) break;
        const auto& fc = kFundamentals[static_cast<size_t>(idx)];
        int y = 32 + v * 41;
        bool sel = (idx == ctx.basics_cursor);

        ui::draw_card(8, y, 304, 37, sel ? t.accent : t.border, sel ? t.surface_alt : t.surface, t.bg);
        ui::draw_card(14, y + 9, 54, 19, t.accent, t.accent_subtle, sel ? t.surface_alt : t.surface);
        font::draw_line(fc.badge, 41.0f, static_cast<float>(y + 12), 0.48f, true, t.accent, font::Align::Center, 50.0f);

        font::draw_line(fc.title, 74.0f, static_cast<float>(y + 5), 0.64f, sel, t.text_primary, font::Align::Left, 214.0f);
        font::draw_line(fc.subtitle, 74.0f, static_cast<float>(y + 20), 0.50f, false, t.text_muted, font::Align::Left, 214.0f);
        font::draw_line("→", 304.0f, static_cast<float>(y + 11), 0.64f, true, t.accent, font::Align::Right, 16.0f);
    }

    int track_h = vis_rows * 41 - 4;
    int thumb_h = (track_h * vis_rows) / cnt;
    int thumb_y = 32 + ((track_h - thumb_h) * ctx.basics_scroll) / std::max(1, cnt - vis_rows);
    ui::fill_rect(315, thumb_y, 2, thumb_h, t.border_strong);

    font::draw_line("A / Dokun: Kısa Özet Kartını Aç   Üst ekran canlı demo gösterir",
                    160.0f, 197.0f, 0.48f, false, t.text_muted, font::Align::Center, 308.0f);
}

void render_library_tab(const UiContext& ctx, const ThemeTokens& t) {
    const EcgPattern& pat = get_pattern_by_index(ctx.active_pat_idx);

    if (ctx.lib_show_info) {
        // Concise Clinical Pocket Card + 12-Lead Selector
        ui::draw_card(8,   30, 56, 20, t.border, t.surface, t.bg);
        font::draw_line("← Liste", 36.0f, 34.0f, 0.54f, true, t.text_primary, font::Align::Center, 52.0f);

        ui::draw_card(68,  30, 56, 20, ctx.frozen ? t.warn : t.border, ctx.frozen ? t.surface_alt : t.surface, t.bg);
        font::draw_line(ctx.frozen ? "Oynat" : "Dondur", 96.0f, 34.0f, 0.52f, ctx.frozen, ctx.frozen ? t.warn : t.text_primary, font::Align::Center, 52.0f);

        ui::draw_card(128, 30, 58, 20, ctx.lib_12lead ? t.accent : t.border, ctx.lib_12lead ? t.accent_subtle : t.surface, t.bg);
        font::draw_line(ctx.lib_12lead ? "Tek Şerit" : "12-Der", 157.0f, 34.0f, 0.52f, true, ctx.lib_12lead ? t.accent : t.text_primary, font::Align::Center, 54.0f);

        ui::draw_card(190, 30, 58, 20, t.border, t.surface, t.bg);
        font::draw_line("Pergel", 219.0f, 34.0f, 0.52f, true, t.ecg_caliper, font::Align::Center, 54.0f);

        bool fav = ctx.stats.is_favorite(pat.id);
        ui::draw_card(252, 30, 60, 20, fav ? t.accent : t.border, fav ? t.accent_subtle : t.surface, t.bg);
        font::draw_line(fav ? "✓ Favori" : "Favori", 282.0f, 34.0f, 0.52f, fav, fav ? t.accent : t.text_secondary, font::Align::Center, 56.0f);

        // Concise 3-item Clinical Pocket Card
        ui::draw_card(8, 54, 304, 102, t.border, t.surface, t.bg);
        Color uc = urgency_color(pat.urgency, t);
        ui::fill_rect(9, 57, 3, 96, uc);

        font::draw_line("TANI KRİTERİ", 18.0f, 59.0f, 0.48f, true, t.accent, font::Align::Left, 120.0f);
        font::draw_wrapped(pat.criteria, 18.0f, 70.0f, 286.0f, 68.0f, 96.0f, 0.54f, false, t.text_primary);

        font::draw_line("GÖRSEL İPUCU", 18.0f, 95.0f, 0.48f, true, t.warn, font::Align::Left, 120.0f);
        font::draw_wrapped(pat.clue, 18.0f, 106.0f, 286.0f, 104.0f, 128.0f, 0.52f, false, t.text_secondary);

        font::draw_line("KLİNİK YAKLAŞIM", 18.0f, 127.0f, 0.48f, true, uc, font::Align::Left, 120.0f);
        font::draw_wrapped(pat.action, 18.0f, 138.0f, 286.0f, 136.0f, 155.0f, 0.52f, true, t.text_primary);

        // Quick 12-Lead Selector Strip (2 rows of 6 leads: I..aVF and V1..V6)
        for (int i = 0; i < 12; ++i) {
            int row = i / 6;
            int col = i % 6;
            int lx = 8 + col * 51;
            int ly = 160 + row * 22;
            bool act = (!ctx.lib_12lead && static_cast<int>(ctx.lib_lead) == i);
            ui::draw_card(lx, ly, 49, 19, act ? t.accent : t.border, act ? t.accent_subtle : t.surface, t.bg);
            font::draw_line(lead_name(static_cast<LeadId>(i)), static_cast<float>(lx + 24), static_cast<float>(ly + 3),
                            0.52f, act, act ? t.accent : t.text_secondary, font::Align::Center, 44.0f);
        }
        return;
    }

    // Library Sub-bar: [Kategori] + [Dondur] + [12-Der] + [Pergel]
    ui::draw_card(8,   30, 122, 20, t.accent, t.accent_subtle, t.bg);
    char catlbl[32];
    std::snprintf(catlbl, sizeof(catlbl), "← %s →", lib_cat_label(ctx.lib_cat));
    font::draw_line(catlbl, 69.0f, 34.0f, 0.52f, true, t.accent, font::Align::Center, 116.0f);

    ui::draw_card(134, 30, 56, 20, ctx.frozen ? t.warn : t.border, ctx.frozen ? t.surface_alt : t.surface, t.bg);
    font::draw_line(ctx.frozen ? "Oynat" : "Dondur", 162.0f, 34.0f, 0.52f, ctx.frozen, ctx.frozen ? t.warn : t.text_primary, font::Align::Center, 52.0f);

    ui::draw_card(194, 30, 58, 20, ctx.lib_12lead ? t.accent : t.border, ctx.lib_12lead ? t.accent_subtle : t.surface, t.bg);
    font::draw_line(ctx.lib_12lead ? "Şerit" : "12-Der", 223.0f, 34.0f, 0.52f, true, ctx.lib_12lead ? t.accent : t.text_primary, font::Align::Center, 54.0f);

    ui::draw_card(256, 30, 56, 20, t.border, t.surface, t.bg);
    font::draw_line("Pergel", 284.0f, 34.0f, 0.52f, true, t.ecg_caliper, font::Align::Center, 52.0f);

    auto list = filtered_library(ctx);
    int cnt = static_cast<int>(list.size());
    if (cnt == 0) {
        font::draw_line("Bu kategoride kayıt yok.", 160.0f, 114.0f, 0.66f, false, t.text_muted, font::Align::Center, 280.0f);
        font::draw_line("←/→ ile kategori değiştir.", 160.0f, 194.0f, 0.50f, false, t.text_muted, font::Align::Center, 300.0f);
        return;
    }

    for (int v = 0; v < kVisRows; ++v) {
        int idx = ctx.lib_scroll + v;
        if (idx >= cnt) break;
        const auto& p = kEcgCatalog[list[static_cast<size_t>(idx)]];
        int y = kListY + v * kRowStep;
        bool sel = (idx == ctx.lib_cursor);
        Color uc = urgency_color(p.urgency, t);

        ui::draw_card(8, y, 304, kRowH, sel ? t.accent : t.border, sel ? t.surface_alt : t.surface, t.bg);
        ui::fill_rect(9, y + 4, 3, kRowH - 8, uc);

        bool fav = ctx.stats.is_favorite(p.id);
        ui::draw_star(17, y + 14, fav, fav ? t.warn : t.border_strong, sel ? t.surface_alt : t.surface);

        font::draw_line(p.name_tr, 32.0f, static_cast<float>(y + 5), 0.66f, sel, t.text_primary, font::Align::Left, 210.0f);
        char sub[48];
        std::snprintf(sub, sizeof(sub), "%s · %s", category_name_tr(p.category), p.prefer_12lead ? "12-Der Önerilir" : lead_name(p.showcase_lead));
        font::draw_line(sub, 32.0f, static_cast<float>(y + 21), 0.50f, false, t.text_muted, font::Align::Left, 200.0f);

        char rb[24];
        if (p.bpm > 0) std::snprintf(rb, sizeof(rb), "%u/dk", static_cast<unsigned>(p.bpm));
        else std::snprintf(rb, sizeof(rb), "%s", p.short_code);
        font::draw_line(rb, 304.0f, static_cast<float>(y + 11), 0.60f, true, uc, font::Align::Right, 60.0f);
    }

    if (cnt > kVisRows) {
        int track_h = kVisRows * kRowStep - 2;
        int thumb_h = std::max(14, (track_h * kVisRows) / cnt);
        int thumb_y = kListY + ((track_h - thumb_h) * ctx.lib_scroll) / (cnt - kVisRows);
        ui::fill_rect(315, thumb_y, 2, thumb_h, t.border_strong);
    }

    font::draw_line("A: Kriter Kartı   ←/→: Kategori   L: Dondur   R: 12-Der   Y: Pergel",
                    160.0f, 195.0f, 0.47f, false, t.text_muted, font::Align::Center, 308.0f);
}

void render_quiz_tab(const UiContext& ctx, const ThemeTokens& t) {
    if (!ctx.quiz.active) {
        // Quiz Hub: Stats strip + 4 Game Modes
        ui::draw_card(8, 30, 304, 24, t.border, t.surface, t.bg);
        uint32_t acc = (ctx.stats.total_answered > 0) ? ((ctx.stats.total_correct * 100u) / ctx.stats.total_answered) : 0u;
        char stbuf[72];
        std::snprintf(stbuf, sizeof(stbuf), "Doğruluk: %%%u (%u/%u)  ·  Seri: %u  ·  Acil Rekor: %u",
                      static_cast<unsigned>(acc),
                      static_cast<unsigned>(ctx.stats.total_correct),
                      static_cast<unsigned>(ctx.stats.total_answered),
                      static_cast<unsigned>(ctx.stats.best_streak),
                      static_cast<unsigned>(ctx.stats.best_arcade_score));
        font::draw_line(stbuf, 160.0f, 36.0f, 0.50f, true, t.accent, font::Align::Center, 294.0f);

        struct ModeCard { const char* title; const char* sub; Color clr; };
        ModeCard cards[4] = {
            {"Klasik Ritim Tanı (10 Soru)",     "Tüm 52 EKG havuzu · Akıllı çeldiriciler", t.accent},
            {"Acil Nöbet Modu (90 sn · 3 Can)", "Kritik acil EKG'ler · Hız & kombo rekoru!", t.danger},
            {"12-Derivasyon Lokalizasyon",      "STEMI duvarları, dal blokları, Brugada, PE", t.warn},
            {"Zayıf Nokta Antrenmanı",          "En çok yanlış yaptığın EKG'lere odaklan", t.ok}
        };

        for (int i = 0; i < 4; ++i) {
            int y = 58 + i * 36;
            bool sel = (ctx.quiz_menu_cursor == i);
            ui::draw_card(8, y, 304, 33, sel ? cards[i].clr : t.border, sel ? t.surface_alt : t.surface, t.bg);
            ui::fill_rect(9, y + 4, 3, 25, cards[i].clr);
            font::draw_line(cards[i].title, 20.0f, static_cast<float>(y + 4), 0.62f, true, t.text_primary, font::Align::Left, 240.0f);
            font::draw_line(cards[i].sub,   20.0f, static_cast<float>(y + 18), 0.48f, false, t.text_muted, font::Align::Left, 248.0f);
            font::draw_line("Başla →", 304.0f, static_cast<float>(y + 9), 0.54f, true, cards[i].clr, font::Align::Right, 58.0f);
        }
        return;
    }

    if (ctx.quiz.finished) {
        ui::draw_card(16, 42, 288, 108, t.accent, t.surface, t.bg);
        font::draw_line("Oturum Tamamlandı!", 160.0f, 56.0f, 0.84f, true, t.accent, font::Align::Center, 260.0f);
        char s1[64], s2[64];
        std::snprintf(s1, sizeof(s1), "Toplam Skor: %u puan", static_cast<unsigned>(ctx.quiz.score));
        std::snprintf(s2, sizeof(s2), "Doğru: %u / %d  ·  En İyi Seri: %u",
                      static_cast<unsigned>(ctx.quiz.correct_count),
                      ctx.quiz.question_num,
                      static_cast<unsigned>(ctx.stats.best_streak));
        font::draw_line(s1, 160.0f, 88.0f, 0.72f, true, t.text_primary, font::Align::Center, 260.0f);
        font::draw_line(s2, 160.0f, 114.0f, 0.58f, false, t.text_secondary, font::Align::Center, 260.0f);

        Color ink = theme::ink_on_accent(t.mode);
        ui::draw_card(16,  164, 138, 34, t.accent, t.accent, t.bg);
        font::draw_line("Tekrar Oyna (A)", 85.0f, 174.0f, 0.62f, true, ink, font::Align::Center, 130.0f);
        ui::draw_card(166, 164, 138, 34, t.border, t.surface, t.bg);
        font::draw_line("Menüye Dön (B)", 235.0f, 174.0f, 0.62f, false, t.text_secondary, font::Align::Center, 130.0f);
        return;
    }

    // Active Question Controls Bar
    ui::draw_card(8,   30, 68, 20, ctx.frozen ? t.warn : t.border, ctx.frozen ? t.surface_alt : t.surface, t.bg);
    font::draw_line(ctx.frozen ? "Oynat" : "Dondur", 42.0f, 34.0f, 0.52f, ctx.frozen, ctx.frozen ? t.warn : t.text_primary, font::Align::Center, 64.0f);

    bool is12 = ctx.current_use_12lead();
    ui::draw_card(80,  30, 76, 20, is12 ? t.accent : t.border, is12 ? t.accent_subtle : t.surface, t.bg);
    font::draw_line(is12 ? "Tek Şerit" : "12-Deriv.", 118.0f, 34.0f, 0.52f, true, is12 ? t.accent : t.text_primary, font::Align::Center, 72.0f);

    ui::draw_card(160, 30, 74, 20, t.border, t.surface, t.bg);
    font::draw_line("Pergel (Y)", 197.0f, 34.0f, 0.52f, true, t.ecg_caliper, font::Align::Center, 70.0f);

    ui::draw_card(238, 30, 74, 20, t.border, t.surface, t.bg);
    font::draw_line("Bitir (B)", 275.0f, 34.0f, 0.52f, false, t.text_secondary, font::Align::Center, 70.0f);

    // 4 Big Answer Options
    static constexpr const char* kLetters[4] = {"A", "B", "C", "D"};
    for (int i = 0; i < 4; ++i) {
        int y = 55 + i * 33;
        const EcgPattern* opt = find_pattern_by_id(ctx.quiz.current.option_ids[static_cast<size_t>(i)]);
        if (!opt) continue;

        Color bdr = t.border;
        Color fl  = t.surface;
        Color txt = t.text_primary;

        if (ctx.quiz.answered) {
            if (i == ctx.quiz.current.correct_slot) {
                bdr = t.ok; fl = blend_color(t.surface, t.ok, 55); txt = t.ok;
            } else if (i == ctx.quiz.picked_slot) {
                bdr = t.danger; fl = blend_color(t.surface, t.danger, 55); txt = t.danger;
            }
        } else if (ctx.quiz_menu_cursor == i) {
            bdr = t.accent; fl = t.surface_alt;
        }

        ui::draw_card(8, y, 304, 30, bdr, fl, t.bg);
        ui::draw_card(14, y + 6, 18, 18, bdr, t.bg, fl);
        font::draw_line(kLetters[i], 23.0f, static_cast<float>(y + 8), 0.56f, true, txt, font::Align::Center, 16.0f);
        font::draw_line(opt->name_tr, 38.0f, static_cast<float>(y + 7), 0.62f, true, txt, font::Align::Left, 266.0f);
    }

    if (ctx.quiz.answered) {
        Color ink = theme::ink_on_accent(t.mode);
        ui::draw_card(48, 188, 224, 20, t.accent, t.accent, t.bg);
        font::draw_line("Sonraki Soru → (A / Dokun)", 160.0f, 191.0f, 0.56f, true, ink, font::Align::Center, 214.0f);
    } else {
        font::draw_line("Dokun veya ↑/↓ + A ile cevapla", 160.0f, 193.0f, 0.50f, false, t.text_muted, font::Align::Center, 300.0f);
    }
}

void render_tools_tab(const UiContext& ctx, const ThemeTokens& t) {
    bool m0 = (ctx.tool_mode == ToolSubMode::Sandbox);
    bool m1 = (ctx.tool_mode == ToolSubMode::Axis);
    bool m2 = (ctx.tool_mode == ToolSubMode::Qtc);

    Color ink = theme::ink_on_accent(t.mode);
    ui::draw_card(8,   30, 98, 20, m0 ? t.accent : t.border, m0 ? t.accent : t.surface, t.bg);
    ui::draw_card(111, 30, 98, 20, m1 ? t.accent : t.border, m1 ? t.accent : t.surface, t.bg);
    ui::draw_card(214, 30, 98, 20, m2 ? t.accent : t.border, m2 ? t.accent : t.surface, t.bg);
    font::draw_line("Canlı Lab",   57.0f,  34.0f, 0.56f, m0, m0 ? ink : t.text_secondary, font::Align::Center, 92.0f);
    font::draw_line("Aks Çarkı",   160.0f, 34.0f, 0.56f, m1, m1 ? ink : t.text_secondary, font::Align::Center, 92.0f);
    font::draw_line("QTc Hesapla", 263.0f, 34.0f, 0.56f, m2, m2 ? ink : t.text_secondary, font::Align::Center, 92.0f);

    if (m0) {
        // Live Physiology Sandbox: 5 tactile -/+ rows
        const SandboxParams& sb = ctx.sandbox;
        const char* names[5] = {"Potasyum (K+)", "Kalp Hızı", "PR Aralığı", "QRS Genişliği", "ST Kayması"};
        char vals[5][28];
        std::snprintf(vals[0], sizeof(vals[0]), "%.1f mEq/L", static_cast<double>(sb.potassium_meq));
        std::snprintf(vals[1], sizeof(vals[1]), "%d /dk", sb.bpm);
        std::snprintf(vals[2], sizeof(vals[2]), "%d ms", sb.pr_ms);
        std::snprintf(vals[3], sizeof(vals[3]), "%d ms", sb.qrs_ms);
        std::snprintf(vals[4], sizeof(vals[4]), "%+.2f mV", static_cast<double>(sb.st_shift_mv));

        for (int i = 0; i < 5; ++i) {
            int y = 55 + i * 28;
            bool sel = (ctx.tool_cursor == i);
            ui::draw_card(8, y, 304, 25, sel ? t.accent : t.border, sel ? t.surface_alt : t.surface, t.bg);
            font::draw_line(names[i], 16.0f, static_cast<float>(y + 5), 0.58f, sel, t.text_primary, font::Align::Left, 114.0f);

            ui::draw_card(138, y + 3, 28, 19, t.border, t.bg, sel ? t.surface_alt : t.surface);
            font::draw_line("-", 152.0f, static_cast<float>(y + 5), 0.68f, true, t.text_primary, font::Align::Center, 22.0f);

            Color vc = (i == 0 && (sb.potassium_meq >= 5.6f || sb.potassium_meq <= 3.3f)) ? t.danger : t.accent;
            font::draw_line(vals[i], 222.0f, static_cast<float>(y + 5), 0.58f, true, vc, font::Align::Center, 108.0f);

            ui::draw_card(278, y + 3, 28, 19, t.accent, t.accent, sel ? t.surface_alt : t.surface);
            font::draw_line("+", 292.0f, static_cast<float>(y + 5), 0.68f, true, ink, font::Align::Center, 22.0f);
        }
        font::draw_line("←/→ veya -/+: Canlı değiştir   Y: Normale Sıfırla",
                        160.0f, 197.0f, 0.49f, false, t.text_muted, font::Align::Center, 308.0f);
        return;
    }

    if (m1) {
        // 360-deg Hexaxial Axis Interactive Controls
        font::draw_line("Derivasyon I ve aVF yönüne dokun:", 160.0f, 58.0f, 0.58f, true, t.text_secondary, font::Align::Center, 300.0f);

        auto draw_pol_row = [&](int y, const char* lbl, int cur_val) {
            font::draw_line(lbl, 16.0f, static_cast<float>(y + 10), 0.64f, true, t.text_primary, font::Align::Left, 88.0f);
            static constexpr const char* kPl[3] = {"Negatif (-)", "İzo (0)", "Pozitif (+)"};
            for (int k = 0; k < 3; ++k) {
                int v = k - 1;
                int bx = 104 + k * 70;
                bool on = (cur_val == v);
                ui::draw_card(bx, y, 66, 34, on ? t.accent : t.border, on ? t.accent : t.surface, t.bg);
                font::draw_line(kPl[k], static_cast<float>(bx + 33), static_cast<float>(y + 10),
                                0.52f, on, on ? ink : t.text_secondary, font::Align::Center, 62.0f);
            }
        };
        draw_pol_row(78,  "Lead I",   ctx.axis_i_sign);
        draw_pol_row(122, "Lead aVF", ctx.axis_avf_sign);

        ui::draw_card(12, 166, 296, 34, t.border, t.surface, t.bg);
        font::draw_line("İpucu: I (+) ve aVF (+) her zaman Normal Akstır!",
                        160.0f, 176.0f, 0.54f, false, t.text_secondary, font::Align::Center, 286.0f);
        return;
    }

    // QTc Calculator Controls
    auto draw_calc_row = [&](int y, const char* lbl, int val, const char* unit, bool sel) {
        ui::draw_card(12, y, 296, 40, sel ? t.accent : t.border, sel ? t.surface_alt : t.surface, t.bg);
        font::draw_line(lbl, 22.0f, static_cast<float>(y + 12), 0.64f, sel, t.text_primary, font::Align::Left, 102.0f);
        ui::draw_card(130, y + 6, 36, 28, t.border, t.bg, sel ? t.surface_alt : t.surface);
        font::draw_line("-", 148.0f, static_cast<float>(y + 11), 0.80f, true, t.text_primary, font::Align::Center, 28.0f);
        char vb[24];
        std::snprintf(vb, sizeof(vb), "%d %s", val, unit);
        font::draw_line(vb, 214.0f, static_cast<float>(y + 12), 0.66f, true, t.accent, font::Align::Center, 86.0f);
        ui::draw_card(262, y + 6, 36, 28, t.accent, t.accent, sel ? t.surface_alt : t.surface);
        font::draw_line("+", 280.0f, static_cast<float>(y + 11), 0.80f, true, ink, font::Align::Center, 28.0f);
    };
    draw_calc_row(62,  "QT Süresi", ctx.qtc_qt_ms, "ms",  ctx.tool_cursor == 0);
    draw_calc_row(110, "Kalp Hızı", ctx.qtc_bpm,   "/dk", ctx.tool_cursor == 1);

    // Quick QTc presets
    static constexpr const char* kQP[3] = {"Normal (390/72)", "Sınır (430/80)", "Kritik (490/85)"};
    for (int i = 0; i < 3; ++i) {
        int bx = 12 + i * 100;
        ui::draw_card(bx, 160, 96, 28, t.border, t.surface, t.bg);
        font::draw_line(kQP[i], static_cast<float>(bx + 48), 168.0f, 0.48f, true, t.text_secondary, font::Align::Center, 92.0f);
    }
    font::draw_line("Üst ekranda Bazett, Fridericia ve risk bandı canlı güncellenir",
                    160.0f, 195.0f, 0.48f, false, t.text_muted, font::Align::Center, 306.0f);
}

void render_caliper_modal(const UiContext& ctx, const ThemeTokens& t) {
    ui::fill_rect(0, 0, theme::kBottomWidth, theme::kBottomHeight, t.bg);
    ui::fill_rect(0, 0, theme::kBottomWidth, 26, t.surface);
    ui::hline(0, 25, theme::kBottomWidth, t.border);
    font::draw_line("Stylus EKG Pergeli (Canlı Ölçüm)", 160.0f, 6.0f, 0.66f, true, t.ecg_caliper, font::Align::Center, 300.0f);

    Color ink = theme::ink_on_accent(t.mode);
    ui::draw_card(12,  32, 92,  24, ctx.caliper.active_h == 0 ? t.warn : t.border, ctx.caliper.active_h == 0 ? t.warn : t.surface, t.bg);
    font::draw_line("Çizgi 1", 58.0f, 38.0f, 0.56f, true, ctx.caliper.active_h == 0 ? ink : t.text_secondary, font::Align::Center, 84.0f);

    ui::draw_card(110, 32, 92,  24, ctx.caliper.active_h == 1 ? t.warn : t.border, ctx.caliper.active_h == 1 ? t.warn : t.surface, t.bg);
    font::draw_line("Çizgi 2", 156.0f, 38.0f, 0.56f, true, ctx.caliper.active_h == 1 ? ink : t.text_secondary, font::Align::Center, 84.0f);

    ui::draw_card(208, 32, 100, 24, t.border, t.surface, t.bg);
    font::draw_line(ctx.config.speed_50mm ? "50 mm/sn (X)" : "25 mm/sn (X)", 258.0f, 38.0f, 0.52f, true, t.accent, font::Align::Center, 94.0f);

    // Big Interactive Stylus Drag Trackpad mirroring Top Screen X!
    ui::draw_ecg_grid(12, 62, 296, 104, 8, t, false);
    ui::hline(12, 62, 296, t.ecg_caliper);
    ui::hline(12, 165, 296, t.ecg_caliper);
    ui::vline(12, 62, 104, t.ecg_caliper);
    ui::vline(307, 62, 104, t.ecg_caliper);

    int bx1 = 12 + ((ctx.caliper.x1 - 34) * 296) / (388 - 34);
    int bx2 = 12 + ((ctx.caliper.x2 - 34) * 296) / (388 - 34);
    ui::vline(bx1, 64, 100, ctx.caliper.active_h == 0 ? t.warn : t.ecg_caliper);
    ui::vline(bx2, 64, 100, ctx.caliper.active_h == 1 ? t.warn : t.ecg_caliper);
    font::draw_line("Stylus ile burada sürükle (üst ekranda ölçer)", 160.0f, 106.0f, 0.54f, true, t.text_secondary, font::Align::Center, 280.0f);

    ui::draw_card(80, 178, 160, 32, t.accent, t.accent, t.bg);
    font::draw_line("Pergeli Kapat (B)", 160.0f, 187.0f, 0.64f, true, ink, font::Align::Center, 150.0f);
    font::draw_line("←/→: Hassas 10ms ayar   L/R: Çizgi seç", 160.0f, 220.0f, 0.48f, false, t.text_muted, font::Align::Center, 300.0f);
}

void render_search_modal(const UiContext& ctx, const ThemeTokens& t) {
    ui::fill_rect(0, 0, theme::kBottomWidth, theme::kBottomHeight, t.bg);
    ui::fill_rect(0, 0, theme::kBottomWidth, 28, t.surface);
    ui::hline(0, 27, theme::kBottomWidth, t.border);

    ui::draw_card(8, 4, 52, 20, t.border, t.bg, t.surface);
    font::draw_line("← Geri", 34.0f, 7.0f, 0.56f, true, t.text_primary, font::Align::Center, 46.0f);

    ui::draw_card(64, 4, 248, 20, t.accent, t.bg, t.surface);
    const char* q = ctx.search_query.empty() ? "EKG ara (dokun veya X)..." : ctx.search_query.c_str();
    font::draw_line(q, 72.0f, 7.0f, 0.56f, !ctx.search_query.empty(), ctx.search_query.empty() ? t.text_muted : t.text_primary, font::Align::Left, 232.0f);

    int cnt = static_cast<int>(ctx.search_hits.size());
    if (cnt == 0) {
        font::draw_line(ctx.search_query.empty() ? "52 EKG içinde isim, kriter veya ipucu ara." : "Eşleşen EKG bulunamadı.",
                        160.0f, 114.0f, 0.62f, false, t.text_muted, font::Align::Center, 280.0f);
        return;
    }

    for (int v = 0; v < 4; ++v) {
        int idx = ctx.modal_scroll + v;
        if (idx >= cnt) break;
        const auto& p = kEcgCatalog[ctx.search_hits[static_cast<size_t>(idx)]];
        int y = 32 + v * 44;
        bool sel = (idx == ctx.modal_cursor);
        Color uc = urgency_color(p.urgency, t);
        ui::draw_card(10, y, 300, 38, sel ? t.accent : t.border, sel ? t.surface_alt : t.surface, t.bg);
        ui::fill_rect(11, y + 4, 3, 30, uc);
        font::draw_line(p.name_tr, 20.0f, static_cast<float>(y + 5), 0.64f, sel, t.text_primary, font::Align::Left, 230.0f);
        font::draw_line(p.criteria, 20.0f, static_cast<float>(y + 21), 0.48f, false, t.text_muted, font::Align::Left, 280.0f);
    }
    font::draw_line("A / Çift dokun: EKG'yi aç   X: Yeni arama   B: Kapat",
                    160.0f, 222.0f, 0.48f, false, t.text_muted, font::Align::Center, 306.0f);
}

void render_settings_modal(const UiContext& ctx, const ThemeTokens& t) {
    constexpr int kCount = 8;
    constexpr int kVis   = 6;
    ui::fill_rect(0, 0, theme::kBottomWidth, theme::kBottomHeight, t.bg);
    ui::fill_rect(0, 0, theme::kBottomWidth, 28, t.surface);
    ui::hline(0, 27, theme::kBottomWidth, t.border);

    ui::draw_card(8, 4, 52, 20, t.border, t.bg, t.surface);
    font::draw_line("← Geri", 34.0f, 7.0f, 0.56f, true, t.text_primary, font::Align::Center, 46.0f);
    font::draw_line("Ayarlar · EKG3DS v1.0", 184.0f, 7.0f, 0.64f, true, t.text_primary, font::Align::Center, 220.0f);

    const char* labels[kCount] = {
        "Klinik Tema", "Kağıt Hızı", "Voltaj (Kalibrasyon)", "Monitör Bip Sesi",
        "Arayüz Sesleri", "3D Derinlik (Üst)", "Quiz İstatistiklerini Sıfırla", "Kaydet ve Çık"
    };
    const char* vals[kCount] = {
        theme::theme_name_tr(ctx.config.theme),
        ctx.config.speed_50mm ? "50 mm/sn" : "25 mm/sn",
        gain_label(ctx.config.gain_idx),
        ctx.config.monitor_beep ? "Açık" : "Kapalı",
        ctx.config.sound_enabled ? "Açık" : "Kapalı",
        ctx.config.depth_3d ? "Açık" : "Kapalı",
        "Sıfırla",
        "Çıkış"
    };

    for (int v = 0; v < kVis; ++v) {
        int idx = ctx.modal_scroll + v;
        if (idx >= kCount) break;
        bool sel = (ctx.modal_cursor == idx);
        bool danger = (idx >= 6);
        int y = 32 + v * 31;
        ui::draw_card(14, y, 292, 27, sel ? (danger ? t.danger : t.accent) : t.border, sel ? t.surface_alt : t.surface, t.bg);
        font::draw_line(labels[idx], 24.0f, static_cast<float>(y + 6), 0.60f, sel, danger ? t.danger : t.text_primary, font::Align::Left, 184.0f);
        font::draw_line(vals[idx], 296.0f, static_cast<float>(y + 6), 0.60f, true, danger ? t.danger : t.accent, font::Align::Right, 98.0f);
    }

    int track_h = kVis * 31 - 4;
    int thumb_h = (track_h * kVis) / kCount;
    int thumb_y = 32 + ((track_h - thumb_h) * ctx.modal_scroll) / (kCount - kVis);
    ui::fill_rect(311, thumb_y, 2, thumb_h, t.border_strong);

    font::draw_line("←/→ veya A: Değiştir   Üst ekranda tema canlı görünür",
                    160.0f, 224.0f, 0.48f, false, t.text_muted, font::Align::Center, 304.0f);
}

} // namespace

void init(UiContext& ctx, const std::string& root_dir) {
    ctx.storage_root = root_dir;
    ctx.sandbox.active = true;
    input::init(ctx.input);
    poll_telemetry(ctx);
    storage::load_all(ctx.config, ctx.stats, ctx.storage_root);
    ctx.last_sec_tick = static_cast<int64_t>(std::time(nullptr));
    sync_library_selection(ctx);
}

void shutdown(UiContext& ctx) {
    save_if_dirty(ctx);
}

void on_suspend(UiContext& ctx) {
    save_if_dirty(ctx);
}

void update(UiContext& ctx) {
    ++ctx.frame_tick;
    if (ctx.toast_frames > 0) --ctx.toast_frames;
    if (ctx.pulse_flash > 0)  --ctx.pulse_flash;
    if ((ctx.frame_tick % 120u) == 0u) poll_telemetry(ctx);

    // Advance live 60 FPS ECG time & trigger QRS-synchronized ndsp cardiac monitor beep!
    if (!ctx.frozen) {
        double prev_t = ctx.sim_time;
        ctx.sim_time += (1.0 / 60.0);
        const EcgPattern& pat = ctx.current_display_pattern();
        const SandboxParams* sb = (ctx.active_tab == MainTab::Tools && ctx.tool_mode == ToolSubMode::Sandbox) ? &ctx.sandbox : nullptr;
        if (engine::crossed_qrs_beep(pat, prev_t, ctx.sim_time, sb)) {
            ctx.pulse_flash = 8;
            bool allow_beep = ctx.config.monitor_beep && ctx.modal != UiModal::Settings;
            if (ctx.active_tab == MainTab::Tools && ctx.tool_mode != ToolSubMode::Sandbox) allow_beep = false;
            audio::play_qrs_beep(allow_beep);
        }
    }

    // Emergency quiz 1-second timer tick
    int64_t now_s = static_cast<int64_t>(std::time(nullptr));
    if (now_s > ctx.last_sec_tick) {
        if (ctx.active_tab == MainTab::Quiz && ctx.quiz.active && ctx.quiz.mode == QuizMode::Emergency) {
            if (ctx.quiz.tick_emergency_second()) {
                audio::play_error(ctx.config.sound_enabled);
                ctx.dirty_save = true;
                save_if_dirty(ctx);
            }
        }
        ctx.last_sec_tick = now_s;
    }

    input::poll(ctx.input);
    const InputState& in = ctx.input;

    if (ctx.modal == UiModal::Settings)     { update_settings_modal(ctx); return; }
    if (ctx.modal == UiModal::GlobalSearch) { update_search_modal(ctx);   return; }
    if (ctx.modal == UiModal::Caliper)      { update_caliper_modal(ctx);  return; }

    if (in.down & KEY_START) {
        ctx.modal = UiModal::Settings;
        ctx.modal_cursor = 0;
        ctx.modal_scroll = 0;
        audio::play_tick(ctx.config.sound_enabled);
        return;
    }
    if (in.down & KEY_ZL) {
        ctx.active_tab = static_cast<MainTab>((static_cast<int>(ctx.active_tab) + kMainTabCount - 1) % kMainTabCount);
        audio::play_tick(ctx.config.sound_enabled);
        return;
    }
    if (in.down & KEY_ZR) {
        ctx.active_tab = static_cast<MainTab>((static_cast<int>(ctx.active_tab) + 1) % kMainTabCount);
        audio::play_tick(ctx.config.sound_enabled);
        return;
    }
    if (in.down & KEY_SELECT) {
        int tm = (static_cast<int>(ctx.config.theme) + 1) % kThemeCount;
        ctx.config.theme = static_cast<ThemeMode>(tm);
        ctx.dirty_save = true;
        save_if_dirty(ctx);
        ctx.show_toast(std::string("Tema: ") + theme::theme_name_tr(ctx.config.theme));
        audio::play_tick(ctx.config.sound_enabled);
        return;
    }

    // Header & Bottom Tab Bar touch handling
    if (in.touch_up) {
        Rect r_bip{192, 3, 36, 20};
        Rect r_ara{232, 3, 38, 20};
        Rect r_set{274, 3, 40, 20};
        if (r_bip.contains(in.last_tx, in.last_ty)) {
            ctx.config.monitor_beep = !ctx.config.monitor_beep;
            ctx.dirty_save = true;
            save_if_dirty(ctx);
            ctx.show_toast(ctx.config.monitor_beep ? "Monitör bip sesi açık." : "Monitör bip sesi kapalı.");
            audio::play_tick(ctx.config.sound_enabled);
            return;
        }
        if (r_ara.contains(in.last_tx, in.last_ty)) {
            audio::play_tick(ctx.config.sound_enabled);
            open_search(ctx, true);
            return;
        }
        if (r_set.contains(in.last_tx, in.last_ty)) {
            ctx.modal = UiModal::Settings;
            ctx.modal_cursor = 0;
            ctx.modal_scroll = 0;
            audio::play_tick(ctx.config.sound_enabled);
            return;
        }
        if (in.last_ty >= theme::kBottomHeight - theme::kTabBarHeight) {
            int tab = in.last_tx / (theme::kBottomWidth / kMainTabCount);
            if (tab >= 0 && tab < kMainTabCount) {
                ctx.active_tab = static_cast<MainTab>(tab);
                audio::play_tick(ctx.config.sound_enabled);
                return;
            }
        }
    }

    // ---- TAB 1: BASICS ----
    if (ctx.active_tab == MainTab::Basics) {
        int cnt = static_cast<int>(kFundamentalCount);
        if (ctx.basics_detail) {
            if (in.down & KEY_B) { ctx.basics_detail = false; audio::play_tick(ctx.config.sound_enabled); return; }
            if (in.down & KEY_A) {
                const auto& fc = kFundamentals[static_cast<size_t>(ctx.basics_cursor) % kFundamentalCount];
                jump_to_pattern(ctx, static_cast<size_t>(find_pattern_index(fc.demo_pattern_id)));
                audio::play_confirm(ctx.config.sound_enabled);
                return;
            }
            if (in.touch_up) {
                Rect r_bk{8, 30, 56, 20};
                Rect r_go{242, 30, 70, 20};
                if (r_bk.contains(in.last_tx, in.last_ty)) { ctx.basics_detail = false; audio::play_tick(ctx.config.sound_enabled); return; }
                if (r_go.contains(in.last_tx, in.last_ty)) {
                    const auto& fc = kFundamentals[static_cast<size_t>(ctx.basics_cursor) % kFundamentalCount];
                    jump_to_pattern(ctx, static_cast<size_t>(find_pattern_index(fc.demo_pattern_id)));
                    audio::play_confirm(ctx.config.sound_enabled);
                    return;
                }
            }
            return;
        }

        if ((in.repeat & KEY_DDOWN) && ctx.basics_cursor + 1 < cnt) { ++ctx.basics_cursor; audio::play_tick(ctx.config.sound_enabled); }
        if ((in.repeat & KEY_DUP)   && ctx.basics_cursor > 0)       { --ctx.basics_cursor; audio::play_tick(ctx.config.sound_enabled); }
        if (ctx.basics_cursor < ctx.basics_scroll) ctx.basics_scroll = ctx.basics_cursor;
        if (ctx.basics_cursor >= ctx.basics_scroll + 4) ctx.basics_scroll = ctx.basics_cursor - 3;

        if (in.down & KEY_A) { ctx.basics_detail = true; audio::play_tick(ctx.config.sound_enabled); return; }
        if (in.touch_up) {
            for (int v = 0; v < 4; ++v) {
                int idx = ctx.basics_scroll + v;
                if (idx >= cnt) break;
                Rect rr{8, 32 + v * 41, 304, 37};
                if (rr.contains(in.last_tx, in.last_ty)) {
                    audio::play_tick(ctx.config.sound_enabled);
                    if (ctx.basics_cursor == idx) ctx.basics_detail = true;
                    else ctx.basics_cursor = idx;
                    break;
                }
            }
        }
        return;
    }

    // ---- TAB 2: LIBRARY ----
    if (ctx.active_tab == MainTab::Library) {
        if (in.down & KEY_L) { ctx.frozen = !ctx.frozen; audio::play_tick(ctx.config.sound_enabled); }
        if (in.down & KEY_R) { ctx.lib_12lead = !ctx.lib_12lead; audio::play_tick(ctx.config.sound_enabled); }
        if (in.down & KEY_Y) { audio::play_tick(ctx.config.sound_enabled); open_caliper(ctx); return; }

        if (ctx.lib_show_info) {
            if (in.down & KEY_B) { ctx.lib_show_info = false; audio::play_tick(ctx.config.sound_enabled); return; }
            if (in.down & KEY_DLEFT)  { ctx.lib_12lead = false; ctx.lib_lead = static_cast<LeadId>((static_cast<int>(ctx.lib_lead) + 11) % 12); audio::play_tick(ctx.config.sound_enabled); }
            if (in.down & KEY_DRIGHT) { ctx.lib_12lead = false; ctx.lib_lead = static_cast<LeadId>((static_cast<int>(ctx.lib_lead) + 1)  % 12); audio::play_tick(ctx.config.sound_enabled); }
            if (in.down & KEY_X) {
                ctx.stats.toggle_favorite(kEcgCatalog[ctx.active_pat_idx].id);
                ctx.dirty_save = true;
                save_if_dirty(ctx);
                audio::play_confirm(ctx.config.sound_enabled);
            }
            if (in.touch_up) {
                Rect r_bk{8, 30, 56, 20};
                Rect r_fr{68, 30, 56, 20};
                Rect r_12{128, 30, 58, 20};
                Rect r_cp{190, 30, 58, 20};
                Rect r_fv{252, 30, 60, 20};
                if (r_bk.contains(in.last_tx, in.last_ty)) { ctx.lib_show_info = false; audio::play_tick(ctx.config.sound_enabled); return; }
                if (r_fr.contains(in.last_tx, in.last_ty)) { ctx.frozen = !ctx.frozen; audio::play_tick(ctx.config.sound_enabled); return; }
                if (r_12.contains(in.last_tx, in.last_ty)) { ctx.lib_12lead = !ctx.lib_12lead; audio::play_tick(ctx.config.sound_enabled); return; }
                if (r_cp.contains(in.last_tx, in.last_ty)) { audio::play_tick(ctx.config.sound_enabled); open_caliper(ctx); return; }
                if (r_fv.contains(in.last_tx, in.last_ty)) {
                    ctx.stats.toggle_favorite(kEcgCatalog[ctx.active_pat_idx].id);
                    ctx.dirty_save = true;
                    save_if_dirty(ctx);
                    audio::play_confirm(ctx.config.sound_enabled);
                    return;
                }
                for (int i = 0; i < 12; ++i) {
                    int lx = 8 + (i % 6) * 51;
                    int ly = 160 + (i / 6) * 22;
                    Rect rl{lx, ly, 49, 19};
                    if (rl.contains(in.last_tx, in.last_ty)) {
                        ctx.lib_12lead = false;
                        ctx.lib_lead = static_cast<LeadId>(i);
                        audio::play_tick(ctx.config.sound_enabled);
                        break;
                    }
                }
            }
            return;
        }

        auto cycle_cat = [&](int dir) {
            // Order: -1 (Tümü), -2 (Favori), 0..8
            int idx = (ctx.lib_cat == -1) ? 0 : ((ctx.lib_cat == -2) ? 1 : (ctx.lib_cat + 2));
            int total = kCategoryCount + 2;
            idx = (idx + dir + total) % total;
            ctx.lib_cat = (idx == 0) ? -1 : ((idx == 1) ? -2 : (idx - 2));
            ctx.lib_cursor = 0;
            ctx.lib_scroll = 0;
            sync_library_selection(ctx);
            audio::play_tick(ctx.config.sound_enabled);
        };

        auto list = filtered_library(ctx);
        int cnt = static_cast<int>(list.size());
        if (in.down & KEY_DLEFT)  { cycle_cat(-1); return; }
        if (in.down & KEY_DRIGHT) { cycle_cat(1);  return; }
        if ((in.repeat & KEY_DDOWN) && ctx.lib_cursor + 1 < cnt) { ++ctx.lib_cursor; sync_library_selection(ctx); audio::play_tick(ctx.config.sound_enabled); }
        if ((in.repeat & KEY_DUP)   && ctx.lib_cursor > 0)       { --ctx.lib_cursor; sync_library_selection(ctx); audio::play_tick(ctx.config.sound_enabled); }
        if ((in.down & KEY_A) && cnt > 0) { ctx.lib_show_info = true; audio::play_tick(ctx.config.sound_enabled); return; }
        if ((in.down & KEY_X) && cnt > 0) {
            ctx.stats.toggle_favorite(kEcgCatalog[ctx.active_pat_idx].id);
            ctx.dirty_save = true;
            save_if_dirty(ctx);
            audio::play_confirm(ctx.config.sound_enabled);
        }

        if (in.touch_up) {
            Rect r_cat{8, 30, 122, 20};
            Rect r_fr{134, 30, 56, 20};
            Rect r_12{194, 30, 58, 20};
            Rect r_cp{256, 30, 56, 20};
            if (r_cat.contains(in.last_tx, in.last_ty)) { cycle_cat(in.last_tx < 50 ? -1 : 1); return; }
            if (r_fr.contains(in.last_tx, in.last_ty))  { ctx.frozen = !ctx.frozen; audio::play_tick(ctx.config.sound_enabled); return; }
            if (r_12.contains(in.last_tx, in.last_ty))  { ctx.lib_12lead = !ctx.lib_12lead; audio::play_tick(ctx.config.sound_enabled); return; }
            if (r_cp.contains(in.last_tx, in.last_ty))  { audio::play_tick(ctx.config.sound_enabled); open_caliper(ctx); return; }

            for (int v = 0; v < kVisRows; ++v) {
                int idx = ctx.lib_scroll + v;
                if (idx >= cnt) break;
                Rect rr{8, kListY + v * kRowStep, 304, kRowH};
                if (rr.contains(in.last_tx, in.last_ty)) {
                    size_t pat_i = list[static_cast<size_t>(idx)];
                    if (in.last_tx < 34) {
                        ctx.lib_cursor = idx;
                        sync_library_selection(ctx);
                        ctx.stats.toggle_favorite(kEcgCatalog[pat_i].id);
                        ctx.dirty_save = true;
                        save_if_dirty(ctx);
                        audio::play_confirm(ctx.config.sound_enabled);
                    } else if (ctx.lib_cursor == idx) {
                        ctx.lib_show_info = true;
                        audio::play_tick(ctx.config.sound_enabled);
                    } else {
                        ctx.lib_cursor = idx;
                        sync_library_selection(ctx);
                        audio::play_tick(ctx.config.sound_enabled);
                    }
                    break;
                }
            }
        }
        return;
    }

    // ---- TAB 3: QUIZ ----
    if (ctx.active_tab == MainTab::Quiz) {
        if (!ctx.quiz.active) {
            if (in.repeat & KEY_DDOWN) { ctx.quiz_menu_cursor = (ctx.quiz_menu_cursor + 1) % 4; audio::play_tick(ctx.config.sound_enabled); }
            if (in.repeat & KEY_DUP)   { ctx.quiz_menu_cursor = (ctx.quiz_menu_cursor + 3) % 4; audio::play_tick(ctx.config.sound_enabled); }

            int picked = (in.down & KEY_A) ? ctx.quiz_menu_cursor : -1;
            if (in.touch_up) {
                for (int i = 0; i < 4; ++i) {
                    Rect rr{8, 58 + i * 36, 304, 33};
                    if (rr.contains(in.last_tx, in.last_ty)) { picked = i; break; }
                }
            }
            if (picked >= 0) {
                ctx.quiz_menu_cursor = 0;
                ctx.frozen = false;
                ctx.lib_12lead = (picked == 2);
                uint32_t seed = static_cast<uint32_t>(std::time(nullptr)) ^ (ctx.frame_tick * 2654435761u);
                ctx.quiz.start(static_cast<QuizMode>(picked), seed, ctx.stats);
                audio::play_confirm(ctx.config.sound_enabled);
            }
            return;
        }

        if (ctx.quiz.finished) {
            if (in.down & KEY_B) { ctx.quiz.active = false; audio::play_tick(ctx.config.sound_enabled); return; }
            if (in.down & KEY_A) {
                uint32_t seed = static_cast<uint32_t>(std::time(nullptr)) ^ (ctx.frame_tick * 2654435761u);
                ctx.quiz.start(ctx.quiz.mode, seed, ctx.stats);
                audio::play_confirm(ctx.config.sound_enabled);
                return;
            }
            if (in.touch_up) {
                Rect r_ag{16, 164, 138, 34};
                Rect r_mn{166, 164, 138, 34};
                if (r_ag.contains(in.last_tx, in.last_ty)) {
                    uint32_t seed = static_cast<uint32_t>(std::time(nullptr)) ^ (ctx.frame_tick * 2654435761u);
                    ctx.quiz.start(ctx.quiz.mode, seed, ctx.stats);
                    audio::play_confirm(ctx.config.sound_enabled);
                } else if (r_mn.contains(in.last_tx, in.last_ty)) {
                    ctx.quiz.active = false;
                    audio::play_tick(ctx.config.sound_enabled);
                }
            }
            return;
        }

        if (in.down & KEY_B) { ctx.quiz.active = false; save_if_dirty(ctx); audio::play_tick(ctx.config.sound_enabled); return; }
        if (in.down & KEY_L) { ctx.frozen = !ctx.frozen; audio::play_tick(ctx.config.sound_enabled); }
        if (in.down & KEY_R) { ctx.lib_12lead = !ctx.lib_12lead; audio::play_tick(ctx.config.sound_enabled); }
        if (in.down & KEY_Y) { audio::play_tick(ctx.config.sound_enabled); open_caliper(ctx); return; }

        if (ctx.quiz.answered) {
            if ((in.down & KEY_A) || (in.touch_up && in.last_ty >= 54 && in.last_ty < 210)) {
                ctx.quiz.advance(ctx.stats);
                ctx.frozen = false;
                audio::play_tick(ctx.config.sound_enabled);
            }
            return;
        }

        if (in.repeat & KEY_DDOWN) { ctx.quiz_menu_cursor = (ctx.quiz_menu_cursor + 1) % 4; audio::play_tick(ctx.config.sound_enabled); }
        if (in.repeat & KEY_DUP)   { ctx.quiz_menu_cursor = (ctx.quiz_menu_cursor + 3) % 4; audio::play_tick(ctx.config.sound_enabled); }

        int pick = (in.down & KEY_A) ? ctx.quiz_menu_cursor : -1;
        if (in.touch_up) {
            Rect r_fr{8, 30, 68, 20};
            Rect r_12{80, 30, 76, 20};
            Rect r_cp{160, 30, 74, 20};
            Rect r_ex{238, 30, 74, 20};
            if (r_fr.contains(in.last_tx, in.last_ty)) { ctx.frozen = !ctx.frozen; audio::play_tick(ctx.config.sound_enabled); return; }
            if (r_12.contains(in.last_tx, in.last_ty)) { ctx.lib_12lead = !ctx.lib_12lead; audio::play_tick(ctx.config.sound_enabled); return; }
            if (r_cp.contains(in.last_tx, in.last_ty)) { audio::play_tick(ctx.config.sound_enabled); open_caliper(ctx); return; }
            if (r_ex.contains(in.last_tx, in.last_ty)) { ctx.quiz.active = false; save_if_dirty(ctx); audio::play_tick(ctx.config.sound_enabled); return; }

            for (int i = 0; i < 4; ++i) {
                Rect rr{8, 55 + i * 33, 304, 30};
                if (rr.contains(in.last_tx, in.last_ty)) { pick = i; break; }
            }
        }
        if (pick >= 0) {
            bool ok = ctx.quiz.submit(pick, ctx.stats);
            ctx.dirty_save = true;
            save_if_dirty(ctx);
            if (ok) audio::play_confirm(ctx.config.sound_enabled);
            else    audio::play_error(ctx.config.sound_enabled);
        }
        return;
    }

    // ---- TAB 4: TOOLS ----
    if (ctx.active_tab == MainTab::Tools) {
        if (in.touch_up) {
            Rect r0{8, 30, 98, 20};
            Rect r1{111, 30, 98, 20};
            Rect r2{214, 30, 98, 20};
            if (r0.contains(in.last_tx, in.last_ty)) { ctx.tool_mode = ToolSubMode::Sandbox; ctx.tool_cursor = 0; audio::play_tick(ctx.config.sound_enabled); return; }
            if (r1.contains(in.last_tx, in.last_ty)) { ctx.tool_mode = ToolSubMode::Axis;    ctx.tool_cursor = 0; audio::play_tick(ctx.config.sound_enabled); return; }
            if (r2.contains(in.last_tx, in.last_ty)) { ctx.tool_mode = ToolSubMode::Qtc;     ctx.tool_cursor = 0; audio::play_tick(ctx.config.sound_enabled); return; }
        }

        if (ctx.tool_mode == ToolSubMode::Sandbox) {
            if (in.down & KEY_Y) {
                ctx.sandbox = SandboxParams{};
                ctx.sandbox.active = true;
                ctx.show_toast("Normal sinüs parametrelerine sıfırlandı.");
                audio::play_tick(ctx.config.sound_enabled);
                return;
            }
            if (in.repeat & KEY_DDOWN) { ctx.tool_cursor = (ctx.tool_cursor + 1) % 5; audio::play_tick(ctx.config.sound_enabled); }
            if (in.repeat & KEY_DUP)   { ctx.tool_cursor = (ctx.tool_cursor + 4) % 5; audio::play_tick(ctx.config.sound_enabled); }

            int dir = (in.repeat & KEY_DRIGHT) ? 1 : ((in.repeat & KEY_DLEFT) ? -1 : 0);
            if (in.touch_up) {
                for (int i = 0; i < 5; ++i) {
                    int y = 55 + i * 28;
                    Rect r_m{138, y + 3, 28, 19};
                    Rect r_p{278, y + 3, 28, 19};
                    Rect rr{8, y, 304, 25};
                    if (r_m.contains(in.last_tx, in.last_ty)) { ctx.tool_cursor = i; dir = -1; break; }
                    if (r_p.contains(in.last_tx, in.last_ty)) { ctx.tool_cursor = i; dir =  1; break; }
                    if (rr.contains(in.last_tx, in.last_ty))  { ctx.tool_cursor = i; audio::play_tick(ctx.config.sound_enabled); break; }
                }
            }
            if (dir != 0) {
                audio::play_tick(ctx.config.sound_enabled);
                SandboxParams& sb = ctx.sandbox;
                if (ctx.tool_cursor == 0)      sb.potassium_meq = std::clamp(sb.potassium_meq + dir * 0.3f, 2.5f, 8.0f);
                else if (ctx.tool_cursor == 1) sb.bpm           = std::clamp(sb.bpm + dir * 5, 35, 180);
                else if (ctx.tool_cursor == 2) sb.pr_ms         = std::clamp(sb.pr_ms + dir * 10, 90, 320);
                else if (ctx.tool_cursor == 3) sb.qrs_ms        = std::clamp(sb.qrs_ms + dir * 10, 70, 180);
                else if (ctx.tool_cursor == 4) sb.st_shift_mv   = std::clamp(sb.st_shift_mv + dir * 0.05f, -0.30f, 0.40f);
            }
            return;
        }

        if (ctx.tool_mode == ToolSubMode::Axis) {
            if (in.down & KEY_DLEFT)  { ctx.axis_i_sign   = (ctx.axis_i_sign   <= -1) ? 1 : ctx.axis_i_sign - 1;   audio::play_tick(ctx.config.sound_enabled); }
            if (in.down & KEY_DRIGHT) { ctx.axis_i_sign   = (ctx.axis_i_sign   >=  1) ? -1 : ctx.axis_i_sign + 1;  audio::play_tick(ctx.config.sound_enabled); }
            if (in.down & KEY_DUP)    { ctx.axis_avf_sign = (ctx.axis_avf_sign >=  1) ? -1 : ctx.axis_avf_sign + 1; audio::play_tick(ctx.config.sound_enabled); }
            if (in.down & KEY_DDOWN)  { ctx.axis_avf_sign = (ctx.axis_avf_sign <= -1) ? 1 : ctx.axis_avf_sign - 1;  audio::play_tick(ctx.config.sound_enabled); }
            if (in.touch_up) {
                for (int k = 0; k < 3; ++k) {
                    int bx = 104 + k * 70;
                    if (Rect{bx, 78, 66, 34}.contains(in.last_tx, in.last_ty))  { ctx.axis_i_sign   = k - 1; audio::play_tick(ctx.config.sound_enabled); }
                    if (Rect{bx, 122, 66, 34}.contains(in.last_tx, in.last_ty)) { ctx.axis_avf_sign = k - 1; audio::play_tick(ctx.config.sound_enabled); }
                }
            }
            return;
        }

        // QTc Calculator
        if (in.repeat & (KEY_DUP | KEY_DDOWN)) { ctx.tool_cursor = 1 - ctx.tool_cursor; audio::play_tick(ctx.config.sound_enabled); }
        int dir = (in.repeat & KEY_DRIGHT) ? 1 : ((in.repeat & KEY_DLEFT) ? -1 : 0);
        if (in.touch_up) {
            if (Rect{130, 68, 36, 28}.contains(in.last_tx, in.last_ty))  { ctx.tool_cursor = 0; dir = -1; }
            if (Rect{262, 68, 36, 28}.contains(in.last_tx, in.last_ty))  { ctx.tool_cursor = 0; dir =  1; }
            if (Rect{130, 116, 36, 28}.contains(in.last_tx, in.last_ty)) { ctx.tool_cursor = 1; dir = -1; }
            if (Rect{262, 116, 36, 28}.contains(in.last_tx, in.last_ty)) { ctx.tool_cursor = 1; dir =  1; }
            if (Rect{12, 160, 96, 28}.contains(in.last_tx, in.last_ty))  { ctx.qtc_qt_ms = 390; ctx.qtc_bpm = 72; audio::play_tick(ctx.config.sound_enabled); }
            if (Rect{112, 160, 96, 28}.contains(in.last_tx, in.last_ty)) { ctx.qtc_qt_ms = 430; ctx.qtc_bpm = 80; audio::play_tick(ctx.config.sound_enabled); }
            if (Rect{212, 160, 96, 28}.contains(in.last_tx, in.last_ty)) { ctx.qtc_qt_ms = 490; ctx.qtc_bpm = 85; audio::play_tick(ctx.config.sound_enabled); }
        }
        if (dir != 0) {
            audio::play_tick(ctx.config.sound_enabled);
            if (ctx.tool_cursor == 0) ctx.qtc_qt_ms = std::clamp(ctx.qtc_qt_ms + dir * 10, 280, 620);
            else                      ctx.qtc_bpm   = std::clamp(ctx.qtc_bpm   + dir * 2,  35,  180);
        }
    }
}

void render_bottom(const UiContext& ctx) {
    ThemeTokens t = theme::make_tokens(ctx.config.theme);

    if (ctx.modal == UiModal::Settings)     { render_settings_modal(ctx, t); return; }
    if (ctx.modal == UiModal::GlobalSearch) { render_search_modal(ctx, t);   return; }
    if (ctx.modal == UiModal::Caliper)      { render_caliper_modal(ctx, t);  return; }

    ui::fill_rect(0, 0, theme::kBottomWidth, theme::kBottomHeight, t.bg);
    render_header(ctx, t);

    switch (ctx.active_tab) {
        case MainTab::Basics:  render_basics_tab(ctx, t);  break;
        case MainTab::Library: render_library_tab(ctx, t); break;
        case MainTab::Quiz:    render_quiz_tab(ctx, t);    break;
        case MainTab::Tools:   render_tools_tab(ctx, t);   break;
    }

    render_tab_bar(ctx, t);

    if (ctx.toast_frames > 0 && !ctx.toast_msg.empty()) {
        float tw = font::measure_width(ctx.toast_msg.c_str(), 0.58f, true) + 18.0f;
        if (tw > 296.0f) tw = 296.0f;
        int w = static_cast<int>(tw);
        int x = (theme::kBottomWidth - w) / 2;
        ui::draw_card(x, 182, w, 22, t.accent, t.surface, t.bg);
        font::draw_line(ctx.toast_msg.c_str(), 160.0f, 187.0f, 0.58f, true, t.text_primary, font::Align::Center, static_cast<float>(w - 10));
    }
}

} // namespace app_ui
} // namespace ekg3ds
