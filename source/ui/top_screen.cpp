#include "app_ui.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace ekg3ds {
namespace app_ui {

namespace {

void render_top_bar(const UiContext& ctx, const ThemeTokens& t) {
    ui::fill_rect(0, 0, theme::kTopWidth, 24, t.surface);
    ui::hline(0, 23, theme::kTopWidth, t.border);

    // Pulsing mini heart icon synced to live QRS beats!
    Color hclr = (ctx.pulse_flash > 0) ? t.danger : blend_color(t.surface, t.danger, 115);
    ui::draw_heart(8, 8, hclr);
    font::draw_line("EKG3DS", 22.0f, 5.0f, 0.70f, true, t.text_primary, font::Align::Left, 64.0f);

    // Center telemetry badge: paper speed & gain & monitor beep indicator
    char cfg_s[48];
    std::snprintf(cfg_s, sizeof(cfg_s), "%s · %s · %s",
                  ctx.config.speed_50mm ? "50 mm/s" : "25 mm/s",
                  gain_label(ctx.config.gain_idx),
                  ctx.frozen ? "DONDURULDU" : (ctx.config.monitor_beep ? "Bip Açık" : "Sessiz"));
    font::draw_line(cfg_s, 206.0f, 6.0f, 0.56f, ctx.frozen,
                    ctx.frozen ? t.warn : t.text_secondary, font::Align::Center, 224.0f);

    char clk[10];
    std::snprintf(clk, sizeof(clk), "%02d:%02d", ctx.clock_hour, ctx.clock_min);
    font::draw_line(clk, 392.0f, 5.0f, 0.64f, true, t.text_secondary, font::Align::Right, 42.0f);
    ui::draw_battery(334, 8, ctx.battery_level, ctx.charging, t);
}

// Render authentic 60 FPS continuous single-lead ECG strip with 1mm/5mm grid & calibration pulse
void render_single_strip(
    const UiContext& ctx,
    const EcgPattern& pat,
    LeadId lead,
    const SandboxParams* sb,
    int x, int y, int w, int h,
    const ThemeTokens& t,
    bool hide_title
) {
    // 25 mm/s -> 1 small square = 4px (0.04s), 1 big square = 20px (0.20s)
    // 50 mm/s -> 1 small square = 8px (0.04s)
    int minor_px = ctx.config.speed_50mm ? 8 : 4;
    ui::draw_ecg_grid(x, y, w, h, minor_px, t, true);
    ui::outline_rect(x, y, w, h, t.border_strong, Color::rgba(0, 0, 0, 0));

    // Re-draw crisp border around the grid without clearing inside
    ui::hline(x, y, w, t.border_strong);
    ui::hline(x, y + h - 1, w, t.border_strong);
    ui::vline(x, y, h, t.border_strong);
    ui::vline(x + w - 1, y, h, t.border_strong);

    int base_y = y + (h * 56) / 100;
    double px_per_sec = ctx.config.speed_50mm ? 200.0 : 100.0; // Exact clinical scale: 100 px = 25 mm = 1.0 sec!
    double mv_scale = (ctx.config.gain_idx == 0) ? 20.0 : ((ctx.config.gain_idx == 2) ? 62.0 : 40.0); // 1 mV = 10mm = 40px!

    // Standard rectangular calibration pulse on the left edge
    int trace_x0 = x + 26;
    ui::draw_calibration_pulse(x + 4, base_y, 4, ctx.config.gain_idx, t.ecg_trace);

    // Lead label badge top-left inside strip
    char ltag[24];
    std::snprintf(ltag, sizeof(ltag), "Derivasyon %s", lead_name(lead));
    ui::fill_rect(x + 6, y + 5, 86, 14, t.surface);
    font::draw_line(ltag, static_cast<float>(x + 10), static_cast<float>(y + 6), 0.54f, true, t.accent, font::Align::Left, 80.0f);

    // Heart rate readout top-right inside strip
    if (!hide_title) {
        int disp_bpm = (sb && sb->active) ? sb->bpm : static_cast<int>(pat.bpm);
        char bpm_s[24];
        if (disp_bpm > 0) std::snprintf(bpm_s, sizeof(bpm_s), "%d /dk", disp_bpm);
        else std::snprintf(bpm_s, sizeof(bpm_s), "--- /dk");
        ui::fill_rect(x + w - 68, y + 5, 62, 16, t.surface);
        font::draw_line(bpm_s, static_cast<float>(x + w - 10), static_cast<float>(y + 6), 0.62f, true,
                        (pat.urgency == Urgency::Critical && !sb) ? t.danger : t.ok, font::Align::Right, 56.0f);
    }

    // Continuous 60 FPS scrolling waveform
    int trace_w = (x + w - 4) - trace_x0;
    double window_sec = static_cast<double>(trace_w) / px_per_sec;
    double t_start = ctx.sim_time - window_sec;

    int prev_y = base_y;
    for (int i = 0; i < trace_w; ++i) {
        double ts = t_start + static_cast<double>(i) / px_per_sec;
        double mv = engine::sample_mv(pat, lead, ts, sb);
        int cy = base_y - static_cast<int>(std::lround(mv * mv_scale));
        cy = std::clamp(cy, y + 6, y + h - 6);
        if (i == 0) prev_y = cy;

        // Subtle phosphor glow behind trace on dark themes
        if (!theme::is_light(t.mode)) {
            ui::draw_trace_step(trace_x0 + i, prev_y - 1, cy + 1, y + 4, y + h - 5, 2, t.ecg_trace_glow);
        }
        ui::draw_trace_step(trace_x0 + i, prev_y, cy, y + 4, y + h - 5, 2, t.ecg_trace);
        prev_y = cy;
    }

    // Bright live sweep head dot at right edge
    if (!ctx.frozen) {
        ui::fill_circle(trace_x0 + trace_w - 2, prev_y, 2, t.accent);
    }

    // Interactive Stylus Caliper Overlay!
    if (ctx.modal == UiModal::Caliper) {
        int cx1 = std::clamp(ctx.caliper.x1, trace_x0, x + w - 4);
        int cx2 = std::clamp(ctx.caliper.x2, trace_x0, x + w - 4);
        int lx = std::min(cx1, cx2);
        int rx = std::max(cx1, cx2);
        int dx = rx - lx;

        ui::vline(cx1, y + 2, h - 4, ctx.caliper.active_h == 0 ? t.warn : t.ecg_caliper);
        ui::vline(cx2, y + 2, h - 4, ctx.caliper.active_h == 1 ? t.warn : t.ecg_caliper);
        ui::hline(lx, y + 24, std::max(1, dx), t.ecg_caliper);

        double dt_ms = (static_cast<double>(dx) / px_per_sec) * 1000.0;
        double small_sq = dt_ms / 40.0;
        int est_bpm = (dt_ms > 120.0) ? static_cast<int>(std::lround(60000.0 / dt_ms)) : 0;
        char cbuf[64];
        if (est_bpm > 0 && est_bpm <= 300) {
            std::snprintf(cbuf, sizeof(cbuf), "Süre: %d ms (%.1f kk) · ~%d /dk",
                          static_cast<int>(std::lround(dt_ms)), small_sq, est_bpm);
        } else {
            std::snprintf(cbuf, sizeof(cbuf), "Süre: %d ms (%.1f küçük kare)",
                          static_cast<int>(std::lround(dt_ms)), small_sq);
        }
        ui::draw_card(x + 96, y + 4, 210, 18, t.ecg_caliper, t.surface, t.ecg_bg);
        font::draw_line(cbuf, static_cast<float>(x + 201), static_cast<float>(y + 7), 0.56f, true, t.ecg_caliper, font::Align::Center, 200.0f);
    }
}

// Render authentic 12-Lead Multi-Lead Grid (4 cols x 3 rows: I,II,III | aVR,aVL,aVF | V1,V2,V3 | V4,V5,V6)
void render_12lead_grid(const UiContext& ctx, const EcgPattern& pat, int x, int y, int w, int h, const ThemeTokens& t) {
    ui::draw_ecg_grid(x, y, w, h, 4, t, false);
    ui::hline(x, y, w, t.border_strong);
    ui::hline(x, y + h - 1, w, t.border_strong);
    ui::vline(x, y, h, t.border_strong);
    ui::vline(x + w - 1, y, h, t.border_strong);

    int col_w = w / 4;
    int row_h = h / 3;
    // Standard clinical 4x3 column-major ordering
    static constexpr LeadId kOrder[3][4] = {
        { LeadId::I,   LeadId::aVR, LeadId::V1, LeadId::V4 },
        { LeadId::II,  LeadId::aVL, LeadId::V2, LeadId::V5 },
        { LeadId::III, LeadId::aVF, LeadId::V3, LeadId::V6 }
    };

    double px_per_sec = 58.0; // Shows ~1.5 seconds cleanly in each 92px cell
    double mv_scale   = 15.5;

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 4; ++c) {
            LeadId ld = kOrder[r][c];
            int cx = x + c * col_w;
            int cy = y + r * row_h;
            if (c > 0) ui::vline(cx, cy + 2, row_h - 4, t.border);
            if (r > 0) ui::hline(cx + 2, cy, col_w - 4, t.border);

            // Highlight lead tag in red if significant ST abnormality exists in this lead!
            auto lg = engine::compute_lead_gains(pat, ld);
            bool abn = (std::abs(lg.st_mv) >= 0.16) || lg.coved_brug || lg.dewinter;
            font::draw_line(lead_name(ld), static_cast<float>(cx + 4), static_cast<float>(cy + 2),
                            0.52f, true, abn ? t.danger : t.accent, font::Align::Left, 28.0f);

            int base_y = cy + (row_h * 58) / 100;
            int draw_w = col_w - 6;
            double t0 = ctx.sim_time - static_cast<double>(draw_w) / px_per_sec;
            int py = base_y;
            for (int i = 0; i < draw_w; ++i) {
                double mv = engine::sample_mv(pat, ld, t0 + static_cast<double>(i) / px_per_sec, nullptr);
                int ny = std::clamp(base_y - static_cast<int>(std::lround(mv * mv_scale)), cy + 4, cy + row_h - 4);
                if (i == 0) py = ny;
                ui::draw_trace_step(cx + 3 + i, py, ny, cy + 3, cy + row_h - 3, 1, t.ecg_trace);
                py = ny;
            }
        }
    }
}

void render_axis_wheel_top(const UiContext& ctx, const ThemeTokens& t) {
    ui::draw_card(10, 30, 380, 202, t.border, t.surface, t.bg);

    int deg = engine::axis_from_i_avf(ctx.axis_i_sign, ctx.axis_avf_sign);
    const char* cls = engine::classify_axis_tr(deg);

    // Left: 360-degree Hexaxial Reference Circle (cx=116, cy=132, r=70)
    int cx = 116, cy = 132, r = 68;
    ui::fill_circle(cx, cy, r + 2, t.border_strong);
    ui::fill_circle(cx, cy, r, t.ecg_bg);

    // Draw standard hexaxial axes lines: 0 (I), 60 (II), 90 (aVF), 120 (III), -30 (aVL), -150 (aVR)
    static constexpr int kAngles[6] = {0, 30, 60, 90, 120, 150};
    for (int a : kAngles) {
        double rad = static_cast<double>(a) * (engine::kPi / 180.0);
        int dx = static_cast<int>(std::lround(std::cos(rad) * (r - 2)));
        int dy = static_cast<int>(std::lround(std::sin(rad) * (r - 2)));
        ui::draw_line(cx - dx, cy - dy, cx + dx, cy + dy, 1, t.ecg_grid_major);
    }

    // Highlight Normal Axis arc (-30 deg to +90 deg) along rim
    for (int a = -30; a <= 90; a += 4) {
        double rad = static_cast<double>(a) * (engine::kPi / 180.0);
        int px = cx + static_cast<int>(std::lround(std::cos(rad) * (r - 2)));
        int py = cy + static_cast<int>(std::lround(std::sin(rad) * (r - 2)));
        ui::fill_rect(px - 1, py - 1, 3, 3, t.ok);
    }

    // Lead labels around wheel
    font::draw_line("I 0°",    static_cast<float>(cx + r + 5),  static_cast<float>(cy - 5),      0.48f, true, t.text_secondary, font::Align::Left, 36.0f);
    font::draw_line("aVF +90°",static_cast<float>(cx),          static_cast<float>(cy + r + 4),  0.48f, true, t.text_secondary, font::Align::Center, 56.0f);
    font::draw_line("-90°",    static_cast<float>(cx),          static_cast<float>(cy - r - 14), 0.48f, true, t.text_muted, font::Align::Center, 40.0f);
    font::draw_line("±180°",   static_cast<float>(cx - r - 4),  static_cast<float>(cy - 5),      0.48f, true, t.text_muted, font::Align::Right, 38.0f);
    font::draw_line("aVL",     static_cast<float>(cx + 58),     static_cast<float>(cy - 44),     0.46f, false, t.text_muted, font::Align::Left, 26.0f);
    font::draw_line("II",      static_cast<float>(cx + 42),     static_cast<float>(cy + 58),     0.46f, false, t.text_muted, font::Align::Left, 20.0f);
    font::draw_line("aVR",     static_cast<float>(cx - 58),     static_cast<float>(cy - 44),     0.46f, false, t.text_muted, font::Align::Right, 26.0f);

    // Live Vector Arrow pointing to calculated axis!
    double vrad = static_cast<double>(deg) * (engine::kPi / 180.0);
    int vx = cx + static_cast<int>(std::lround(std::cos(vrad) * (r - 10)));
    int vy = cy + static_cast<int>(std::lround(std::sin(vrad) * (r - 10)));
    Color vclr = (deg >= -30 && deg <= 90) ? t.ok : ((deg < -30 && deg >= -90) ? t.warn : t.danger);
    ui::draw_line(cx, cy, vx, vy, 3, vclr);
    ui::fill_circle(vx, vy, 4, vclr);
    ui::fill_circle(cx, cy, 3, t.text_primary);

    // Right Panel: Readout + Live Mini Lead I & aVF QRS preview
    ui::draw_card(224, 40, 156, 182, t.border, t.bg, t.surface);
    font::draw_line("Heksaksiyel Aks", 232.0f, 47.0f, 0.62f, true, t.text_muted, font::Align::Left, 140.0f);

    char dstr[20];
    std::snprintf(dstr, sizeof(dstr), "%+d°", deg);
    font::draw_line(dstr, 232.0f, 64.0f, 1.20f, true, vclr, font::Align::Left, 130.0f);
    font::draw_line(cls, 232.0f, 92.0f, 0.56f, true, t.text_primary, font::Align::Left, 144.0f);
    ui::hline(232, 110, 140, t.border);

    // Live mini Lead I and Lead aVF wave strips reflecting chosen axis!
    SandboxParams sb{};
    sb.active   = true;
    sb.bpm      = 72;
    sb.axis_deg = deg;
    LeadId mini_leads[2] = {LeadId::I, LeadId::aVF};
    for (int k = 0; k < 2; ++k) {
        int my = 116 + k * 50;
        ui::draw_ecg_grid(232, my, 140, 44, 4, t, false);
        font::draw_line(lead_name(mini_leads[k]), 236.0f, static_cast<float>(my + 2), 0.50f, true, t.accent, font::Align::Left, 28.0f);
        int by = my + 24;
        int py = by;
        for (int i = 0; i < 134; ++i) {
            double mv = engine::sample_mv(kEcgCatalog[0], mini_leads[k], ctx.sim_time - 1.2 + i / 95.0, &sb);
            int ny = std::clamp(by - static_cast<int>(std::lround(mv * 16.0)), my + 4, my + 40);
            if (i == 0) py = ny;
            ui::draw_trace_step(235 + i, py, ny, my + 3, my + 41, 1, t.ecg_trace);
            py = ny;
        }
    }
}

void render_qtc_top(const UiContext& ctx, const ThemeTokens& t) {
    ui::draw_card(12, 30, 376, 200, t.border, t.surface, t.bg);

    int baz = engine::compute_qtc_bazett(ctx.qtc_qt_ms, ctx.qtc_bpm);
    int fri = engine::compute_qtc_fridericia(ctx.qtc_qt_ms, ctx.qtc_bpm);
    Color rclr = (baz >= 500) ? t.danger : ((baz >= 450) ? t.warn : t.ok);
    const char* risk_tr = (baz >= 500) ? "KRİTİK UZUN QT — Torsades Riski!"
                        : ((baz >= 450) ? "Sınırda / Uzamış QTc — İlaç & K+/Mg++ Bak"
                                        : "Normal QTc Aralığı (<450 ms)");

    font::draw_line("QTc & Risk Hesaplayıcı", 24.0f, 40.0f, 0.72f, true, t.text_primary, font::Align::Left, 240.0f);
    char inp[48];
    std::snprintf(inp, sizeof(inp), "QT: %d ms · Nabız: %d /dk", ctx.qtc_qt_ms, ctx.qtc_bpm);
    font::draw_line(inp, 376.0f, 42.0f, 0.58f, true, t.text_secondary, font::Align::Right, 170.0f);
    ui::hline(24, 58, 352, t.border);

    // Big Bazett & Fridericia cards
    ui::draw_card(24, 68, 170, 74, rclr, t.bg, t.surface);
    font::draw_line("Bazett QTc (Standart)", 34.0f, 75.0f, 0.56f, true, t.text_muted, font::Align::Left, 150.0f);
    char bstr[24];
    std::snprintf(bstr, sizeof(bstr), "%d ms", baz);
    font::draw_line(bstr, 34.0f, 94.0f, 1.25f, true, rclr, font::Align::Left, 150.0f);

    ui::draw_card(206, 68, 170, 74, t.border, t.bg, t.surface);
    font::draw_line("Fridericia QTc (Hızlı/Yavaş)", 216.0f, 75.0f, 0.54f, true, t.text_muted, font::Align::Left, 154.0f);
    char fstr[24];
    std::snprintf(fstr, sizeof(fstr), "%d ms", fri);
    font::draw_line(fstr, 216.0f, 94.0f, 1.25f, true, t.accent, font::Align::Left, 150.0f);

    // Visual QTc Risk Bar (320 ms .. 560 ms)
    int bx = 24, by = 158, bw = 352, bh = 16;
    // Green (320..450), Amber (450..500), Red (500..560)
    int w_ok   = (bw * (450 - 320)) / 240;
    int w_warn = (bw * (500 - 450)) / 240;
    int w_red  = bw - w_ok - w_warn;
    ui::fill_rect(bx, by, w_ok, bh, t.ok);
    ui::fill_rect(bx + w_ok, by, w_warn, bh, t.warn);
    ui::fill_rect(bx + w_ok + w_warn, by, w_red, bh, t.danger);

    int clamped = std::clamp(baz, 320, 560);
    int mx = bx + ((clamped - 320) * bw) / 240;
    ui::fill_rect(mx - 2, by - 4, 5, bh + 8, t.text_primary);

    font::draw_line("320", static_cast<float>(bx), static_cast<float>(by + 20), 0.50f, false, t.text_muted, font::Align::Left, 32.0f);
    font::draw_line("450", static_cast<float>(bx + w_ok), static_cast<float>(by + 20), 0.50f, true, t.text_secondary, font::Align::Center, 32.0f);
    font::draw_line("500", static_cast<float>(bx + w_ok + w_warn), static_cast<float>(by + 20), 0.50f, true, t.danger, font::Align::Center, 32.0f);
    font::draw_line("560 ms", static_cast<float>(bx + bw), static_cast<float>(by + 20), 0.50f, false, t.text_muted, font::Align::Right, 48.0f);

    font::draw_line(risk_tr, 200.0f, 202.0f, 0.64f, true, rclr, font::Align::Center, 356.0f);
}

void render_settings_preview_top(const UiContext& ctx, const ThemeTokens& t) {
    render_single_strip(ctx, kEcgCatalog[0], LeadId::II, nullptr, 10, 30, 380, 146, t, false);
    ui::draw_card(10, 182, 380, 50, t.border, t.surface, t.bg);
    char line1[64];
    std::snprintf(line1, sizeof(line1), "Canlı Tema Önizleme · %s", theme::theme_name_tr(ctx.config.theme));
    font::draw_line(line1, 20.0f, 190.0f, 0.68f, true, t.accent, font::Align::Left, 360.0f);
    font::draw_line("EKG3DS v1.0 · 52 Patoloji · 12 Derivasyon · 4 Quiz Modu · Canlı Lab",
                    20.0f, 209.0f, 0.54f, false, t.text_secondary, font::Align::Left, 360.0f);
}

} // namespace

void render_top(const UiContext& ctx, int stereo_px) {
    ThemeTokens t = theme::make_tokens(ctx.config.theme);
    ui::set_stereo_offset(0);
    font::set_stereo_offset(0);
    ui::fill_rect(0, 0, theme::kTopWidth, theme::kTopHeight, t.bg);

    render_top_bar(ctx, t);

    ui::set_stereo_offset(stereo_px);
    font::set_stereo_offset(stereo_px);

    if (ctx.modal == UiModal::Settings) {
        render_settings_preview_top(ctx, t);
        ui::set_stereo_offset(0);
        font::set_stereo_offset(0);
        return;
    }

    // Tools: Axis Wheel or QTc Gauge have dedicated full visual displays
    if (ctx.active_tab == MainTab::Tools && ctx.modal == UiModal::None) {
        if (ctx.tool_mode == ToolSubMode::Axis) {
            render_axis_wheel_top(ctx, t);
            ui::set_stereo_offset(0);
            font::set_stereo_offset(0);
            return;
        }
        if (ctx.tool_mode == ToolSubMode::Qtc) {
            render_qtc_top(ctx, t);
            ui::set_stereo_offset(0);
            font::set_stereo_offset(0);
            return;
        }
    }

    // Active ECG Pattern Strip or 12-Lead Grid
    const EcgPattern& pat = ctx.current_display_pattern();
    bool is_quiz_blind = (ctx.active_tab == MainTab::Quiz && ctx.quiz.active && !ctx.quiz.answered && !ctx.quiz.finished && ctx.modal != UiModal::GlobalSearch);
    const SandboxParams* sb = (ctx.active_tab == MainTab::Tools && ctx.tool_mode == ToolSubMode::Sandbox) ? &ctx.sandbox : nullptr;

    if (ctx.current_use_12lead()) {
        render_12lead_grid(ctx, pat, 8, 28, 384, 158, t);
    } else {
        render_single_strip(ctx, pat, ctx.current_lead(), sb, 8, 28, 384, 158, t, is_quiz_blind);
    }

    // Bottom Contextual Info Strip on Top Screen (y=190..234, h=44)
    ui::draw_card(8, 190, 384, 44, t.border, t.surface, t.bg);

    if (ctx.active_tab == MainTab::Quiz && ctx.quiz.active) {
        if (ctx.quiz.finished) {
            char fbuf[72];
            std::snprintf(fbuf, sizeof(fbuf), "Quiz Bitti!  Skor: %u  ·  Doğru: %u/%d",
                          static_cast<unsigned>(ctx.quiz.score),
                          static_cast<unsigned>(ctx.quiz.correct_count),
                          ctx.quiz.question_num);
            font::draw_line(fbuf, 200.0f, 196.0f, 0.72f, true, t.accent, font::Align::Center, 370.0f);
            font::draw_line("İstatistiklerin SD karta kaydedildi. Yeni tur için dokun.",
                            200.0f, 215.0f, 0.54f, false, t.text_secondary, font::Align::Center, 370.0f);
        } else if (!ctx.quiz.answered) {
            char qhdr[72];
            if (ctx.quiz.mode == QuizMode::Emergency) {
                std::snprintf(qhdr, sizeof(qhdr), "ACİL NÖBET · Süre: %dsn · Skor: %u · Kombo ×%u",
                              ctx.quiz.time_left_sec, static_cast<unsigned>(ctx.quiz.score), static_cast<unsigned>(ctx.quiz.combo));
            } else {
                std::snprintf(qhdr, sizeof(qhdr), "Soru %d/%d · Skor: %u · Kombo ×%u",
                              ctx.quiz.question_num, ctx.quiz.total_questions,
                              static_cast<unsigned>(ctx.quiz.score), static_cast<unsigned>(ctx.quiz.combo));
            }
            font::draw_line(qhdr, 18.0f, 196.0f, 0.60f, true, t.accent, font::Align::Left, 290.0f);
            if (ctx.quiz.mode == QuizMode::Emergency) {
                for (int lv = 0; lv < 3; ++lv) {
                    ui::draw_heart(348 + lv * 13, 197, lv < ctx.quiz.lives ? t.danger : t.border);
                }
            }
            font::draw_line("Bu EKG hangisi? (Alt ekrandan seç · L: Dondur · R: 12-Der · Y: Pergel)",
                            18.0f, 214.0f, 0.52f, false, t.text_secondary, font::Align::Left, 368.0f);
        } else {
            bool ok = (ctx.quiz.picked_slot == ctx.quiz.current.correct_slot);
            char res[84];
            std::snprintf(res, sizeof(res), "%s %s", ok ? "✓ DOĞRU:" : "✕ DOĞRU CEVAP:", pat.name_tr);
            font::draw_line(res, 18.0f, 195.0f, 0.64f, true, ok ? t.ok : t.danger, font::Align::Left, 368.0f);
            font::draw_line(pat.criteria, 18.0f, 213.0f, 0.54f, false, t.text_secondary, font::Align::Left, 368.0f);
        }
    } else if (sb && sb->active) {
        char s1[96];
        std::snprintf(s1, sizeof(s1), "CANLI LAB  ·  K+: %.1f mEq/L  ·  Hız: %d  ·  PR: %d ms  ·  QRS: %d ms",
                      static_cast<double>(sb->potassium_meq), sb->bpm, sb->pr_ms, sb->qrs_ms);
        font::draw_line(s1, 18.0f, 195.0f, 0.56f, true, t.accent, font::Align::Left, 368.0f);

        const char* effect = "Normal fizyolojik EKG parametreleri.";
        if (sb->potassium_meq >= 7.2f)      effect = "Ağır Hiperkalemi: P kaybı, geniş QRS ve Sine-Wave tehlikesi!";
        else if (sb->potassium_meq >= 5.6f) effect = "Hiperkalemi: Dar tabanlı sivri çadır T ve uzayan PR/QRS.";
        else if (sb->potassium_meq <= 3.3f) effect = "Hipokalemi: Düzleşmiş T + T ardında belirgin pozitif U dalgası.";
        else if (sb->st_shift_mv >= 0.15f)  effect = "ST Elevasyonu: Akut transmural iskemi / STEMI veya Perikardit.";
        else if (sb->st_shift_mv <= -0.12f) effect = "ST Depresyonu: Subendokardiyal iskemi veya resiprokal değişiklik.";
        else if (sb->pr_ms > 200)           effect = "Uzamış PR (>200 ms): 1. Derece AV Blok paterni.";
        else if (sb->qrs_ms >= 120)         effect = "Geniş QRS (≥120 ms): Dal bloğu, hiperkalemi veya ventriküler ileti.";
        font::draw_line(effect, 18.0f, 213.0f, 0.54f, false, t.text_secondary, font::Align::Left, 368.0f);
    } else if (ctx.active_tab == MainTab::Basics) {
        const auto& fc = kFundamentals[static_cast<size_t>(ctx.basics_cursor) % kFundamentalCount];
        ui::draw_card(16, 195, 58, 16, t.accent, t.accent_subtle, t.surface);
        font::draw_line(fc.badge, 45.0f, 197.0f, 0.50f, true, t.accent, font::Align::Center, 54.0f);
        font::draw_line(fc.title, 80.0f, 195.0f, 0.64f, true, t.text_primary, font::Align::Left, 304.0f);
        font::draw_line(fc.subtitle, 16.0f, 214.0f, 0.54f, false, t.text_secondary, font::Align::Left, 368.0f);
    } else {
        // Library & Default info footer
        Color uc = urgency_color(pat.urgency, t);
        ui::draw_card(14, 195, 50, 16, uc, blend_color(t.surface, uc, 36), t.surface);
        font::draw_line(urgency_name_tr(pat.urgency), 39.0f, 197.0f, 0.48f, true, uc, font::Align::Center, 46.0f);
        font::draw_line(pat.name_tr, 70.0f, 195.0f, 0.64f, true, t.text_primary, font::Align::Left, 210.0f);

        char ints[48];
        std::snprintf(ints, sizeof(ints), "PR:%u QRS:%u QT:%u",
                      static_cast<unsigned>(pat.pr_ms),
                      static_cast<unsigned>(pat.qrs_ms),
                      static_cast<unsigned>(pat.qt_ms));
        font::draw_line(ints, 386.0f, 196.0f, 0.50f, true, t.text_muted, font::Align::Right, 110.0f);
        font::draw_line(pat.criteria, 14.0f, 214.0f, 0.54f, false, t.text_secondary, font::Align::Left, 372.0f);
    }

    ui::set_stereo_offset(0);
    font::set_stereo_offset(0);
}

} // namespace app_ui
} // namespace ekg3ds
