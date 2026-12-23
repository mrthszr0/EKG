#pragma once

#include "ecg_catalog.hpp"
#include "ecg_models.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <string>
#include <vector>

namespace ekg3ds {

enum class QuizMode : uint8_t {
    Classic    = 0, // 10 soruluk klasik ritim/EKG tanıma
    Emergency  = 1, // Acil Nöbet: 90 sn · 3 Can · Kritik EKG'ler
    Lead12     = 2, // 12-Derivasyon Lokalizasyon (MI, Blok, Brugada, LVH, PE)
    WeakSpots  = 3  // Zayıf Nokta Antrenmanı (en çok yanlış yapılanlar)
};

struct QuizQuestion {
    uint16_t                  correct_id = 1;
    std::array<uint16_t, 4>   option_ids = {1, 2, 3, 4};
    int                       correct_slot = 0; // 0..3
    bool                      force_12lead = false;
};

struct QuizSession {
    QuizMode mode             = QuizMode::Classic;
    bool     active           = false;
    bool     finished         = false;
    bool     answered         = false;
    int      picked_slot      = -1;

    int      question_num     = 0;
    int      total_questions  = 10;
    uint32_t score            = 0;
    uint32_t correct_count    = 0;
    uint32_t combo            = 0;
    int      lives            = 3;      // Used in Emergency mode
    int      time_left_sec    = 90;     // Used in Emergency mode
    uint32_t rng_state        = 0xC0FFEE17u;

    QuizQuestion              current{};
    std::vector<uint16_t>     recent_ids;

    uint32_t next_rand() noexcept {
        uint32_t x = rng_state ? rng_state : 0x12345678u;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        rng_state = x;
        return x;
    }

    std::vector<uint16_t> build_pool(const UserStats& stats) const {
        std::vector<uint16_t> pool;
        if (mode == QuizMode::Emergency) {
            for (const auto& p : kEcgCatalog) {
                if (p.urgency == Urgency::Critical) pool.push_back(p.id);
            }
        } else if (mode == QuizMode::Lead12) {
            for (const auto& p : kEcgCatalog) {
                if (p.prefer_12lead) pool.push_back(p.id);
            }
        } else if (mode == QuizMode::WeakSpots) {
            // Prioritize patterns with wrong answers or lowest accuracy, then unseen
            struct Scored { uint16_t id; int weight; };
            std::vector<Scored> ranked;
            for (const auto& p : kEcgCatalog) {
                const PatternStat* st = stats.find(p.id);
                int w = 50; // unseen baseline
                if (st && st->seen > 0) {
                    int err_pct = (static_cast<int>(st->wrong) * 100) / static_cast<int>(st->seen);
                    w = err_pct + static_cast<int>(st->wrong) * 20 - static_cast<int>(st->correct) * 3;
                }
                ranked.push_back(Scored{p.id, w});
            }
            std::sort(ranked.begin(), ranked.end(), [](const Scored& a, const Scored& b) {
                if (a.weight != b.weight) return a.weight > b.weight;
                return a.id < b.id;
            });
            size_t take = std::min<size_t>(16, ranked.size());
            for (size_t i = 0; i < take; ++i) pool.push_back(ranked[i].id);
        } else {
            for (const auto& p : kEcgCatalog) pool.push_back(p.id);
        }
        if (pool.empty()) {
            for (const auto& p : kEcgCatalog) pool.push_back(p.id);
        }
        return pool;
    }

    void generate_next_question(const UserStats& stats) {
        auto pool = build_pool(stats);
        // Filter out recent_ids so we never repeat immediately
        std::vector<uint16_t> cands;
        for (uint16_t id : pool) {
            if (std::find(recent_ids.begin(), recent_ids.end(), id) == recent_ids.end()) {
                cands.push_back(id);
            }
        }
        if (cands.empty()) {
            recent_ids.clear();
            cands = pool;
        }

        uint16_t ans_id = cands[next_rand() % cands.size()];
        recent_ids.push_back(ans_id);
        if (recent_ids.size() > 10) recent_ids.erase(recent_ids.begin());

        const EcgPattern* pat = find_pattern_by_id(ans_id);
        if (!pat) pat = &kEcgCatalog[0];

        QuizQuestion q{};
        q.correct_id   = pat->id;
        q.force_12lead = (mode == QuizMode::Lead12) || pat->prefer_12lead;

        std::vector<uint16_t> opts;
        opts.push_back(pat->id);
        for (int i = 0; i < 3; ++i) {
            uint16_t d = pat->distractors[i];
            if (find_pattern_by_id(d) && std::find(opts.begin(), opts.end(), d) == opts.end()) {
                opts.push_back(d);
            }
        }
        while (opts.size() < 4) {
            uint16_t rnd = kEcgCatalog[next_rand() % kCatalogSize].id;
            if (std::find(opts.begin(), opts.end(), rnd) == opts.end()) opts.push_back(rnd);
        }
        // Deterministic Fisher-Yates shuffle
        for (int i = 3; i > 0; --i) {
            int j = static_cast<int>(next_rand() % static_cast<uint32_t>(i + 1));
            std::swap(opts[static_cast<size_t>(i)], opts[static_cast<size_t>(j)]);
        }
        for (int i = 0; i < 4; ++i) {
            q.option_ids[static_cast<size_t>(i)] = opts[static_cast<size_t>(i)];
            if (opts[static_cast<size_t>(i)] == pat->id) q.correct_slot = i;
        }

        current     = q;
        answered    = false;
        picked_slot = -1;
        ++question_num;
    }

    void start(QuizMode m, uint32_t seed, const UserStats& stats) {
        mode            = m;
        active          = true;
        finished        = false;
        answered        = false;
        picked_slot     = -1;
        question_num    = 0;
        total_questions = (m == QuizMode::Emergency) ? 999 : 10;
        score           = 0;
        correct_count   = 0;
        combo           = 0;
        lives           = 3;
        time_left_sec   = 90;
        rng_state       = seed ? seed : 0xA5A55A5Au;
        recent_ids.clear();
        generate_next_question(stats);
    }

    // Submit answer slot 0..3; returns true if correct
    bool submit(int slot, UserStats& stats) {
        if (!active || finished || answered || slot < 0 || slot > 3) return false;
        answered    = true;
        picked_slot = slot;
        bool ok     = (slot == current.correct_slot);
        stats.record_answer(current.correct_id, ok);

        if (ok) {
            ++correct_count;
            ++combo;
            score += 100u + (combo > 1 ? (combo - 1u) * 25u : 0u);
            if (mode == QuizMode::Emergency && score > stats.best_arcade_score) {
                stats.best_arcade_score = score;
            }
        } else {
            combo = 0;
            if (mode == QuizMode::Emergency) {
                --lives;
                if (lives <= 0) finished = true;
            }
        }
        return ok;
    }

    void advance(const UserStats& stats) {
        if (!active || finished) return;
        if (mode != QuizMode::Emergency && question_num >= total_questions) {
            finished = true;
            return;
        }
        if (mode == QuizMode::Emergency && (lives <= 0 || time_left_sec <= 0)) {
            finished = true;
            return;
        }
        generate_next_question(stats);
    }

    bool tick_emergency_second() noexcept {
        if (!active || finished || mode != QuizMode::Emergency || answered) return false;
        if (time_left_sec > 0) --time_left_sec;
        if (time_left_sec <= 0) {
            finished = true;
            return true;
        }
        return false;
    }
};

namespace search {

inline std::string fold_tr(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (c < 0x80) {
            out.push_back(c == 'I' ? 'i' : static_cast<char>(std::tolower(c)));
        } else if (i + 1 < s.size()) {
            unsigned char n = static_cast<unsigned char>(s[i + 1]);
            if (c == 0xC4 && (n == 0xB0 || n == 0xB1)) { out.push_back('i'); ++i; }
            else if (c == 0xC3 && (n == 0x87 || n == 0xA7)) { out += "\xC3\xA7"; ++i; }
            else if (c == 0xC4 && (n == 0x9E || n == 0x9F)) { out += "\xC4\x9F"; ++i; }
            else if (c == 0xC3 && (n == 0x96 || n == 0xB6)) { out += "\xC3\xB6"; ++i; }
            else if (c == 0xC5 && (n == 0x9E || n == 0x9F)) { out += "\xC5\x9F"; ++i; }
            else if (c == 0xC3 && (n == 0x9C || n == 0xBC)) { out += "\xC3\xBC"; ++i; }
            else { out.push_back(static_cast<char>(c)); }
        } else {
            out.push_back(static_cast<char>(c));
        }
    }
    return out;
}

inline std::vector<size_t> query_catalog(const std::string& raw_query) {
    std::vector<size_t> hits;
    std::string needle = fold_tr(raw_query);
    while (!needle.empty() && needle.front() == ' ') needle.erase(0, 1);
    while (!needle.empty() && needle.back() == ' ') needle.pop_back();
    if (needle.empty()) return hits;

    for (size_t i = 0; i < kCatalogSize; ++i) {
        const auto& p = kEcgCatalog[i];
        if (fold_tr(p.name_tr).find(needle) != std::string::npos ||
            fold_tr(p.short_code).find(needle) != std::string::npos ||
            fold_tr(p.criteria).find(needle) != std::string::npos ||
            fold_tr(p.clue).find(needle) != std::string::npos ||
            fold_tr(category_name_tr(p.category)).find(needle) != std::string::npos) {
            hits.push_back(i);
        }
    }
    return hits;
}

} // namespace search
} // namespace ekg3ds
