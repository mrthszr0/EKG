#pragma once

#include "ecg_models.hpp"

#include <array>
#include <cstddef>
#include <vector>

namespace ekg3ds {

inline constexpr size_t kCatalogSize = 52;

inline constexpr std::array<EcgPattern, kCatalogSize> kEcgCatalog = {{
    // ==================== 1. SİNÜS RİTİMLERİ (IDs 1..5) ====================
    {
        1, "NSR", "Normal Sinüs Ritmi", EcgCategory::Sinus, Urgency::Info, false,
        72, 160, 88, 390, 60, RhythmMode::Regular, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::PWave,
        "Hız 60-100/dk, düzenli, her QRS öncesi pozitif P (DII).",
        "PR 120-200 ms, QRS <120 ms, aVR tamamen negatif.",
        "Normal referans. Her EKG'yi önce kalibrasyonla doğrula.",
        {2, 4, 24}
    },
    {
        2, "SB", "Sinüs Bradikardisi", EcgCategory::Sinus, Urgency::Caution, false,
        46, 170, 88, 420, 55, RhythmMode::Regular, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::PWave,
        "Hız <60/dk, düzenli sinüs P dalgaları, 1:1 iletim.",
        "R-R aralığı >5 büyük kare; PR ve QRS normal.",
        "Sporcularda normal; semptomatikse Atropin / neden araştır.",
        {1, 11, 28}
    },
    {
        3, "ST", "Sinüs Taşikardisi", EcgCategory::Sinus, Urgency::Caution, false,
        132, 140, 84, 330, 65, RhythmMode::Regular, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::PWave,
        "Hız >100/dk, düzenli, her QRS öncesi sinüs P dalgası.",
        "R-R <3 büyük kare; P dalgası T'ye yaklaşır.",
        "Primer aritmi değil: ateş, anemi, ağrı, hipovolemi, PE ara.",
        {13, 7, 1}
    },
    {
        4, "SA", "Sinüs Aritmisi", EcgCategory::Sinus, Urgency::Info, false,
        68, 160, 86, 395, 58, RhythmMode::SinusArrhythmia, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::PWave,
        "Aynı morfolojide P dalgaları, solunumla değişen R-R.",
        "İnspiryumda hızlanır, ekspiryumda yavaşlar (>120 ms fark).",
        "Gençlerde fizyolojik varyant; tedavi gerektirmez.",
        {1, 6, 10}
    },
    {
        5, "SP", "Sinüs Duraklaması (Arrest)", EcgCategory::Sinus, Urgency::Critical, false,
        62, 160, 88, 400, 60, RhythmMode::SinusPause, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::PWave,
        "Beklenen P-QRS-T kompleksi düşer, uzun izoelektrik duraklama.",
        "Duraklama normal P-P aralığının tam katı değildir.",
        "Senkop veya >3 sn duraklamada Hasta Sinüs / pil değerlendir.",
        {26, 2, 23}
    },

    // ==================== 2. ATRİYAL ARİTMİLER (IDs 6..10) ====================
    {
        6, "AF", "Atriyal Fibrilasyon (AF)", EcgCategory::Atrial, Urgency::Caution, false,
        92, 0, 86, 370, 55, RhythmMode::Afib, mflag(MorphFlag::AbsentP), StProfile::None,
        LeadId::II, WaveHighlight::FWave,
        "P dalgası yok, düzensiz f dalgaları, düzensiz R-R.",
        "İzoelektrik hat titreşimli; QRS genellikle dar.",
        "CHA2DS2-VASc ile antikoagülasyon + hız/ritim kontrolü.",
        {8, 9, 4}
    },
    {
        7, "AF-H", "Hızlı Yanıtlı AF (RVR)", EcgCategory::Atrial, Urgency::Critical, false,
        148, 0, 86, 320, 60, RhythmMode::Afib, mflag(MorphFlag::AbsentP), StProfile::None,
        LeadId::II, WaveHighlight::FWave,
        "Hız >110/dk, P yok, tamamen düzensiz dar QRS.",
        "Çok hızlıda düzenli sanılabilir; R-R pergel ile ölç!",
        "Anstabilse senkronize kardiyoversiyon; stabilse hız kontrolü.",
        {13, 8, 3}
    },
    {
        8, "AFL", "Atriyal Flatter (2:1 / 4:1)", EcgCategory::Atrial, Urgency::Caution, false,
        75, 0, 86, 380, 60, RhythmMode::Aflutter4to1, mflag(MorphFlag::AbsentP), StProfile::None,
        LeadId::II, WaveHighlight::FWave,
        "Atriyal hız ~300/dk, DII-III-aVF'de testere dişi F dalgaları.",
        "2:1 blokta hız ~150/dk! Vagal manevra F dalgasını açar.",
        "Antikoagülasyon AF gibidir; hız kontrolü veya ablasyon.",
        {6, 13, 3}
    },
    {
        9, "MAT", "Multifokal Atriyal Taşikardi", EcgCategory::Atrial, Urgency::Caution, false,
        122, 150, 86, 350, 75, RhythmMode::Mat, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::PWave,
        "Hız >100/dk, aynı derivasyonda ≥3 farklı P morfolojisi.",
        "Değişken PR ve düzensiz R-R; AF ile sık karışır!",
        "KOAH alevlenmesi tipiktir; altta yatan hipoksi/Mg++ düzelt.",
        {6, 7, 10}
    },
    {
        10, "PAC", "Atriyal Erken Vuru (AES)", EcgCategory::Atrial, Urgency::Info, false,
        74, 155, 86, 385, 58, RhythmMode::Pac, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::PWave,
        "Erken gelen farklı şekilli P' + dar QRS kompleksi.",
        "Tam olmayan (non-kompansatuar) duraklama izlenir.",
        "Kafein, stres, uykusuzlukta sık; genelde benigndir.",
        {14, 4, 6}
    },

    // ==================== 3. KAVŞAK & SVT (IDs 11..13) ====================
    {
        11, "JUNC", "Kavşak Kaçış Ritmi", EcgCategory::Junctional, Urgency::Caution, false,
        48, 0, 88, 410, 60, RhythmMode::JunctionalEscape, mflag(MorphFlag::AbsentP), StProfile::None,
        LeadId::II, WaveHighlight::PWave,
        "Düzenli 40-60/dk dar QRS; sinüs P dalgası yok/retrograd.",
        "SA düğüm sustuğunda AV kavşak yedek pil olarak devreye girer.",
        "İlaç (beta-bloker/digoksin), iskemi veya hiperkalemi araştır.",
        {2, 28, 12}
    },
    {
        12, "AJR", "Hızlanmış Kavşak Ritmi", EcgCategory::Junctional, Urgency::Caution, false,
        78, 110, 88, 380, 60, RhythmMode::JunctionalAccel, mflag(MorphFlag::InvertedP), StProfile::None,
        LeadId::II, WaveHighlight::PWave,
        "Düzenli 60-100/dk dar QRS; DII'de negatif retrograd P.",
        "PR <120 ms veya P dalgası QRS içinde gizli olabilir.",
        "Dijital toksisitesi, inferior MI veya post-op dönemde görülür.",
        {11, 1, 13}
    },
    {
        13, "SVT", "AVNRT / Paroksismal SVT", EcgCategory::Junctional, Urgency::Critical, false,
        176, 0, 84, 290, 62, RhythmMode::Avnrt, mflag(MorphFlag::AbsentP), StProfile::None,
        LeadId::II, WaveHighlight::QRSComplex,
        "Çok düzenli 150-220/dk dar QRS; P dalgası gizli/pseudo-S.",
        "Ani başlar, ani biter; V1'de pseudo-R' ipucu verebilir.",
        "Stabil: Valsalva → IV Adenozin 6 mg. Anstabil: Kardiyoversiyon.",
        {3, 7, 8}
    },

    // ==================== 4. VENTRİKÜLER ARİTMİLER (IDs 14..23) ====================
    {
        14, "PVC", "Ventriküler Erken Vuru (VES)", EcgCategory::Ventricular, Urgency::Caution, false,
        74, 160, 88, 390, 60, RhythmMode::PvcSingle, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::QRSComplex,
        "Erken gelen P'siz, geniş (>120 ms) ve diskordan T'li QRS.",
        "Genellikle tam kompansatuar duraklama (2×R-R) takip eder.",
        "İzole VES benign olabilir; sık/semptomatikte K+, Mg++, iskemi bak.",
        {10, 15, 17}
    },
    {
        15, "BIG", "Ventriküler Bigemine", EcgCategory::Ventricular, Urgency::Caution, false,
        72, 160, 88, 390, 60, RhythmMode::PvcBigeminy, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::QRSComplex,
        "Her normal sinüs atımını bir geniş VES takip eder (1:1).",
        "Nabız defisiti yaratabilir; ekrandaki hız bilek nabzından fazladır.",
        "Elektrolit, iskemi, digoksin toksisitesi ve katekolamin sorgula.",
        {16, 14, 17}
    },
    {
        16, "TRI", "Ventriküler Trigemine", EcgCategory::Ventricular, Urgency::Caution, false,
        74, 160, 88, 390, 60, RhythmMode::PvcTrigeminy, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::QRSComplex,
        "Her iki normal sinüs atımından sonra bir geniş VES (2:1).",
        "Düzenli üçlü gruplar halinde geniş ve dar kompleksler.",
        "Altta yatan yapısal kalp hastalığı ve elektrolitleri değerlendir.",
        {15, 14, 10}
    },
    {
        17, "CPL", "VES Çiftli (Couplet)", EcgCategory::Ventricular, Urgency::Critical, false,
        76, 160, 88, 390, 60, RhythmMode::PvcCouplet, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::QRSComplex,
        "Ardışık 2 geniş ventriküler erken vuru (≥3 ise NSVT!).",
        "Ventriküler iritabilite göstergesi; R-on-T açısından riskli.",
        "Yakın monitörizasyon, K+ >4.0 ve Mg++ >2.0 hedefle, iskemi ara.",
        {14, 18, 15}
    },
    {
        18, "VT", "Monomorfik Ventriküler Taşikardi", EcgCategory::Ventricular, Urgency::Critical, false,
        174, 0, 156, 300, -70, RhythmMode::VtMono, mflag(MorphFlag::AbsentP), StProfile::None,
        LeadId::II, WaveHighlight::QRSComplex,
        "Hız >100/dk, düzenli, tek tip geniş QRS (>140 ms).",
        "AV disosiyasyon, yakalama/füzyon vurusu ve konkordans VT lehine.",
        "Nabızsız → Defibrilasyon! Nabızlı anstabil → Kardiyoversiyon.",
        {19, 13, 30}
    },
    {
        19, "TdP", "Torsades de Pointes", EcgCategory::Ventricular, Urgency::Critical, false,
        205, 0, 148, 520, 0, RhythmMode::Torsades, mflag(MorphFlag::AbsentP), StProfile::None,
        LeadId::II, WaveHighlight::QRSComplex,
        "İzoelektrik eksen etrafında dönen polimorfik VT (uzun QT).",
        "QRS genlikleri sinüzoidal şekilde büyüyüp küçülür (burgu).",
        "ACİL: IV Magnezyum Sülfat 2 g! Anstabilse defibrilasyon.",
        {18, 20, 44}
    },
    {
        20, "VF-C", "Ventriküler Fibrilasyon (Kaba)", EcgCategory::Ventricular, Urgency::Critical, false,
        0, 0, 0, 0, 0, RhythmMode::VfibCoarse, mflag(MorphFlag::AbsentP), StProfile::None,
        LeadId::II, WaveHighlight::QRSComplex,
        "P, QRS veya T yok; tamamen kaotik, yüksek genlikli salınım.",
        "Efektif kardiyak debi SIFIR! Önce hastayı/nabzı doğrula.",
        "ACİL: Derhal KPR + Defibrilasyon (Bifazik 200 J)!",
        {21, 19, 48}
    },
    {
        21, "VF-F", "Ventriküler Fibrilasyon (İnce)", EcgCategory::Ventricular, Urgency::Critical, false,
        0, 0, 0, 0, 0, RhythmMode::VfibFine, mflag(MorphFlag::AbsentP), StProfile::None,
        LeadId::II, WaveHighlight::QRSComplex,
        "Düşük amplitüdlü (<2 mm) kaotik ventriküler dalgalanma.",
        "Asistoli ile karışabilir — genliği artırıp başka derivasyona bak!",
        "ACİL: Şoklanabilir ritim — KPR + Defibrilasyon!",
        {23, 20, 48}
    },
    {
        22, "AIVR", "İdiyoventriküler Ritim (AIVR)", EcgCategory::Ventricular, Urgency::Caution, false,
        74, 0, 148, 390, -50, RhythmMode::Aivr, mflag(MorphFlag::AbsentP), StProfile::None,
        LeadId::II, WaveHighlight::QRSComplex,
        "Düzenli 50-110/dk, P'siz geniş QRS (yavaş VT görünümü).",
        "STEMI sonrası başarılı reperfüzyonun klasik işaretidir.",
        "Genelde benign ve kendini sınırlar; antiaritmik VERME!",
        {18, 11, 28}
    },
    {
        23, "ASY", "Asistoli (Düz Çizgi)", EcgCategory::Ventricular, Urgency::Critical, false,
        0, 0, 0, 0, 0, RhythmMode::Asystole, mflag(MorphFlag::AbsentP), StProfile::None,
        LeadId::II, WaveHighlight::QRSComplex,
        "Hiçbir elektriksel aktivite yok (düz/hafif dalgalı çizgi).",
        "Kablo kopması, düşük kazanç ve ince VF'yi mutlaka dışla!",
        "ŞOKLANMAZ! Yüksek kalite KPR + IV Adrenalin + 5H/5T.",
        {21, 5, 28}
    },

    // ==================== 5. AV İLETİ BLOKLARI (IDs 24..28) ====================
    {
        24, "AV1", "1. Derece AV Blok", EcgCategory::AvBlocks, Urgency::Info, false,
        68, 260, 88, 395, 60, RhythmMode::Regular, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::PRInterval,
        "Sabit ama uzamış PR aralığı (>200 ms / >1 büyük kare).",
        "Her P dalgasını bir QRS takip eder; atım düşmesi yoktur.",
        "Çoğu zaman benign; AV yavaşlatıcı ilaçları gözden geçir.",
        {25, 1, 26}
    },
    {
        25, "MOB1", "2. Derece Mobitz I (Wenckebach)", EcgCategory::AvBlocks, Urgency::Caution, false,
        64, 210, 88, 395, 60, RhythmMode::Mobitz1, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::PRInterval,
        "PR giderek uzar, ardından tek bir P iletilmez (QRS düşer).",
        "Grup vuru paterni; blok genelde AV düğüm düzeyindedir.",
        "İnferior MI'da sık ve genelde geçici; semptomatikse Atropin.",
        {26, 24, 27}
    },
    {
        26, "MOB2", "2. Derece Mobitz II AV Blok", EcgCategory::AvBlocks, Urgency::Critical, false,
        52, 165, 118, 405, 45, RhythmMode::Mobitz2, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::PRInterval,
        "İletilen vurularda PR tamamen SABİT; aniden QRS düşer.",
        "İnfranodal (His-Purkinje) blok; tam bloğa ilerleme riski yüksek!",
        "ACİL: Transkutanöz/kalıcı pacemaker hazırlığı yap (Atropin etkisiz).",
        {25, 27, 28}
    },
    {
        27, "AV21", "2:1 AV Blok", EcgCategory::AvBlocks, Urgency::Critical, false,
        42, 175, 102, 415, 55, RhythmMode::AvBlock2to1, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::PRInterval,
        "Her 2 P dalgasına karşılık yalnızca 1 QRS iletilir.",
        "Tek şeritte Mobitz I/II ayrılmaz; geniş QRS infranodal lehine.",
        "Hız çok düşükse geçici pacing ve yakın takip gerekir.",
        {28, 26, 2}
    },
    {
        28, "AV3", "3. Derece (Tam) AV Blok", EcgCategory::AvBlocks, Urgency::Critical, false,
        36, 0, 134, 430, 35, RhythmMode::CompleteBlock, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::PWave,
        "Tam AV disosiyasyon: P-P düzenli, R-R düzenli ama bağımsız!",
        "Atriyal hız (~75/dk) ventriküler kaçış hızından (~36/dk) yüksektir.",
        "ACİL: Transkutanöz pacing → Kalıcı pacemaker (İnferior MI/Lyme ara).",
        {27, 26, 11}
    },

    // ==================== 6. DAL BLOKLARI & WPW (IDs 29..33) ====================
    {
        29, "RBBB", "Sağ Dal Bloğu (RBBB)", EcgCategory::BundleBlocks, Urgency::Caution, true,
        74, 160, 136, 400, 65, RhythmMode::Regular, mflag(MorphFlag::Rbbb), StProfile::None,
        LeadId::V1, WaveHighlight::QRSComplex,
        "QRS ≥120 ms, V1'de rSR' (M şekli / tavşan kulağı).",
        "DI ve V5-V6'da geniş, yayvan S dalgası; V1-V3'te T negatif.",
        "Yeni RBBB + göğüs ağrısı veya dispnede proksimal LAD / PE düşün.",
        {30, 31, 43}
    },
    {
        30, "LBBB", "Sol Dal Bloğu (LBBB)", EcgCategory::BundleBlocks, Urgency::Critical, true,
        74, 165, 146, 415, -20, RhythmMode::Regular, mflag(MorphFlag::Lbbb), StProfile::None,
        LeadId::V6, WaveHighlight::QRSComplex,
        "QRS ≥120 ms, DI-aVL-V5-V6'da geniş çentikli R, Q yok.",
        "V1'de derin geniş QS/rS; ST-T her zaman QRS'e zıt (diskordan).",
        "Göğüs ağrısında Sgarbossa kriterlerine bak (konkordan ST↑!).",
        {29, 45, 33}
    },
    {
        31, "LAFB", "Sol Anterior Hemiblok (LAFB)", EcgCategory::BundleBlocks, Urgency::Info, true,
        72, 160, 102, 390, -55, RhythmMode::Regular, mflag(MorphFlag::None), StProfile::None,
        LeadId::aVF, WaveHighlight::QRSComplex,
        "Belirgin sol aks (-45° ile -90°), QRS <120 ms.",
        "DI-aVL'de qR, DII-DIII-aVF'de derin S'li rS paterni.",
        "RBBB ile birleşirse Bifasiküler Blok olur; senkopta dikkat.",
        {32, 30, 29}
    },
    {
        32, "LPFB", "Sol Posterior Hemiblok (LPFB)", EcgCategory::BundleBlocks, Urgency::Caution, true,
        74, 160, 104, 390, 118, RhythmMode::Regular, mflag(MorphFlag::None), StProfile::None,
        LeadId::I, WaveHighlight::QRSComplex,
        "Sağ aks sapması (>+90°), DI-aVL'de rS, DII-III-aVF'de qR.",
        "Nadir; tanı için RVH ve lateral MI mutlaka dışlanmalıdır.",
        "RBBB ile birlikteyse trifasiküler blok riski çok yüksektir.",
        {31, 44, 29}
    },
    {
        33, "WPW", "WPW Sendromu (Pre-eksitasyon)", EcgCategory::BundleBlocks, Urgency::Critical, true,
        76, 102, 130, 395, 45, RhythmMode::Regular, mflag(MorphFlag::WpwDelta), StProfile::None,
        LeadId::V4, WaveHighlight::DeltaWave,
        "Kısa PR (<120 ms) + QRS başlangıcında eğimli Delta dalgası.",
        "Geniş QRS (>110 ms); inferiorda psödo-Q dalgası ile MI'ı taklit eder!",
        "AF + WPW'de AV bloklayıcı (Adenozin/Verapamil/Digoksin) KONTRENDİKE!",
        {30, 29, 13}
    },

    // ==================== 7. İSKEMİ & İNFARKTÜS (IDs 34..42) ====================
    {
        34, "ANT", "Anterior STEMI (LAD)", EcgCategory::Ischemia, Urgency::Critical, true,
        88, 160, 94, 390, 50, RhythmMode::Regular, mflag(MorphFlag::None), StProfile::Anterior,
        LeadId::V3, WaveHighlight::STSegment,
        "V1-V4'te konveks ST elevasyonu (≥2 mm erkek, ≥1.5 mm kadın).",
        "Geniş anterior tutulumda DI-aVL yükselir, DII-III-aVF çöker.",
        "ACİL: Derhal primer PKG (kateter lab) aktivasyonu!",
        {35, 38, 41}
    },
    {
        35, "INF", "İnferior STEMI (RCA)", EcgCategory::Ischemia, Urgency::Critical, true,
        62, 175, 92, 400, 60, RhythmMode::Regular, mflag(MorphFlag::None), StProfile::Inferior,
        LeadId::II, WaveHighlight::STSegment,
        "DII, DIII, aVF'de ST elevasyonu + DI ve aVL'de resiprokal ST↓.",
        "DIII > DII elevasyonu RCA'yı düşündürür; Sağ EKG (V4R) çek!",
        "ACİL: Reperfüzyon! Sağ ventrikül MI'da nitrat verme, sıvı ver.",
        {34, 36, 41}
    },
    {
        36, "LAT", "Lateral STEMI (LCx)", EcgCategory::Ischemia, Urgency::Critical, true,
        84, 160, 92, 390, 35, RhythmMode::Regular, mflag(MorphFlag::None), StProfile::Lateral,
        LeadId::V5, WaveHighlight::STSegment,
        "DI, aVL, V5, V6'da ST elevasyonu; DIII-aVF'de resiprokal ST↓.",
        "Yüksek lateralde sadece DI-aVL etkilenebilir; gözden kaçırma!",
        "ACİL: Primer PKG; posteriyor tutulum (V7-V9) açısından kontrol et.",
        {34, 35, 45}
    },
    {
        37, "POST", "Posteriyor MI (Ayna Görüntü)", EcgCategory::Ischemia, Urgency::Critical, true,
        82, 160, 92, 390, 60, RhythmMode::Regular, mflag(MorphFlag::None), StProfile::Posterior,
        LeadId::V2, WaveHighlight::STSegment,
        "V1-V3'te horizontal ST depresyonu + yüksek geniş R + dik T.",
        "Posteriyor duvarın ayna görüntüsüdür; V7-V9'da ST↑ doğrular!",
        "ACİL STEMI eşdeğeri: Yalnızca NSTEMI sanma, reperfüzyon planla.",
        {38, 34, 39}
    },
    {
        38, "NSTE", "Subendokardiyal İskemi / NSTEMI", EcgCategory::Ischemia, Urgency::Critical, true,
        94, 160, 90, 385, 55, RhythmMode::Regular, mflag(MorphFlag::None), StProfile::SubendoIschemia,
        LeadId::V5, WaveHighlight::STSegment,
        "Yaygın horizontal/downsloping ST çökmesi + aVR'de ST↑.",
        "aVR elevasyonu + yaygın ST↓: Sol Ana Koroner (LMCA) uyarısı!",
        "ACİL: Seri troponin, antiiskemik/antitrombotik, erken anjiyo.",
        {37, 45, 42}
    },
    {
        39, "WEL", "Wellens Sendromu (Kritik LAD)", EcgCategory::Ischemia, Urgency::Critical, true,
        70, 160, 90, 415, 55, RhythmMode::Regular, mflag(MorphFlag::WellensB), StProfile::WellensV2V3,
        LeadId::V2, WaveHighlight::TWave,
        "V2-V3'te derin simetrik T negatifliği (Tip B) veya bifazik T (Tip A).",
        "Ağrı geçtikten sonra görünür; patolojik Q yok, R kaybı yok.",
        "KRİTİK: EFOR TESTİ YASAK! Proksimal LAD darlığı → Erken anjiyo.",
        {34, 40, 38}
    },
    {
        40, "dWIN", "de Winter T Paterni (LAD)", EcgCategory::Ischemia, Urgency::Critical, true,
        86, 160, 90, 380, 55, RhythmMode::Regular, mflag(MorphFlag::DeWinter), StProfile::DeWinterV2V4,
        LeadId::V3, WaveHighlight::STSegment,
        "V1-V4'te J noktasında 1-3 mm yukarı eğimli ST↓ + dev simetrik T.",
        "Klasik ST elevasyonu yoktur ama proksimal LAD tam tıkalıdır!",
        "ACİL STEMI eşdeğeri: Derhal kateter laboratuvarını aktive et.",
        {34, 43, 39}
    },
    {
        41, "PERI", "Akut Perikardit", EcgCategory::Ischemia, Urgency::Caution, true,
        96, 155, 88, 370, 60, RhythmMode::Regular, mflag(MorphFlag::Pericarditis), StProfile::Pericarditis,
        LeadId::II, WaveHighlight::STSegment,
        "Yaygın konkav (gülen yüz) ST↑ + PR depresyonu (aVR'de PR↑, ST↓).",
        "Tek bir koroner bölgeye uymaz; resiprokal ST↓ yoktur (aVR hariç).",
        "Öne eğilince azalan ağrı; NSAİİ + Kolşisin (antikoagülan verme).",
        {34, 35, 1}
    },
    {
        42, "OLDQ", "Eski Q Dalgalı MI (İnferior)", EcgCategory::Ischemia, Urgency::Info, true,
        70, 165, 94, 395, 25, RhythmMode::Regular, mflag(MorphFlag::OldQWave), StProfile::None,
        LeadId::III, WaveHighlight::QRSComplex,
        "DII-DIII-aVF'de derin/geniş patolojik Q (>40 ms, >%25 R).",
        "ST izoelektrik hatta dönmüş; geçirilmiş transmural skar.",
        "Önceki EKG ile karşılaştır; yeni göğüs ağrısında seri takip.",
        {35, 31, 44}
    },

    // ==================== 8. ELEKTROLİT & İLAÇ (IDs 43..45) ====================
    {
        43, "HYPK", "Hiperkalemi (Orta-Ağır)", EcgCategory::Electrolyte, Urgency::Critical, false,
        58, 230, 134, 380, 50, RhythmMode::Regular, mflag(MorphFlag::PeakedT), StProfile::None,
        LeadId::V3, WaveHighlight::TWave,
        "Dar tabanlı sivri çadır T → düzleşen P, uzayan PR, geniş QRS.",
        "K+ >7.5 mEq/L olunca 'Sine-Wave' ve VF/Asistoli gelişir!",
        "ACİL: IV Kalsiyum Glukonat (membran koru) + İnsülin/Dekstroz!",
        {40, 34, 44}
    },
    {
        44, "LOK", "Hipokalemi (U Dalgası)", EcgCategory::Electrolyte, Urgency::Caution, false,
        76, 165, 88, 470, 60, RhythmMode::Regular, mflag(MorphFlag::HypoKUWave), StProfile::None,
        LeadId::V3, WaveHighlight::UWave,
        "ST çökmesi, düzleşmiş T ve T ardında belirgin pozitif U dalgası.",
        "T+U birleşerek psödo-uzun QT yapar; Torsades riski artar.",
        "Potasyum + eşlik eden Magnezyum replasmanı yap.",
        {43, 19, 45}
    },
    {
        45, "DIG", "Digoksin Etkisi (Kepçe ST)", EcgCategory::Electrolyte, Urgency::Info, false,
        62, 190, 88, 330, 55, RhythmMode::Regular, mflag(MorphFlag::DigoxinScoop), StProfile::None,
        LeadId::V5, WaveHighlight::STSegment,
        "Aşağı sarkan kepçe (Salvador Dali bıyığı) ST çökmesi + kısa QT.",
        "Tek başına toksisite değil, ilacı kullandığının göstergesidir.",
        "Toksisitede: VES, kavşak ritmi, bloklu AT ve bradikardi gelişir.",
        {38, 44, 46}
    },

    // ==================== 9. ÖZEL SENDROM & PACEMAKER (IDs 46..48) ====================
    {
        46, "BRUG", "Brugada Sendromu (Tip 1)", EcgCategory::Special, Urgency::Critical, true,
        72, 165, 108, 390, 60, RhythmMode::Regular, mflag(MorphFlag::Brugada1), StProfile::BrugadaV1V2,
        LeadId::V1, WaveHighlight::STSegment,
        "V1-V2'de ≥2 mm kubbeli (coved) ST↑ + negatif T dalgası.",
        "Ateş, sodyum kanal blokeri ve uyku sırasında belirginleşir.",
        "Ani kardiyak ölüm (VF) riski! Ateşi düşür, kardiyoloji/ICD.",
        {29, 34, 41}
    },
    {
        47, "PACE", "Ventriküler Pacemaker (VVI)", EcgCategory::Special, Urgency::Info, true,
        70, 0, 152, 420, -60, RhythmMode::PacedVvi, mflag(MorphFlag::Lbbb), StProfile::None,
        LeadId::II, WaveHighlight::PacingSpike,
        "Her geniş QRS (LBBB paternli) hemen önünde keskin dikey spike.",
        "RV apeks uyarıldığı için LBBB morfolojisi ve sol aks oluşur.",
        "Capture (spike sonrası QRS var mı?) ve Sensing kontrolü yap.",
        {30, 18, 28}
    },
    {
        48, "ART", "Gevşek Kablo Artefaktı (Sahte VF)", EcgCategory::Special, Urgency::Caution, false,
        72, 160, 88, 390, 60, RhythmMode::LooseLeadArtifact, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::QRSComplex,
        "Kaotik zemin içinde düzenli gerçek QRS tepecikleri seçilir!",
        "Hasta konuşuyor ve nabzı düzenli — monitör aldatmacası!",
        "Bir gözün ekranda, tüm duyuların hastada olsun! Kabloyu kontrol et.",
        {20, 21, 19}
    },
    {
        49, "OSB", "Hipotermi (Osborn J Dalgası)", EcgCategory::Electrolyte, Urgency::Critical, false,
        44, 195, 118, 455, 55, RhythmMode::Regular, mflag(MorphFlag::OsbornJ), StProfile::None,
        LeadId::V4, WaveHighlight::QRSComplex,
        "QRS-ST birleşiminde pozitif deve hörgücü (Osborn J dalgası).",
        "Bradikardi, uzamış PR/QRS/QT ve kas titreme artefaktı eşlik eder.",
        "Vücut ısısı <32°C bulgusu! Isıtma protokolü + VF riskine dikkat.",
        {43, 46, 2}
    },
    {
        50, "PE", "Pulmoner Emboli (S1Q3T3)", EcgCategory::Special, Urgency::Critical, true,
        118, 150, 96, 355, 108, RhythmMode::Regular, mflag(MorphFlag::S1Q3T3), StProfile::RvhStrain,
        LeadId::III, WaveHighlight::QRSComplex,
        "En sık sinüs taşikardisi; klasik S1Q3T3 + V1-V3 T negatifliği.",
        "DI'de derin S, DIII'te Q ve negatif T + sağ aks / sağ yüklenme.",
        "Dispne + taşikardide PE düşün (D-dimer / BT anjiyografi).",
        {3, 29, 35}
    },
    {
        51, "LVH", "Sol Ventrikül Hipertrofisi (LVH)", EcgCategory::Special, Urgency::Caution, true,
        72, 165, 104, 405, -15, RhythmMode::Regular, mflag(MorphFlag::Lvh), StProfile::LvhStrain,
        LeadId::V5, WaveHighlight::QRSComplex,
        "Sokolow-Lyon: S(V1) + R(V5/V6) ≥35 mm veya R(aVL) ≥11 mm.",
        "V5-V6'da yüksek voltaj R + asimetrik ST↓ ve T negatifliği (strain).",
        "Hipertansiyon, aort darlığı, HKMP araştır; EKO ile doğrula.",
        {30, 38, 36}
    },
    {
        52, "LQTS", "Uzun QT Sendromu (LQTS)", EcgCategory::Special, Urgency::Critical, false,
        64, 160, 88, 520, 60, RhythmMode::Regular, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::QTInterval,
        "QTc >450 ms (erkek) / >460 ms (kadın); >500 ms çok yüksek risk!",
        "T dalgası bitişi R-R mesafesinin yarısını geçiyorsa QT uzundur.",
        "Torsades de Pointes riski! QT uzatan ilaçları kes, K+/Mg++ düzelt.",
        {44, 19, 1}
    }
}};

inline const EcgPattern& get_pattern_by_index(size_t idx) noexcept {
    return kEcgCatalog[idx < kCatalogSize ? idx : 0u];
}

inline const EcgPattern* find_pattern_by_id(uint16_t id) noexcept {
    for (const auto& p : kEcgCatalog) {
        if (p.id == id) return &p;
    }
    return nullptr;
}

inline int find_pattern_index(uint16_t id) noexcept {
    for (size_t i = 0; i < kCatalogSize; ++i) {
        if (kEcgCatalog[i].id == id) return static_cast<int>(i);
    }
    return 0;
}

inline std::vector<size_t> patterns_in_category(int cat_filter) {
    std::vector<size_t> out;
    for (size_t i = 0; i < kCatalogSize; ++i) {
        if (cat_filter < 0 || static_cast<int>(kEcgCatalog[i].category) == cat_filter) {
            out.push_back(i);
        }
    }
    return out;
}

} // namespace ekg3ds
