#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace ekg3ds {

inline constexpr uint32_t kSchemaVersion = 1;
inline constexpr int      kLeadCount     = 12;

enum class LeadId : uint8_t {
    I   = 0,
    II  = 1,
    III = 2,
    aVR = 3,
    aVL = 4,
    aVF = 5,
    V1  = 6,
    V2  = 7,
    V3  = 8,
    V4  = 9,
    V5  = 10,
    V6  = 11
};

inline const char* lead_name(LeadId l) noexcept {
    static constexpr const char* kNames[12] = {
        "I", "II", "III", "aVR", "aVL", "aVF",
        "V1", "V2", "V3", "V4", "V5", "V6"
    };
    return kNames[static_cast<uint8_t>(l) % 12u];
}

enum class EcgCategory : uint8_t {
    Sinus        = 0, // Sinüs Ritimleri
    Atrial       = 1, // Atriyal Aritmiler
    Junctional   = 2, // Kavşak & SVT
    Ventricular  = 3, // Ventriküler Aritmiler
    AvBlocks     = 4, // AV Bloklar
    BundleBlocks = 5, // Dal Blokları & WPW
    Ischemia     = 6, // İskemi & MI
    Electrolyte  = 7, // Elektrolit & İlaç
    Special      = 8  // Özel & Pacemaker
};

inline constexpr int kCategoryCount = 9;

inline const char* category_name_tr(EcgCategory c) noexcept {
    static constexpr const char* kCat[kCategoryCount] = {
        "Sinüs", "Atriyal", "Kavşak/SVT", "Ventriküler",
        "AV Bloklar", "Dal & WPW", "İskemi & MI", "Elektrolit", "Özel & Pace"
    };
    return kCat[static_cast<uint8_t>(c) % kCategoryCount];
}

enum class Urgency : uint8_t {
    Info     = 0, // Normal / Bilgi
    Caution  = 1, // Dikkat / İzlem
    Critical = 2  // Acil!
};

enum class RhythmMode : uint8_t {
    Regular = 0,
    SinusArrhythmia,
    SinusPause,
    Afib,
    Aflutter2to1,
    Aflutter4to1,
    AflutterVar,
    Mat,
    Pac,
    JunctionalEscape,
    JunctionalAccel,
    Avnrt,
    PvcSingle,
    PvcBigeminy,
    PvcTrigeminy,
    PvcCouplet,
    VtMono,
    Torsades,
    VfibCoarse,
    VfibFine,
    Aivr,
    Asystole,
    Mobitz1,
    Mobitz2,
    AvBlock2to1,
    CompleteBlock,
    PacedAai,
    PacedVvi,
    PacedDdd,
    LooseLeadArtifact
};

enum class MorphFlag : uint32_t {
    None         = 0u,
    Rbbb         = 1u << 0,
    Lbbb         = 1u << 1,
    WpwDelta     = 1u << 2,
    Lvh          = 1u << 3,
    Rvh          = 1u << 4,
    PeakedT      = 1u << 5,
    SineWaveK    = 1u << 6,
    HypoKUWave   = 1u << 7,
    OsbornJ      = 1u << 8,
    DigoxinScoop = 1u << 9,
    Brugada1     = 1u << 10,
    WellensA     = 1u << 11,
    WellensB     = 1u << 12,
    DeWinter     = 1u << 13,
    Pericarditis = 1u << 14,
    EarlyRepol   = 1u << 15,
    S1Q3T3       = 1u << 16,
    OldQWave     = 1u << 17,
    PMitrale     = 1u << 18,
    PPulmonale   = 1u << 19,
    InvertedP    = 1u << 20,
    AbsentP      = 1u << 21,
    DeepQ        = 1u << 22
};

inline constexpr uint32_t mflag(MorphFlag f) noexcept { return static_cast<uint32_t>(f); }
inline constexpr bool has_mflag(uint32_t mask, MorphFlag f) noexcept { return (mask & mflag(f)) != 0u; }

enum class StProfile : uint8_t {
    None = 0,
    Anterior,        // V1-V4 ST↑
    Anteroseptal,    // V1-V3 ST↑
    Inferior,        // II, III, aVF ST↑ + I, aVL ST↓
    Lateral,         // I, aVL, V5, V6 ST↑
    Posterior,       // V1-V3 ST↓ + tall R
    SubendoIschemia, // Diffuse ST↓ + aVR ST↑
    Pericarditis,    // Diffuse concave ST↑ + PR↓ (aVR ST↓)
    BrugadaV1V2,     // Coved ST↑ in V1-V2
    LvhStrain,       // V5-V6 ST↓ + asym T inv
    RvhStrain,       // V1-V3 ST↓ + T inv
    WellensV2V3,     // Biphasic or deep sym T inv V2-V3
    DeWinterV2V4     // Upsloping ST↓ + hyperacute tall T V2-V4
};

enum class WaveHighlight : uint8_t {
    None = 0,
    PWave,
    PRInterval,
    QRSComplex,
    STSegment,
    TWave,
    QTInterval,
    UWave,
    DeltaWave,
    PacingSpike,
    FWave
};

struct EcgPattern {
    uint16_t      id;
    const char*   short_code;  // e.g. "NSR", "AF", "STEMI-I"
    const char*   name_tr;     // Concise Turkish display name
    EcgCategory   category;
    Urgency       urgency;
    bool          prefer_12lead; // True for MI, BBB, LVH, Brugada, PE, Axis patterns

    uint16_t      bpm;         // Nominal ventricular rate (0 for VF/Asystole)
    uint16_t      pr_ms;       // Nominal PR interval (0 if absent/dissociated)
    uint16_t      qrs_ms;      // Nominal QRS width
    uint16_t      qt_ms;       // Nominal QT interval
    int16_t       axis_deg;    // Frontal QRS axis (-180..+180)

    RhythmMode    rhythm;
    uint32_t      morph_mask;
    StProfile     st_profile;
    LeadId        showcase_lead; // Best lead when viewing single strip (often II or V1/V2)
    WaveHighlight highlight;

    const char*   criteria;    // 1 concise line: diagnostic criteria
    const char*   clue;        // 1 concise line: visual clue on trace
    const char*   action;      // 1 concise line: clinical pearl / urgency action
    uint16_t      distractors[3]; // 3 smart clinically plausible pattern IDs for quizzes
};

// Live "What Changes?" Physiology Sandbox Overrides
struct SandboxParams {
    float   potassium_meq = 4.2f; // 2.5 .. 8.0 mEq/L
    int     bpm           = 72;   // 35 .. 180 bpm
    int     pr_ms         = 160;  // 90 .. 320 ms
    int     qrs_ms        = 88;   // 70 .. 180 ms
    float   st_shift_mv   = 0.0f; // -0.30 .. +0.40 mV
    int     axis_deg      = 60;   // -90 .. +150 deg
    bool    active        = false;
};

enum class ThemeMode : uint8_t {
    PaperPink   = 0, // Klasik Pembe EKG Kağıdı (1mm/5mm)
    IcuMonitor  = 1, // Yoğun Bakım Monitörü (Fosfor Yeşili)
    ClinicLight = 2, // Klinik Beyaz (Modern Tablet)
    NightShift  = 3  // Gece Nöbeti (Sıcak Koyu)
};

inline constexpr uint8_t kThemeCount = 4;

enum class MainTab : uint8_t {
    Basics  = 0, // Temel
    Library = 1, // Kütüphane
    Quiz    = 2, // Quiz
    Tools   = 3  // Araçlar
};

inline constexpr int kMainTabCount = 4;

struct AppConfig {
    uint32_t  schema_version = kSchemaVersion;
    ThemeMode theme          = ThemeMode::IcuMonitor;
    bool      sound_enabled  = true;
    bool      monitor_beep   = true;  // Real-time QRS cardiac monitor pulse tone
    bool      depth_3d       = false;
    bool      speed_50mm     = false; // false = 25 mm/s (standard), true = 50 mm/s
    uint8_t   gain_idx       = 1;     // 0 = 5mm/mV, 1 = 10mm/mV (std), 2 = 20mm/mV
};

struct PatternStat {
    uint16_t pattern_id = 0;
    uint16_t seen       = 0;
    uint16_t correct    = 0;
    uint16_t wrong      = 0;
    bool     favorite   = false;
};

struct UserStats {
    uint32_t total_answered    = 0;
    uint32_t total_correct     = 0;
    uint32_t current_streak    = 0;
    uint32_t best_streak       = 0;
    uint32_t best_arcade_score = 0;
    std::vector<PatternStat> per_pattern;

    PatternStat& get_or_create(uint16_t pid) {
        for (auto& s : per_pattern) if (s.pattern_id == pid) return s;
        per_pattern.push_back(PatternStat{pid, 0, 0, 0, false});
        return per_pattern.back();
    }

    const PatternStat* find(uint16_t pid) const noexcept {
        for (const auto& s : per_pattern) if (s.pattern_id == pid) return &s;
        return nullptr;
    }

    bool is_favorite(uint16_t pid) const noexcept {
        const auto* s = find(pid);
        return s && s->favorite;
    }

    void toggle_favorite(uint16_t pid) {
        auto& s = get_or_create(pid);
        s.favorite = !s.favorite;
    }

    void record_answer(uint16_t pid, bool ok) {
        auto& s = get_or_create(pid);
        ++s.seen;
        ++total_answered;
        if (ok) {
            ++s.correct;
            ++total_correct;
            ++current_streak;
            if (current_streak > best_streak) best_streak = current_streak;
        } else {
            ++s.wrong;
            current_streak = 0;
        }
    }
};

} // namespace ekg3ds
