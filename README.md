# EKG3DS v1.0 — Nintendo 3DS İnteraktif EKG Monitörü, Kütüphane ve Quiz

Nintendo 3DS için sıfırdan tasarlanmış, gerçek zamanlı **60 FPS 12-Derivasyon EKG sentez motoruna** sahip klinik eğitim, kütüphane, quiz ve ölçüm uygulaması.

> Bağımsız `UniqueId` (`0xE3D10`) ile 3DS Ana Menüsünde diğer homebrew uygulamaların (ör. Habit3DS) yanında çakışmadan ayrı bir uygulama olarak kurulur.

---

## Özellikler

* **Canlı 60 FPS EKG Monitörü & `ndsp` Nabız Bip Sesi:**
  * Matematiksel 12-derivasyon P-QRS-T sentez motoru (gerçek frontal aks projeksiyonları, aVR negatifliği, V1→V6 R progresyonu, STEMI + otomatik resiprokal ST çökmesi, RBBB/LBBB/WPW/Brugada/Osborn/Torsades/VF/Pacemaker dalgaları).
  * `25 / 50 mm/sn` kağıt hızı, `5 / 10 / 20 mm/mV` kalibrasyon çizgili voltaj ve gerçek QRS senkronlu `ndsp` monitör bip sesi.
  * **4 Klinik Tema (`SELECT` veya `START`):** *Yoğun Bakım (Fosfor Yeşili)*, *EKG Kağıdı (1mm/5mm Pembe)*, *Klinik Beyaz*, *Gece Nöbeti*.
* **Temel (7 Kısa & Görsel Modül):** Uzun metin yığını yok — 7 Adımda Okuma, Kağıt/Hız, Dalgalar & Aralıklar, 12-Derivasyon Koroner Harita, 2 Saniyede Aks, Hipertrofi/Bloklar, Acil Kırmızı Bayraklar (her biri üst ekranda canlı EKG demosuyla).
* **52 Çeşitli EKG Kütüphanesi (9 Kategori):**
  * *Sinüs · Atriyal · Kavşak/SVT · Ventriküler · AV Bloklar · Dal & WPW · İskemi & MI · Elektrolit & İlaç · Özel & Pacemaker* (+ Gevşek Kablo Sahte VF Artefaktı!).
  * Her kayıt için tek derivasyon (`I..V6` seçilebilir) veya **4×3 12-Derivasyon** görünümü, Dondur (`L`), Favori yıldızlama ve 3 maddelik özlü Cep Kriter Kartı (*Tanı Kriteri · Görsel İpucu · Klinik Yaklaşım*).
* **4 Modlu EKG Okuma Quiz Oyunu:**
  * **Klasik Ritim Tanı** (10 soru, akıllı çeldiriciler),
  * **Acil Nöbet Modu** (90 sn · 3 can · kritik acil EKG'ler · rekor takibi),
  * **12-Derivasyon Lokalizasyon**,
  * **Zayıf Nokta Antrenmanı** (en çok yanlış yaptığın EKG'lere odaklanır).
* **3DS Klinik Araçları (`Araçlar` Sekmesi + `Y` Pergel):**
  * **Stylus EKG Pergeli (`Y`):** Şeridi dondurup stylus ile sürükleyerek anlık `ms`, küçük kare ve nabız (`/dk`) ölçümü.
  * **Canlı Fizyoloji Laboratuvarı (Sandbox):** Potasyum (`2.5–8.0 mEq/L`), Nabız, PR, QRS ve ST segmentini canlı değiştirip EKG'nin anında dönüşmesini izleme.
  * **360° Heksaksiyel Aks Çarkı** ve **Bazett / Fridericia QTc Hesaplayıcı**.

---

## GitHub Actions ile Tek Komutla Derleme (`.3dsx` ve `.cia`)

1. Yeni bir GitHub reposu aç (veya Codespace aç), `EKG3DS-v1.0-Final.zip` dosyasını ana klasöre yükle ve terminale yapıştır:
   ```bash
   unzip -oq EKG3DS-v1.0-Final.zip -d _tmp_ekg && \
   cp -a _tmp_ekg/EKG3DS/. . && \
   rm -rf _tmp_ekg EKG3DS-v1.0-Final.zip scripts/__pycache__ && \
   make test && make test-clean && \
   git add -A && \
   git commit -m "EKG3DS v1.0" && \
   git push
   ```
2. GitHub reposunda **Actions** sekmesinde **"Build EKG3DS v1.0 (.3dsx & .cia)"** tamamlanınca **Artifacts** bölümünden **`EKG3DS-v1.0-Final`** arşivini indir.

---

## Nintendo 3DS Kurulumu

* **Ana Menüye Kurulum (`.cia` — Önerilen):** `EKG3DS.cia` dosyasını SD kartta `cias/` klasörüne at → **FBI** → **SD → cias → `EKG3DS.cia` → Install and delete CIA**.
* **Homebrew Launcher (`.3dsx`):** `EKG3DS.3dsx` dosyasını SD kartta `/3ds/EKG3DS/EKG3DS.3dsx` konumuna kopyala.

> Ayarlar ve quiz istatistikleri `sdmc:/3ds/EKG3DS/` klasöründe otomatik saklanır.
