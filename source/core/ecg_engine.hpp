#pragma once

#include "ecg_models.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>

namespace ekg3ds {
namespace engine {

inline constexpr double kPi = 3.14159265358979323846;

inline double gauss(double x, double mu, double sigma) noexcept {
    if (sigma <= 1e-6) return 0.0;
    double d = (x - mu) / sigma;
    return std::exp(-0.5 * d * d);
}

// Anatomical frontal lead angles in degrees (Hexaxial Reference System)
inline double limb_lead_angle_deg(LeadId lead) noexcept {
    switch (lead) {
        case LeadId::I:   return 0.0;
        case LeadId::II:  return 60.0;
        case LeadId::III: return 120.0;
        case LeadId::aVR: return -150.0;
        case LeadId::aVL: return -30.0;
        case LeadId::aVF: return 90.0;
        default:          return 60.0;
    }
}

// Compute realistic QRS R-polarity and S-depth multipliers for each of the 12 leads
struct LeadGains {
    double p_gain  = 1.0;
    double q_gain  = 0.10;
    double r_gain  = 1.0;
    double s_gain  = 0.22;
    double t_gain  = 1.0;
    double st_mv   = 0.0;
    bool   concave_st = false;
    bool   invert_t   = false;
    bool   biphasic_t = false;
    bool   dewinter   = false;
    bool   coved_brug = false;
};

inline LeadGains compute_lead_gains(const EcgPattern& pat, LeadId lead, int axis_override = 999) noexcept {
    LeadGains g{};
    int axis = (axis_override != 999) ? axis_override : static_cast<int>(pat.axis_deg);
    uint32_t mf = pat.morph_mask;

    if (static_cast<uint8_t>(lead) < 6u) {
        // True frontal projection onto Hexaxial Reference System!
        double ang_deg = limb_lead_angle_deg(lead);
        double qrs_rad = (ang_deg - static_cast<double>(axis)) * (kPi / 180.0);
        double p_rad   = (ang_deg - 55.0) * (kPi / 180.0); // Normal atrial vector ~+55 deg
        double t_rad   = (ang_deg - static_cast<double>(axis) * 0.85) * (kPi / 180.0);

        double proj_qrs = std::cos(qrs_rad);
        g.p_gain = std::cos(p_rad);
        g.t_gain = std::cos(t_rad);

        if (proj_qrs >= 0.0) {
            g.r_gain = 0.22 + 0.92 * proj_qrs;
            g.s_gain = 0.14 + 0.25 * (1.0 - proj_qrs);
            g.q_gain = 0.08 * proj_qrs;
        } else {
            double neg = -proj_qrs;
            g.r_gain = 0.18 * (1.0 - neg * 0.8);
            g.s_gain = 0.25 + 0.92 * neg;
            g.q_gain = 0.04;
        }
        // Strictly ensure aVR is negative in normal physiology
        if (lead == LeadId::aVR) {
            g.p_gain = -std::abs(g.p_gain);
            g.t_gain = -0.75;
            if (axis > -60 && axis < 140) {
                g.r_gain = 0.12;
                g.s_gain = 0.92;
            }
        }
    } else {
        // Precordial V1..V6 horizontal R-wave progression (V1 rS -> V3-V4 R~S -> V5-V6 qR)
        int v = static_cast<int>(lead) - 6; // 0..5 for V1..V6
        static constexpr double kR[6] = {0.22, 0.45, 0.78, 1.12, 1.26, 1.10};
        static constexpr double kS[6] = {0.98, 0.90, 0.62, 0.34, 0.16, 0.08};
        static constexpr double kQ[6] = {0.00, 0.00, 0.00, 0.04, 0.09, 0.11};
        static constexpr double kP[6] = {0.35, 0.55, 0.65, 0.72, 0.75, 0.70};
        static constexpr double kT[6] = {0.25, 0.75, 0.95, 1.00, 0.95, 0.85};
        g.r_gain = kR[v];
        g.s_gain = kS[v];
        g.q_gain = kQ[v];
        g.p_gain = kP[v];
        g.t_gain = kT[v];
    }

    // Apply Morphology Modifiers
    if (has_mflag(mf, MorphFlag::InvertedP)) {
        g.p_gain = -std::abs(g.p_gain) * 0.85;
    }
    if (has_mflag(mf, MorphFlag::AbsentP)) {
        g.p_gain = 0.0;
    }
    if (has_mflag(mf, MorphFlag::Lvh)) {
        if (lead == LeadId::V1 || lead == LeadId::V2) g.s_gain *= 1.65;
        if (lead == LeadId::V5 || lead == LeadId::V6 || lead == LeadId::aVL) g.r_gain *= 1.65;
    }
    if (has_mflag(mf, MorphFlag::S1Q3T3)) {
        if (lead == LeadId::I)   { g.s_gain = 0.65; }
        if (lead == LeadId::III) { g.q_gain = 0.48; g.invert_t = true; }
    }
    if (has_mflag(mf, MorphFlag::OldQWave)) {
        if (lead == LeadId::II || lead == LeadId::III || lead == LeadId::aVF) {
            g.q_gain = 0.55;
            g.r_gain *= 0.68;
        }
    }

    // Apply Anatomically Accurate 12-Lead ST-T Profiles (with automatic reciprocals!)
    switch (pat.st_profile) {
        case StProfile::Anterior:
            if (lead == LeadId::V1 || lead == LeadId::V2 || lead == LeadId::V3 || lead == LeadId::V4) {
                g.st_mv = 0.34;
            } else if (lead == LeadId::II || lead == LeadId::III || lead == LeadId::aVF) {
                g.st_mv = -0.14;
            }
            break;
        case StProfile::Anteroseptal:
            if (lead == LeadId::V1 || lead == LeadId::V2 || lead == LeadId::V3) g.st_mv = 0.32;
            break;
        case StProfile::Inferior:
            if (lead == LeadId::II || lead == LeadId::III || lead == LeadId::aVF) {
                g.st_mv = (lead == LeadId::III) ? 0.36 : 0.28;
            } else if (lead == LeadId::I || lead == LeadId::aVL) {
                g.st_mv = -0.22; // Classic reciprocal depression!
            }
            break;
        case StProfile::Lateral:
            if (lead == LeadId::I || lead == LeadId::aVL || lead == LeadId::V5 || lead == LeadId::V6) {
                g.st_mv = 0.30;
            } else if (lead == LeadId::III || lead == LeadId::aVF) {
                g.st_mv = -0.18;
            }
            break;
        case StProfile::Posterior:
            if (lead == LeadId::V1 || lead == LeadId::V2 || lead == LeadId::V3) {
                g.st_mv = -0.26;
                g.r_gain = 1.05; // Tall broad mirror-image R wave!
                g.s_gain = 0.18;
                g.t_gain = 1.15;
            }
            break;
        case StProfile::SubendoIschemia:
            if (lead == LeadId::aVR) {
                g.st_mv = 0.22; // LMCA / 3-vessel warning!
            } else if (lead == LeadId::II || lead == LeadId::V3 || lead == LeadId::V4 || lead == LeadId::V5 || lead == LeadId::V6) {
                g.st_mv = -0.22;
            }
            break;
        case StProfile::Pericarditis:
            if (lead == LeadId::aVR || lead == LeadId::V1) {
                g.st_mv = -0.12;
            } else {
                g.st_mv = 0.22;
                g.concave_st = true;
            }
            break;
        case StProfile::BrugadaV1V2:
            if (lead == LeadId::V1 || lead == LeadId::V2) {
                g.coved_brug = true;
                g.st_mv = 0.30;
                g.invert_t = true;
            }
            break;
        case StProfile::LvhStrain:
            if (lead == LeadId::I || lead == LeadId::aVL || lead == LeadId::V5 || lead == LeadId::V6) {
                g.st_mv = -0.16;
                g.invert_t = true;
            }
            break;
        case StProfile::RvhStrain:
            if (lead == LeadId::V1 || lead == LeadId::V2 || lead == LeadId::V3) {
                g.st_mv = -0.10;
                g.invert_t = true;
            }
            break;
        case StProfile::WellensV2V3:
            if (lead == LeadId::V2 || lead == LeadId::V3 || lead == LeadId::V4) {
                g.invert_t = true;
                g.t_gain = 1.30;
            }
            break;
        case StProfile::DeWinterV2V4:
            if (lead == LeadId::V2 || lead == LeadId::V3 || lead == LeadId::V4) {
                g.dewinter = true;
                g.st_mv = -0.22;
                g.t_gain = 2.15;
            }
            break;
        case StProfile::None:
        default:
            break;
    }

    return g;
}

// Render a single ventricular P-QRS-T complex centered around QRS at u = 0 (u in seconds)
inline double eval_pqrst_complex(
    double u,
    const EcgPattern& pat,
    LeadId lead,
    const LeadGains& g,
    double pr_sec,
    double qrs_sec,
    double qt_sec,
    bool draw_p,
    bool wide_ectopic,
    bool pacing_spike,
    double extra_st_mv,
    double k_meq
) noexcept {
    double v = 0.0;
    uint32_t mf = pat.morph_mask;

    // Potassium physiology modifier (Sandbox K+ = 2.5 .. 8.0 mEq/L, normal ~4.2)
    double k_hi = std::max(0.0, (k_meq - 5.2) / 2.8);  // 0..1 above 5.2
    double k_lo = std::max(0.0, (3.5 - k_meq) / 1.2);  // 0..1 below 3.5

    if (k_hi > 0.72 || has_mflag(mf, MorphFlag::SineWaveK)) {
        // Severe hyperkalemia sine-wave fusion
        double w = qrs_sec * 1.45;
        return 0.95 * std::sin((u / std::max(0.14, w)) * kPi) * gauss(u, 0.04, 0.12);
    }

    // 1. P wave (at u = -pr_sec)
    if (draw_p && !wide_ectopic && std::abs(g.p_gain) > 0.01) {
        double p_amp = 0.14 * g.p_gain * std::max(0.0, 1.0 - k_hi * 1.35);
        double p_sig = 0.022;
        if (has_mflag(mf, MorphFlag::PPulmonale)) { p_amp *= 1.85; p_sig = 0.018; }
        v += p_amp * gauss(u, -pr_sec, p_sig);
        if (has_mflag(mf, MorphFlag::PMitrale)) {
            v += p_amp * 0.85 * gauss(u, -pr_sec + 0.035, 0.018);
        }
        // Pericarditis PR segment depression (opposite in aVR)
        if (has_mflag(mf, MorphFlag::Pericarditis)) {
            double pr_shift = (lead == LeadId::aVR) ? 0.06 : -0.06;
            v += pr_shift * gauss(u, -pr_sec * 0.45, pr_sec * 0.28);
        }
    }

    // 2. Pacemaker spike (sharp narrow vertical impulse immediately preceding QRS)
    if (pacing_spike) {
        v += 1.05 * gauss(u, -qrs_sec * 0.56, 0.0022);
    }

    // 3. QRS Complex
    double qrs_w = (wide_ectopic ? 0.155 : qrs_sec) * (1.0 + k_hi * 0.85);
    double s_scale = qrs_w / 0.088;

    if (wide_ectopic) {
        // Wide bizarre premature ventricular beat (PVC / VT / AIVR) with discordant T
        double pol = (lead == LeadId::aVR) ? 1.0 : -1.0;
        if (pat.rhythm == RhythmMode::VtMono || pat.rhythm == RhythmMode::Aivr) {
            pol = (lead == LeadId::aVR || lead == LeadId::V1) ? 1.0 : -1.0;
        }
        v += pol * 1.15 * gauss(u, 0.0, 0.028 * s_scale);
        v += pol * 0.48 * gauss(u, 0.032 * s_scale, 0.024 * s_scale);
        // Discordant broad T wave
        double t_pos = 0.21 + 0.03 * s_scale;
        v += (-pol) * 0.46 * gauss(u, t_pos, 0.055);
        return v;
    }

    bool is_rbbb = has_mflag(mf, MorphFlag::Rbbb);
    bool is_lbbb = has_mflag(mf, MorphFlag::Lbbb);
    bool is_wpw  = has_mflag(mf, MorphFlag::WpwDelta);

    if (is_wpw) {
        // Slurred upward Delta wave at QRS onset
        v += 0.34 * g.r_gain * gauss(u, -0.028 * s_scale, 0.018 * s_scale);
    }

    if (is_rbbb && (lead == LeadId::V1 || lead == LeadId::V2)) {
        // Classic RBBB rSR' ("rabbit ears" / M-shape in V1-V2)
        v += 0.55 * gauss(u, -0.026 * s_scale, 0.011 * s_scale);
        v -= 0.42 * gauss(u,  0.000,           0.011 * s_scale);
        v += 0.98 * gauss(u,  0.030 * s_scale, 0.015 * s_scale);
    } else if (is_rbbb && (lead == LeadId::I || lead == LeadId::V5 || lead == LeadId::V6)) {
        // Wide slurred terminal S wave in I, V5, V6
        v -= g.q_gain * gauss(u, -0.024 * s_scale, 0.008 * s_scale);
        v += g.r_gain * 0.95 * gauss(u, -0.004,    0.012 * s_scale);
        v -= 0.56 * gauss(u,  0.032 * s_scale,     0.020 * s_scale);
    } else if (is_lbbb && (lead == LeadId::I || lead == LeadId::aVL || lead == LeadId::V5 || lead == LeadId::V6)) {
        // Broad notched monophasic R wave in I, aVL, V5, V6 (no Q wave)
        v += 0.92 * gauss(u, -0.016 * s_scale, 0.016 * s_scale);
        v += 1.02 * gauss(u,  0.022 * s_scale, 0.018 * s_scale);
    } else if (is_lbbb && (lead == LeadId::V1 || lead == LeadId::V2)) {
        // Deep broad rS / QS in V1-V2
        v += 0.14 * gauss(u, -0.032 * s_scale, 0.009 * s_scale);
        v -= 1.22 * gauss(u,  0.006 * s_scale, 0.022 * s_scale);
    } else {
        // Standard Q-R-S waves
        v -= g.q_gain * 1.15 * gauss(u, -0.024 * s_scale, 0.0085 * s_scale);
        v += g.r_gain * 1.12 * gauss(u,  0.000,           0.0115 * s_scale);
        v -= g.s_gain * 0.95 * gauss(u,  0.024 * s_scale, 0.0105 * s_scale);
    }

    // Osborn J wave (Hypothermia camel-hump right at J-point)
    if (has_mflag(mf, MorphFlag::OsbornJ) && lead != LeadId::aVR) {
        v += 0.36 * gauss(u, 0.044 * s_scale, 0.015);
    }

    // 4. ST Segment + T Wave
    double t_center = std::clamp(qt_sec - 0.105, 0.17, 0.44);
    double st_total = g.st_mv + extra_st_mv;

    if (g.coved_brug) {
        // Brugada Type 1: High coved takeoff at J-point sloping down into negative T
        v += 0.38 * gauss(u, 0.052, 0.032);
        v -= 0.34 * gauss(u, 0.165, 0.038);
    } else if (g.dewinter) {
        // de Winter: J-point ST depression upsloping into huge hyperacute T wave
        v -= 0.24 * gauss(u, 0.055, 0.022);
        v += 0.72 * gauss(u, 0.195, 0.042);
    } else {
        if (std::abs(st_total) > 0.005) {
            double st_mid = 0.055 + (t_center - 0.055) * 0.42;
            double st_sig = std::max(0.032, (t_center - 0.045) * 0.48);
            if (g.concave_st) {
                v += st_total * 0.85 * gauss(u, st_mid + 0.015, st_sig);
            } else {
                v += st_total * gauss(u, st_mid, st_sig);
            }
        }

        // Digoxin "Salvador Dali" scooped ST depression
        if (has_mflag(mf, MorphFlag::DigoxinScoop) && lead != LeadId::aVR) {
            v -= 0.22 * gauss(u, 0.105, 0.045);
        }

        // T Wave amplitude & polarity
        double t_amp = 0.30 * g.t_gain;
        double t_sig = 0.044;
        if (g.invert_t) t_amp = -std::abs(t_amp);
        if (is_lbbb && (lead == LeadId::I || lead == LeadId::aVL || lead == LeadId::V5 || lead == LeadId::V6)) {
            t_amp = -0.34; // Discordant T in LBBB
            v -= 0.10 * gauss(u, 0.10, 0.045);
        } else if (is_lbbb && (lead == LeadId::V1 || lead == LeadId::V2)) {
            t_amp = 0.34;
            v += 0.12 * gauss(u, 0.10, 0.045);
        } else if (is_rbbb && (lead == LeadId::V1 || lead == LeadId::V2)) {
            t_amp = -0.28; // Secondary T inversion in V1-V2
        }

        // Hyperkalemia tall narrow tented T wave
        if (has_mflag(mf, MorphFlag::PeakedT) || k_hi > 0.05) {
            double boost = has_mflag(mf, MorphFlag::PeakedT) ? 1.0 : k_hi;
            double sign = (t_amp >= 0.0) ? 1.0 : -1.0;
            t_amp = sign * (std::abs(t_amp) + 0.46 * boost);
            t_sig = 0.044 - 0.018 * boost;
        }
        // Hypokalemia flattened T + prominent U wave
        if (has_mflag(mf, MorphFlag::HypoKUWave) || k_lo > 0.05) {
            double sev = has_mflag(mf, MorphFlag::HypoKUWave) ? 1.0 : k_lo;
            t_amp *= (1.0 - 0.65 * sev);
            v -= 0.08 * sev * gauss(u, 0.10, 0.040);
            v += 0.22 * sev * ((lead == LeadId::aVR) ? -1.0 : 1.0) * gauss(u, t_center + 0.105, 0.036);
        }

        v += t_amp * gauss(u, t_center, t_sig);
    }

    return v;
}

// Deterministic pseudo-random irregular RR helper for AF / MAT
inline double irregular_rr_factor(int beat_idx) noexcept {
    uint32_t h = static_cast<uint32_t>(beat_idx * 747796405u + 2891336453u);
    h = ((h >> ((h >> 28u) + 4u)) ^ h) * 277803737u;
    h = (h >> 22u) ^ h;
    double u01 = static_cast<double>(h & 0xFFFFu) / 65535.0; // 0..1
    return 0.68 + 0.68 * u01; // 0.68x .. 1.36x base RR
}

// Compute exact millivolts (mV) for any pattern, lead (I..V6), time (sec), and optional Sandbox overrides
inline double sample_mv(
    const EcgPattern& pat,
    LeadId lead,
    double t_sec,
    const SandboxParams* sb = nullptr
) noexcept {
    // 1. Continuous chaotic / non-beat rhythms
    if (pat.rhythm == RhythmMode::Asystole && (!sb || !sb->active)) {
        return 0.015 * std::sin(t_sec * 1.9) + 0.008 * std::sin(t_sec * 4.7);
    }
    if (pat.rhythm == RhythmMode::VfibCoarse && (!sb || !sb->active)) {
        double a = 0.42 * std::sin(t_sec * 27.0 + 0.4 * std::sin(t_sec * 5.3));
        double b = 0.28 * std::sin(t_sec * 39.5 + 1.1);
        double c = 0.18 * std::cos(t_sec * 18.2);
        return (a + b + c) * (0.75 + 0.25 * std::sin(t_sec * 3.1));
    }
    if (pat.rhythm == RhythmMode::VfibFine && (!sb || !sb->active)) {
        double a = 0.11 * std::sin(t_sec * 34.0 + 0.5 * std::sin(t_sec * 7.1));
        double b = 0.07 * std::sin(t_sec * 49.0);
        return a + b;
    }
    if (pat.rhythm == RhythmMode::Torsades && (!sb || !sb->active)) {
        // Twisting-of-the-points polymorphic VT: fast ~3.4 Hz QRS modulated by slow ~0.42 Hz spindle!
        double env = std::sin(t_sec * 2.65);
        double osc = std::sin(t_sec * 21.5) + 0.35 * std::sin(t_sec * 43.0 + 0.5);
        return 0.92 * env * osc;
    }

    // 2. Effective timing & Sandbox overrides
    double bpm      = (sb && sb->active) ? static_cast<double>(sb->bpm)    : static_cast<double>(pat.bpm > 0 ? pat.bpm : 72);
    double pr_sec   = (sb && sb->active) ? (sb->pr_ms  / 1000.0)           : ((pat.pr_ms > 0 ? pat.pr_ms : 160) / 1000.0);
    double qrs_sec  = (sb && sb->active) ? (sb->qrs_ms / 1000.0)           : ((pat.qrs_ms > 0 ? pat.qrs_ms : 88) / 1000.0);
    double qt_sec   = (pat.qt_ms > 0 ? pat.qt_ms : 390) / 1000.0;
    double extra_st = (sb && sb->active) ? static_cast<double>(sb->st_shift_mv) : 0.0;
    double k_meq    = (sb && sb->active) ? static_cast<double>(sb->potassium_meq) : 4.2;
    int    ax_ov    = (sb && sb->active) ? sb->axis_deg : 999;

    LeadGains g = compute_lead_gains(pat, lead, ax_ov);
    double rr_base = 60.0 / std::clamp(bpm, 24.0, 240.0);
    double val = 0.0;

    // 3. Background atrial oscillations (AF fibrillatory f-waves, Flutter sawtooth F-waves, Artifact)
    if (pat.rhythm == RhythmMode::Afib && (!sb || !sb->active)) {
        val += 0.045 * std::sin(t_sec * 37.0) + 0.032 * std::sin(t_sec * 53.0 + 1.3) + 0.022 * std::cos(t_sec * 23.0);
    } else if ((pat.rhythm == RhythmMode::Aflutter2to1 || pat.rhythm == RhythmMode::Aflutter4to1 || pat.rhythm == RhythmMode::AflutterVar) && (!sb || !sb->active)) {
        // Continuous 300/min (5 Hz) sawtooth flutter baseline prominent in II, III, aVF
        double f_gain = (lead == LeadId::II || lead == LeadId::III || lead == LeadId::aVF) ? -0.22
                      : ((lead == LeadId::V1) ? 0.14 : -0.07);
        double f_ph = std::fmod(std::max(0.0, t_sec) * 5.0, 1.0);
        double saw = (f_ph < 0.72) ? (1.0 - 2.0 * (f_ph / 0.72)) : (-1.0 + 2.0 * ((f_ph - 0.72) / 0.28));
        val += f_gain * saw;
    } else if (pat.rhythm == RhythmMode::LooseLeadArtifact && (!sb || !sb->active)) {
        // Dramatic chaotic loose-electrode baseline masquerading as VF, while real regular QRS marches through!
        val += 0.42 * std::sin(t_sec * 16.5) + 0.26 * std::sin(t_sec * 28.0 + 0.7) + 0.18 * std::cos(t_sec * 7.2);
    }

    // 4. Independent Atrial P-waves for Complete (3rd Degree) AV Block!
    if (pat.rhythm == RhythmMode::CompleteBlock && (!sb || !sb->active)) {
        double p_rr = 60.0 / 76.0; // Independent SA node at 76 bpm
        int p_idx = static_cast<int>(std::floor(t_sec / p_rr));
        for (int k = p_idx - 1; k <= p_idx + 1; ++k) {
            double pt = k * p_rr + 0.18;
            val += 0.16 * g.p_gain * gauss(t_sec - pt, 0.0, 0.022);
        }
        // Independent slow ventricular escape at ~36 bpm
        int q_idx = static_cast<int>(std::floor(t_sec / rr_base));
        for (int k = q_idx - 1; k <= q_idx + 1; ++k) {
            double qt_pos = k * rr_base + 0.55;
            val += eval_pqrst_complex(t_sec - qt_pos, pat, lead, g, pr_sec, qrs_sec, qt_sec, false, false, false, extra_st, k_meq);
        }
        return val;
    }

    // 5. Beat-by-beat evaluation for regular, irregular, block & ectopic rhythms
    if (pat.rhythm == RhythmMode::Afib || pat.rhythm == RhythmMode::Mat) {
        // Walk irregular beat times deterministically from nearest 10s anchor
        double anchor_t = std::floor(t_sec / 10.0) * 10.0;
        int base_seed = static_cast<int>(std::floor(t_sec / 10.0)) * 29;
        double bt = anchor_t - rr_base;
        for (int i = 0; i < 36; ++i) {
            double dur = rr_base * irregular_rr_factor(base_seed + i);
            bt += dur;
            if (bt > t_sec + 0.7) break;
            if (bt < t_sec - 0.7) continue;
            bool dp = (pat.rhythm == RhythmMode::Mat);
            LeadGains mg = g;
            if (pat.rhythm == RhythmMode::Mat) {
                int m3 = (base_seed + i) % 3;
                mg.p_gain *= (m3 == 0 ? 1.15 : (m3 == 1 ? 0.55 : -0.65));
            }
            val += eval_pqrst_complex(t_sec - bt, pat, lead, mg, pr_sec, qrs_sec, qt_sec, dp, false, false, extra_st, k_meq);
        }
        return val;
    }

    int b_idx = static_cast<int>(std::floor(t_sec / rr_base));
    for (int k = b_idx - 1; k <= b_idx + 1; ++k) {
        double bt = k * rr_base + 0.35;
        double local_pr = pr_sec;
        bool draw_p = !has_mflag(pat.morph_mask, MorphFlag::AbsentP);
        bool draw_qrs = true;
        bool wide_ect = false;
        bool pace_spk = false;

        if (!sb || !sb->active) {
            switch (pat.rhythm) {
                case RhythmMode::SinusArrhythmia:
                    bt += 0.14 * std::sin(static_cast<double>(k) * 1.05);
                    break;
                case RhythmMode::SinusPause:
                    if (((k % 4) + 4) % 4 == 2) { draw_p = false; draw_qrs = false; }
                    break;
                case RhythmMode::Pac:
                    if (((k % 4) + 4) % 4 == 2) { bt -= rr_base * 0.28; }
                    break;
                case RhythmMode::Mobitz1: {
                    int m = ((k % 4) + 4) % 4;
                    if (m == 0) local_pr = 0.16;
                    else if (m == 1) local_pr = 0.24;
                    else if (m == 2) local_pr = 0.33;
                    else { draw_qrs = false; local_pr = 0.20; } // Dropped QRS!
                    break;
                }
                case RhythmMode::Mobitz2: {
                    int m = ((k % 4) + 4) % 4;
                    if (m == 3) draw_qrs = false; // Fixed PR, sudden dropped QRS!
                    break;
                }
                case RhythmMode::AvBlock2to1: {
                    // Extra blocked P wave halfway between conducted beats
                    double mid_p = bt + rr_base * 0.5 - local_pr;
                    val += 0.15 * g.p_gain * gauss(t_sec - mid_p, 0.0, 0.022);
                    break;
                }
                case RhythmMode::PvcSingle:
                    if (((k % 4) + 4) % 4 == 2) { bt -= rr_base * 0.26; wide_ect = true; draw_p = false; }
                    break;
                case RhythmMode::PvcBigeminy:
                    if (((k % 2) + 2) % 2 == 1) { bt -= rr_base * 0.24; wide_ect = true; draw_p = false; }
                    break;
                case RhythmMode::PvcTrigeminy:
                    if (((k % 3) + 3) % 3 == 2) { bt -= rr_base * 0.24; wide_ect = true; draw_p = false; }
                    break;
                case RhythmMode::PvcCouplet:
                    if (((k % 5) + 5) % 5 == 2) { bt -= rr_base * 0.24; wide_ect = true; draw_p = false; }
                    else if (((k % 5) + 5) % 5 == 3) { bt -= rr_base * 0.42; wide_ect = true; draw_p = false; }
                    break;
                case RhythmMode::VtMono:
                case RhythmMode::Aivr:
                    wide_ect = true;
                    draw_p = false;
                    break;
                case RhythmMode::PacedVvi:
                    pace_spk = true;
                    draw_p = false;
                    break;
                case RhythmMode::PacedDdd:
                    pace_spk = true;
                    break;
                case RhythmMode::PacedAai:
                    val += 0.85 * gauss(t_sec - (bt - local_pr - 0.025), 0.0, 0.0022);
                    break;
                default:
                    break;
            }
        }

        if (draw_qrs) {
            val += eval_pqrst_complex(t_sec - bt, pat, lead, g, local_pr, qrs_sec, qt_sec, draw_p, wide_ect, pace_spk, extra_st, k_meq);
        } else if (draw_p) {
            // Non-conducted P wave only (Mobitz I / II dropped beat)
            val += 0.15 * g.p_gain * gauss(t_sec - (bt - local_pr), 0.0, 0.022);
        }
    }

    return val;
}

// Detect whether a QRS beat peak occurred in (prev_t, cur_t] to fire the ndsp cardiac monitor beep!
inline bool crossed_qrs_beep(const EcgPattern& pat, double prev_t, double cur_t, const SandboxParams* sb = nullptr) noexcept {
    if (cur_t <= prev_t) return false;
    if ((!sb || !sb->active) && (pat.rhythm == RhythmMode::Asystole || pat.rhythm == RhythmMode::VfibCoarse || pat.rhythm == RhythmMode::VfibFine)) {
        return false;
    }
    double bpm = (sb && sb->active) ? static_cast<double>(sb->bpm) : static_cast<double>(pat.bpm > 0 ? pat.bpm : 72);
    double rr = 60.0 / std::clamp(bpm, 24.0, 240.0);
    int k0 = static_cast<int>(std::floor((prev_t - 0.35) / rr));
    int k1 = static_cast<int>(std::floor((cur_t  - 0.35) / rr));
    if (k1 > k0) {
        if (!sb || !sb->active) {
            int m4 = ((k1 % 4) + 4) % 4;
            if ((pat.rhythm == RhythmMode::Mobitz1 || pat.rhythm == RhythmMode::Mobitz2) && m4 == 3) return false;
            if (pat.rhythm == RhythmMode::SinusPause && m4 == 2) return false;
        }
        return true;
    }
    return false;
}

// Clinical Calculators: QTc Bazett, QTc Fridericia, Axis Classification
inline int compute_qtc_bazett(int qt_ms, int bpm) noexcept {
    if (qt_ms <= 0 || bpm <= 0) return 0;
    double rr_sec = 60.0 / static_cast<double>(bpm);
    return static_cast<int>(std::lround(static_cast<double>(qt_ms) / std::sqrt(rr_sec)));
}

inline int compute_qtc_fridericia(int qt_ms, int bpm) noexcept {
    if (qt_ms <= 0 || bpm <= 0) return 0;
    double rr_sec = 60.0 / static_cast<double>(bpm);
    return static_cast<int>(std::lround(static_cast<double>(qt_ms) / std::cbrt(rr_sec)));
}

inline const char* classify_axis_tr(int deg) noexcept {
    if (deg >= -30 && deg <= 90)  return "Normal Aks (-30°..+90°)";
    if (deg < -30  && deg >= -90) return "Sol Aks Sapması (LAD)";
    if (deg > 90   && deg <= 180) return "Sağ Aks Sapması (RAD)";
    return "Aşırı Sağ / Kuzeybatı Aks";
}

// Lead I & aVF polarity (-1=Neg, 0=İzo, +1=Poz) -> approximate frontal axis angle
inline int axis_from_i_avf(int i_sign, int avf_sign) noexcept {
    if (i_sign > 0 && avf_sign > 0)   return 45;
    if (i_sign > 0 && avf_sign == 0)  return 0;
    if (i_sign > 0 && avf_sign < 0)   return -45;
    if (i_sign == 0 && avf_sign > 0)  return 90;
    if (i_sign == 0 && avf_sign < 0)  return -90;
    if (i_sign < 0 && avf_sign > 0)   return 135;
    if (i_sign < 0 && avf_sign == 0)  return 180;
    if (i_sign < 0 && avf_sign < 0)   return -135;
    return 60;
}

} // namespace engine
} // namespace ekg3ds
