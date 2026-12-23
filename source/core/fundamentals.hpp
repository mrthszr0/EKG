#pragma once

#include "ecg_models.hpp"

#include <array>
#include <cstddef>

namespace ekg3ds {

struct FundamentalCard {
    const char*   badge;           // Short badge on top card
    const char*   title;           // Concise topic title
    const char*   subtitle;        // 1-line summary
    uint16_t      demo_pattern_id; // Linked live ECG pattern to show on top screen!
    bool          show_12lead;     // Whether top screen should display 12-lead or single strip
    WaveHighlight highlight;       // Highlighted wave/interval on live strip
    const char*   points[4];       // Max 4 ultra-crisp, scannable clinical points
};

inline constexpr size_t kFundamentalCount = 7;

inline constexpr std::array<FundamentalCard, kFundamentalCount> kFundamentals = {{
    {
        "ADIM 1-7", "7 Adımda Sistematik Okuma", "Hiçbir bulguyu kaçırmayan klinik akış",
        1, false, WaveHighlight::PWave,
        {
            "1. Kalibrasyon (10 mm/mV, 25 mm/sn) ve aVR negatifliği.",
            "2. Hız (60-100/dk) ve Ritim (düzenli mi, P var mı?).",
            "3. Aks (DI & aVF) + PR (120-200 ms) + QRS (<120 ms).",
            "4. ST segmenti, T dalgası, QTc ve eski EKG ile kıyas!"
        }
    },
    {
        "KAĞIT", "EKG Kağıdı, Hız ve Kalibrasyon", "0.04 sn · 0.1 mV · 300-150-100 kuralı",
        1, false, WaveHighlight::QRSComplex,
        {
            "1 küçük kare = 0.04 sn (40 ms) ve 0.1 mV; 1 büyük = 0.20 sn.",
            "Düzenli ritim hızı: 300 / büyük kare (300-150-100-75-60-50).",
            "Düzensiz ritimde (AF): 6 saniyedeki (30 büyük kare) QRS × 10.",
            "Cihazın otomatik yorumuna güvenme; gevşek kabloyu dışla!"
        }
    },
    {
        "ARALIK", "Dalgalar ve Normal Sınırlar", "P · PR · QRS · ST · T · QTc · U",
        52, false, WaveHighlight::QTInterval,
        {
            "P dalgası: <120 ms, DII'de pozitif, aVR'de her zaman negatif.",
            "PR aralığı: 120-200 ms (3-5 küçük kare); >200 ms = 1° AV blok.",
            "QRS: <120 ms (<3 küçük kare); genişse dal bloğu / WPW / VT!",
            "QTc (Bazett): Erkek <450 ms, Kadın <460 ms (>500 ms TdP riski!)."
        }
    },
    {
        "12-DER", "12 Derivasyon & Koroner Harita", "Damar eşleştirme ve resiprokal mantığı",
        35, true, WaveHighlight::STSegment,
        {
            "İnferior (II, III, aVF) → RCA; resiprokal ST↓: I ve aVL.",
            "Anterior/Septal (V1-V4) → LAD; geniş anteriorda I-aVL de yükselir.",
            "Lateral (I, aVL, V5, V6) → LCx; Posteriyor: V1-V3 ST↓ + V7-V9 ST↑.",
            "İnferior MI'da sağ ventrikül için mutlaka Sağ EKG (V4R) çek!"
        }
    },
    {
        "AKS", "2 Saniyede Kalp Ekseni (Aks)", "DI ve aVF iki başparmak kuralı",
        31, true, WaveHighlight::QRSComplex,
        {
            "DI (+) ve aVF (+) → Normal Aks (-30° ile +90° arası).",
            "DI (+) ve aVF (-) → Sol Aks (DII negatifse patolojik: LAFB/LBBB).",
            "DI (-) ve aVF (+) → Sağ Aks (RVH, PE, LPFB, lateral MI).",
            "DI (-) ve aVF (-) → Aşırı Sağ Aks (VT veya kablo ters bağlama!)."
        }
    },
    {
        "BLOK", "Hipertrofi ve Dal Blokları", "LVH · RBBB · LBBB · WPW kısa özet",
        29, true, WaveHighlight::QRSComplex,
        {
            "LVH (Sokolow-Lyon): S(V1) + R(V5/V6) ≥35 mm + V5-V6 strain.",
            "RBBB (QRS ≥120 ms): V1'de rSR' (M şekli), DI-V6'da geniş S.",
            "LBBB (QRS ≥120 ms): V5-V6'da geniş çentikli R, V1'de derin QS.",
            "WPW: Kısa PR (<120 ms) + Delta dalgası (AF+WPW'de AV bloker YASAK!)."
        }
    },
    {
        "ACİL!", "Kırmızı Bayraklar (Kaçırma!)", "Hayatı tehdit eden kritik paternler",
        40, true, WaveHighlight::STSegment,
        {
            "STEMI Eşdeğerleri: Posteriyor MI, Wellens, de Winter, LBBB+Sgarbossa.",
            "Geniş QRS Taşikardi: Aksi kanıtlanana kadar VT kabul et!",
            "Hiperkalemi: Sivri T → PR/QRS uzama → Sine-Wave (IV Ca Glukonat!).",
            "Mobitz II / Tam AV Blok / Torsades (IV MgSO4) / VF (Derhal Şok!)."
        }
    }
}};

} // namespace ekg3ds
