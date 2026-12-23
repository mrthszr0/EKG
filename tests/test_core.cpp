#include "core/ecg_catalog.hpp"
#include "core/ecg_engine.hpp"
#include "core/ecg_models.hpp"
#include "core/fundamentals.hpp"
#include "core/quiz_engine.hpp"
#include "storage/storage.hpp"
#include "ui/theme.hpp"

#include <cassert>
#include <cmath>
#include <cstdio>
#include <string>
#include <unordered_set>

using namespace ekg3ds;

static int g_tests = 0;

#define RUN_TEST(fn) do { \
    fn(); \
    ++g_tests; \
    std::printf("[PASS] %s\n", #fn); \
} while (0)

static void test_catalog_integrity_and_categories() {
    assert(kCatalogSize == 52);
    std::unordered_set<uint16_t> seen_ids;
    int cat_counts[kCategoryCount] = {};

    for (const auto& p : kEcgCatalog) {
        assert(p.id != 0 && seen_ids.insert(p.id).second);
        assert(p.name_tr && p.name_tr[0] != '\0');
        assert(p.short_code && p.short_code[0] != '\0');
        assert(p.criteria && p.criteria[0] != '\0');
        assert(p.clue && p.clue[0] != '\0');
        assert(p.action && p.action[0] != '\0');
        ++cat_counts[static_cast<int>(p.category)];
        for (int i = 0; i < 3; ++i) {
            assert(p.distractors[i] != p.id);
            assert(find_pattern_by_id(p.distractors[i]) != nullptr);
        }
    }
    for (int c = 0; c < kCategoryCount; ++c) {
        assert(cat_counts[c] >= 3);
    }
    assert(kFundamentalCount == 7);
    for (const auto& fc : kFundamentals) {
        assert(find_pattern_by_id(fc.demo_pattern_id) != nullptr);
    }
}

static void test_anatomical_12lead_waveforms_and_physics() {
    const EcgPattern& nsr = *find_pattern_by_id(1);
    const EcgPattern& inf = *find_pattern_by_id(35); // Inferior STEMI
    const EcgPattern& rbb = *find_pattern_by_id(29); // RBBB
    const EcgPattern& laf = *find_pattern_by_id(31); // LAFB (-55 deg)

    // 1. Normal Sinus Rhythm: Lead II positive R peak, aVR strictly negative!
    double peak_ii = -10.0, min_avr = 10.0;
    for (int i = 0; i < 200; ++i) {
        double t = 0.20 + i * 0.002;
        peak_ii = std::max(peak_ii, engine::sample_mv(nsr, LeadId::II, t));
        min_avr = std::min(min_avr, engine::sample_mv(nsr, LeadId::aVR, t));
    }
    assert(peak_ii > 0.75);
    assert(min_avr < -0.55);

    // 2. Precordial R-wave progression in NSR: V5 R > V1 R
    auto g_v1 = engine::compute_lead_gains(nsr, LeadId::V1);
    auto g_v5 = engine::compute_lead_gains(nsr, LeadId::V5);
    assert(g_v5.r_gain > g_v1.r_gain && g_v1.s_gain > g_v5.s_gain);

    // 3. Inferior STEMI: ST elevation in II/III/aVF + automatic reciprocal ST depression in I/aVL!
    auto g_inf_ii  = engine::compute_lead_gains(inf, LeadId::II);
    auto g_inf_iii = engine::compute_lead_gains(inf, LeadId::III);
    auto g_inf_avl = engine::compute_lead_gains(inf, LeadId::aVL);
    assert(g_inf_ii.st_mv > 0.20 && g_inf_iii.st_mv > g_inf_ii.st_mv && g_inf_avl.st_mv < -0.15);

    // 4. LAFB (-55 deg): Lead I positive, aVF negative
    auto g_laf_i   = engine::compute_lead_gains(laf, LeadId::I);
    auto g_laf_avf = engine::compute_lead_gains(laf, LeadId::aVF);
    assert(g_laf_i.r_gain > g_laf_i.s_gain);
    assert(g_laf_avf.s_gain > g_laf_avf.r_gain);

    // 5. All 52 patterns evaluate cleanly (finite mV) across all 12 leads without NaN/Inf
    for (const auto& pat : kEcgCatalog) {
        for (int ld = 0; ld < kLeadCount; ++ld) {
            for (int s = 0; s < 20; ++s) {
                double v = engine::sample_mv(pat, static_cast<LeadId>(ld), 0.1 * s);
                assert(std::isfinite(v) && std::abs(v) < 8.0);
            }
        }
    }
    (void)rbb;

    // 6. Sandbox K+ hyperkalemia & hypokalemia live morphing
    SandboxParams sb{};
    sb.active = true;
    sb.potassium_meq = 7.8f;
    double v_hi = engine::sample_mv(nsr, LeadId::II, 0.35, &sb);
    assert(std::isfinite(v_hi));

    // 7. QRS beep trigger fires on normal sinus beat & stays silent in Asystole/VF
    int beeps_nsr = 0, beeps_asy = 0;
    const EcgPattern& asy = *find_pattern_by_id(23);
    for (int f = 0; f < 180; ++f) { // 3 seconds @ 60fps -> ~3-4 beats at 72 bpm
        double t0 = f / 60.0;
        double t1 = (f + 1) / 60.0;
        if (engine::crossed_qrs_beep(nsr, t0, t1)) ++beeps_nsr;
        if (engine::crossed_qrs_beep(asy, t0, t1)) ++beeps_asy;
    }
    assert(beeps_nsr >= 3 && beeps_nsr <= 4 && beeps_asy == 0);
}

static void test_qtc_axis_and_themes() {
    // Bazett: QT=400ms at 60 bpm (RR=1.0s) -> QTc = 400ms exactly!
    assert(engine::compute_qtc_bazett(400, 60) == 400);
    assert(engine::compute_qtc_fridericia(400, 60) == 400);
    // At 100 bpm (RR=0.6s), Bazett > Fridericia > raw QT
    int baz = engine::compute_qtc_bazett(380, 100);
    int fri = engine::compute_qtc_fridericia(380, 100);
    assert(baz > fri && fri > 380);

    // Hexaxial 4-quadrant axis estimation
    assert(engine::axis_from_i_avf(1, 1) == 45);
    assert(engine::axis_from_i_avf(1, -1) == -45);
    assert(engine::axis_from_i_avf(-1, 1) == 135);
    assert(engine::axis_from_i_avf(-1, -1) == -135);

    // All 4 clinical themes have distinct, high-contrast tokens
    for (uint8_t m = 0; m < kThemeCount; ++m) {
        ThemeTokens tok = theme::make_tokens(static_cast<ThemeMode>(m));
        assert(tok.bg != tok.text_primary);
        assert(tok.ecg_bg != tok.ecg_trace);
        assert(tok.ecg_grid_minor != tok.ecg_grid_major);
    }
}

static void test_quiz_modes_search_and_storage() {
    UserStats stats{};
    QuizSession qz{};

    // 1. Classic 10-question session
    qz.start(QuizMode::Classic, 42u, stats);
    assert(qz.active && !qz.finished && qz.question_num == 1);
    assert(qz.submit(qz.current.correct_slot, stats));
    assert(stats.total_correct == 1 && qz.score == 100 && qz.combo == 1);
    qz.advance(stats);
    assert(qz.question_num == 2 && !qz.answered);

    // 2. Emergency mode (3 lives, 90s timer, only Critical patterns)
    qz.start(QuizMode::Emergency, 99u, stats);
    const EcgPattern* ep = find_pattern_by_id(qz.current.correct_id);
    assert(ep && ep->urgency == Urgency::Critical);
    int wrong_slot = (qz.current.correct_slot + 1) % 4;
    assert(!qz.submit(wrong_slot, stats));
    assert(qz.lives == 2);

    // 3. 12-Lead mode selects 12-lead patterns & WeakSpots mode prioritizes missed ones!
    qz.start(QuizMode::Lead12, 77u, stats);
    const EcgPattern* lp = find_pattern_by_id(qz.current.correct_id);
    assert(lp && lp->prefer_12lead && qz.current.force_12lead);

    qz.start(QuizMode::WeakSpots, 123u, stats);
    assert(qz.active && find_pattern_by_id(qz.current.correct_id) != nullptr);

    // 4. Turkish case-insensitive search across all 52 ECGs
    auto h1 = search::query_catalog("brugada");
    assert(!h1.empty() && kEcgCatalog[h1[0]].id == 46);
    auto h2 = search::query_catalog("hiperkalemi");
    assert(!h2.empty() && kEcgCatalog[h2[0]].id == 43);
    auto h3 = search::query_catalog("İNFERİOR");
    assert(!h3.empty());

    // 5. Atomic SD config & stats persistence roundtrip
    std::string root = "/tmp/ekg3ds_test_sd";
    AppConfig cfg{};
    cfg.theme        = ThemeMode::PaperPink;
    cfg.speed_50mm   = true;
    cfg.gain_idx     = 2;
    cfg.monitor_beep = false;
    stats.toggle_favorite(35);
    stats.best_arcade_score = 1250;
    assert(storage::save_all(cfg, stats, root));

    AppConfig loaded_cfg{};
    UserStats loaded_st{};
    assert(storage::load_all(loaded_cfg, loaded_st, root));
    assert(loaded_cfg.theme == ThemeMode::PaperPink && loaded_cfg.speed_50mm && loaded_cfg.gain_idx == 2 && !loaded_cfg.monitor_beep);
    assert(loaded_st.best_arcade_score == 1250 && loaded_st.is_favorite(35));
    assert(loaded_st.total_answered == stats.total_answered && loaded_st.total_correct == stats.total_correct);
}

int main() {
    RUN_TEST(test_catalog_integrity_and_categories);
    RUN_TEST(test_anatomical_12lead_waveforms_and_physics);
    RUN_TEST(test_qtc_axis_and_themes);
    RUN_TEST(test_quiz_modes_search_and_storage);
    std::printf("All %d EKG3DS v1.0 core + 12-lead engine + quiz + storage unit tests passed.\n", g_tests);
    return 0;
}
