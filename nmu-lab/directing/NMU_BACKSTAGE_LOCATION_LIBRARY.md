# NMU Backstage Location Library (M5.1 — IN-GAME VERIFIED / APPROVED kapsamıyla)

**Sürüm:** 1.0 (M5.1 R1 onayı) · **Tarih:** 2026-12-20 · **Eklenti:** NMU Directing 0.7.0 (değişmedi) · **Ana belge:** `NMU_DIRECTING_REFERENCE.md` · **Uyumluluk analizi:** `M51_BACKSTAGE_COMPATIBILITY.md`

Bu belge, oyunun beş kendi backstage mekânı için NMU Directing prodüksiyon referansıdır. Gelecekte Cutscene Production Studio sohbetinde bütün backstage segmentleri için üretim kaynağı olacaktır.

## 0. Doğrulama durumu — önce bunu oku

**M5.1 R1 paketi NMU tarafından oyunda test edildi ve onaylandı (2026-12-20):** "beş backstage demosunun görsel prodüksiyonu ve güncel ses düzenlemeleri kabul edildi."
**VERIFIED yalnız o paketin gerçekten kullandığı şeyleri kapsar** (her mekânın demosunda oynanan konumlar, özel çekimler, yürüyüşler, animasyonlar, ses ayarları). Demolarda
**kullanılmayan** her şey (aşağıda "kapsam dışı" olarak sayılır) önceki etiketiyle kalır. Beş karakterli backstage (T6) ve 6–8 karakter **doğrulanmış değildir**.

| Etiket | Anlamı |
|---|---|
| **EVIDENCE / BELGE** | (VERIFIED olmayan satırlar için) Oyunun belleğinden okunmuş veri: Snapshot 1 (`marks.csv`, `camera_moves.csv`, 2026-12-15) veya `LOCATION_REFERENCE.md`. Sayı doğru, ama **oyunda görsel sonucu görülmedi** (VERIFIED değil). |
| **ÇIKARIM / INFERRED** | EVIDENCE sayılarından hesaplanan: iki mark arası düz hat, 35 birimlik uzantı, numarası belgelerde adlandırılmamış çekim. |
| **DOĞRULANMAMIŞ / UNVERIFIED** | Veri yok (ör. zeminin var olup olmadığı). |
| **STATİK** | `check.py` hesap/simülasyon sonucu (add-on ↔ host test). |
| **OYUN TESTİ GEREKİR** | Yalnız oyunda görülerek çözülebilir. |
| **VERIFIED** | Oyunda NMU tarafından görülüp onaylandı (M5.1 R1, 2026-12-20): yalnız kullanılan konum/çekim/hareket/etkileşim/ses ayarları. Yeni ayar ya da kullanılmayan öğe VERIFIED sayılmaz |

**Mekân bölümlerindeki "DOĞRULANMAMIŞ / OYUN TESTİ GEREKİR" ifadeleri** demoların kullandığı öğeler için onayla aşılmıştır (her mekânın "Doğrulama durumu" satırı); kullanılmayan öğeler için geçerli kalır. "Bilinen sınırlamalar" listeleri korunmuştur: onay, o sınırlamaların yeni demolarda da aşılacağı anlamına gelmez
(yeni konum, çekim veya hareket yine bu belgenin B1–B17 kurallarıyla ve yeni testle doğrulanır).

Koordinat kaynağı: Snapshot 1 mark tablosu (kullanıcı çıktısı, bu depoda yeniden dağıtılmadı) — beş mekânın 42 mark'ı ve 44 çekim gözü `data/backstage_geometry.json` dosyasına yalnız gereken kadarıyla alındı.

## 1. Ortak üretim standardı (backstage'e özgü; ring değerleri uygulanmaz)

| # | Kural | Neden / kaynak |
|---|---|---|
| B1 | Ring koordinatları ve ring kamera preset'leri **kullanılmaz**; backstage'e yalnız o mekânın mark'ları ve çekim gözleri girer | Kapsam kararı (M5.1) |
| B2 | Karakter konumu = native mark, iki native mark arası düz hat, veya native mark hattının ≤ 35 birim uzantısı (ÇIKARIM; rapora "not" olarak yazılır). Bunların dışı **DOĞRULANMAMIŞ** sayılır ve belgelenir | Duvar/dekor verisi yok; oyunun kendi bastığı yerler en güvenlisi |
| B3 | Sabit kamera gözü = native kamera gözü (≤ 2 birim), ona ≤ 45 birim yakın, veya native göz → native mark bakış hattı üzerinde (göz yüksekliği ±30). Kayan kamera: native kayan çekimin ≤ 30 birim yakını | Kameranın duvar arkasına geçmemesi için "oyunun kendi kameralarının içinde kal" (`check.py` `backstage_checks`, sert denetim) |
| B4 | Bakış yüksekliği: karakter yüzleri kadrajda, kafa balon çizgisinin (0.36) altında; kayan çekimde her ara kare ≤ 0.12 | Balon kuralı (referans §5) |
| B5 | Karakterler arası ≥ 100 birim (MOVE alıcısı ≥ 74); yürüyüş geçişinde ≥ 75 | M1–M4.6 kuralları |
| B6 | Konuşmayan karakter hareket etmez; konuşma `say` + `"camera": false` + özel CAM | M1.2b, M4.6 |
| B7 | `{"wait":n}` yasak (yuhalama 79 çalar); duraklama `5Bnn0000` | R43 |
| B8 | Kapanış: kadroda ikisinin de olduğu `camera` adımı + sabit CAM + ≥ 60 kare (demolarda 120); sonrasında kamera değiştiren adım yok; kadrosuz `place` yok | K1–K7, R58 |
| B9 | Seyirci sesi zorunlu değil; mekâna uygun ses OYUN TESTİ GEREKİR | M5.1 kararı |
| B10 | Aynı karede çalışan adımlar için R44d: kamera adımı → `5B010000` → POS (kesmede yer değiştirme) | R44d |
| B11 | `CROWD 0` backstage'de çalışır (T3 kaydı: −63 dBFS sabit); `{"music":"on"}` T1'de çaldı (−18 dBFS). R1 düzeyleri IN-GAME VERIFIED (kulakla onaylandı) | §12 |

## 2. Komut uyumluluğu (özet; ayrıntı: `M51_BACKSTAGE_COMPATIBILITY.md` §2)

| Komut | Backstage'de | Durum |
|---|---|---|
| POS, FACE, TURN | Mark tablosu yazımı mekândan bağımsız | STATİK; görsel OYUN TESTİ GEREKİR |
| CAM, GLIDE, FOLLOW | Menü kamerası (33°, x aynalı) mekândan bağımsız; geometri sınırı B3 | STATİK; görsel OYUN TESTİ GEREKİR |
| ORBIT | Kullanılmadı; kapalı mekânda duvar riski | Önerilmez |
| WALK | Mark'lı = eklenti yürüyüşü (çarpışma yok); mark'sız = native kapı yürüyüşü (yalnız hall ve parking lot) | STATİK; native kapı OYUN TESTİ GEREKİR |
| ANIM, MOVE, BELT | Dosya animasyonları mekândan bağımsız | STATİK; T5 oyunda denenecek |
| MUSIC, CROWD, MIX | Oyun ses sistemi; backstage'de çalma davranışı bilinmiyor | OYUN TESTİ GEREKİR |
| EXTRA / XWALK (5+ karakter) | Ring/stage'de doğrulandı, backstage'de denenmedi | T6'ya ertelendi |
| Native `entrance` | Yalnız `place stage` | Backstage'de yok |
| Native diyalog (`say`) | `talk` animasyonu + `"camera": false` + özel CAM | STATİK |
| Nesneler | Mikrofon (ANIM 3/6/7/27), içecek (13 `drink`) | `drink` OYUN TESTİ GEREKİR |

## 3. Mekân özeti

| Mekân | Place ID | Stage ID | JSON alias'ları | Kapılar | Demo |
|---|---|---|---|---|---|
| Hallway (koridor) | 1 | 20 | `hall`, `hallway` | 55, 57 | T1 (`nmu_m51_t1_hallway.json`) |
| Locker Room (soyunma odası) | 2 | 24 | `locker room`, `dressing room` | yok | T2 (`nmu_m51_t2_locker_room.json`) |
| Pool Hall / Bar | 4 | 21 | `pool hall`, `sports lounge`, `bar` | yok | T3 (`nmu_m51_t3_bar.json`) |
| Parking Lot (otopark) | 5 | 22 | `parking lot`, `garage` | 70, 72, 74 | T4 (`nmu_m51_t4_parking_lot.json`) |
| Boiler Room (kazan dairesi) | 3 | 23 | `boiler room` | yok | T5 (`nmu_m51_t5_boiler_room.json`) |

Not: `place` adımı için `"place": "<alias>"`; `hall`, `locker room`, `boiler room`, `bar`, `parking lot` yeterli. Mark'lar `at` ile spot sırasında çağrılır (aşağıdaki tablolar).

## 4. Hallway (koridor)

| Alan | Değer |
|---|---|
| Place ID / Stage ID | 1 / 20 (EVIDENCE: `LOCATION_REFERENCE.md`) |
| JSON alias | `hall`, `hallway` |
| Demo | T1 — menü adı "NMU M51 T1 - HALLWAY", dosya `stories/nmu_m51_t1_hallway.json`, kadro: Triple H, Vince McMahon |
| Maksimum doğrulanmış karakter | **2 (T1: Triple H, Vince McMahon)** — IN-GAME VERIFIED. |
| Doğrulama durumu | **IN-GAME VERIFIED / APPROVED (2026-12-20, T1 R1):** T1'in konumları (Vince başlangıcı (0, 170) dahil), özel çekimleri (genel, yakın, iki kişilik, kapanış; göz noktaları: eski 106, 79 yeri, 81 yeri, 82 başı), native kapı 1 girişi (55→56, çekim 77), Vince'in 59→60 yürüyüşü, Triple H'nin kapı 2 hattında çıkışı, konuşma animasyonları ve R1 sesi (uğultu 128, şarkı MIX 28, tepki 74/73). Kullanılmayan öğeler (aşağıdaki tablolarda VERIFIED olarak işaretlenmeyenler) kapsam dışıdır. |

**Koordinat sistemi.** Mark uzayı. Koridor ekseni z: kapı mark'ları z = −650…−50, uç mark'lar z = +360…+440; x yalnız −150…0 aralığında mark'larla biliniyor (EVIDENCE: Snapshot 1 `marks.csv`). x = 0 hattı birinci kapının hattı, x = −75 hattı ikinci kapının hattı. Yön 0° = +z, 180° = −z. Kamera x'i aynalı (kamera x = −mark x; K0, referans §3).

**Zemin yüksekliği.** y = 0 (EVIDENCE: tüm 11 koridor mark'ında y = 0). Eğim/basamak bilinmiyor; kapı eşiği için y verisi yok.

**Native mark'lar** (EVIDENCE; mark uzayı, birim = oyun birimi, 30 kare ≈ 1 sn, yürüyüş 4 birim/kare):

| `at` | mark | x | y | z | yön° (0=+z, 90=+x) | Not |
|---|---|---|---|---|---|---|
| 1 | 59 | 0 | 0 | -60 | 0 |  |
| 2 | 60 | 0 | 0 | 60 | 180 |  |
| 3 | 62 | -75 | 0 | -150 | 0 |  |
| 4 | 64 | -150 | 0 | 440 | 135 |  |
| 5 | 65 | -150 | 0 | 360 | 90 |  |
| 6 | 63 | 0 | 0 | -50 | 180 |  |
| — | 55 | 0 | 0 | -600 | 0 | spot listesinde yok (`at` ile verilemez; yalnız `walk`/kapı çifti) |
| — | 56 | 0 | 0 | -50 | 0 | spot listesinde yok (`at` ile verilemez; yalnız `walk`/kapı çifti) |
| — | 57 | -75 | 0 | -650 | 0 | spot listesinde yok (`at` ile verilemez; yalnız `walk`/kapı çifti) |
| — | 58 | -75 | 0 | -100 | 0 | spot listesinde yok (`at` ile verilemez; yalnız `walk`/kapı çifti) |
| — | 61 | 0 | 0 | 50 | 0 | spot listesinde yok (`at` ile verilemez; yalnız `walk`/kapı çifti) |

**Kapılar ve çıkışlar.** Kapı 1: mark 55 (0, 0, −600) → mark 56 (0, 0, −50); `walk` (mark'sız) bu hattı yürür, oyunun kapı çekimi 77 çalışır (272 kare kayan; kadraja 55 hattı girer). Kapı 2: mark 57 (−75, 0, −650) → 58 (−75, 0, −100), çekim 83 (272 kare). İkisi de BELGE/EVIDENCE (mark koordinatları + `SNAPSHOT_1` çekim tablosu). Native **çıkış** yok: çıkış için kapı hattında geriye `walk` (T1: 62 → (−75, −450)) ve kamera kesmesi kullanılır (ÇIKARIM).

**Güvenli karakter konumları.** Güvenli = oyunun kendi mark'ı veya iki mark arası düz hat: **59** (0, −60), **60** (0, 60), **63** (0, −50), **62** (−75, −150), **58** (−75, −100), **64/65** (−150, 440/360, koridorun uzak ucu). T1'deki Vince başlangıcı (0, 0, 170) mark 60'ın 110 birim ötesidir: **DOĞRULANMAMIŞ zemin** (veri yok).

**Güvenli yürüyüş yolları.** 1) Kapı 1 hattı (0, −600) → (0, −50) = oyunun kendi yürüyüşü [EVIDENCE]. 2) Kapı 2 hattı (−75, −650) → (−75, −100) [EVIDENCE]. 3) 59 → 60 doğrultusu (0, −60) → (0, 60) [ÇIKARIM: iki native mark arası düz hat; T1'de Vince bunu yürür]. 4) Kapı 2 hattı üzerinde geriye (−75, −150) → (−75, −450) [ÇIKARIM; T1 çıkışı].

**Kamera preset'leri.** Oyunun kendi çekim gözleri (mark uzayında; CAM komutuna `−x` ile yazılır). BELGE = `SNAPSHOT_1_FINDINGS` adlandırdığı çekim; ÇIKARIM = numarası çekim tablosunda var, kullanımı adlandırılmamış:

| çekim | düzey | tür | göz (mark uzayı x,y,z) | yatay bakış° | dikey° | oyunun kullanımı |
|---|---|---|---|---|---|---|
| 77 | BELGE/EVIDENCE | kayan | (-100, 80, -300) → (-100, 80, 240) (272 kare) | 164 | +13 | door m55 |
| 78 | BELGE/EVIDENCE | kesme | (194, 129, -6) | 275 | +7 | pair m59+m60, pair m56+m60 |
| 79 | BELGE/EVIDENCE | kesme | (-118, 201, 137) | 150 | -12 | close m59, close m56 |
| 80 | ÇIKARIM | kayan | (0, 172, -200) → (0, 172, -400) (182 kare) | 0 | +0 | — |
| 81 | BELGE/EVIDENCE | kesme | (-118, 45, -113) | 33 | +26 | close m60 |
| 82 | BELGE/EVIDENCE | kayan | (230, 169, -130) → (39, 206, 267) (182 kare) | 297 → 186 | -5 → -7 | one, two, wide |
| 83 | BELGE/EVIDENCE | kayan | (-127, 154, -400) → (-127, 154, 140) (272 kare) | 156 | +3 | door m57 |
| 84 | BELGE/EVIDENCE | kesme | (194, 129, -6) | 239 | +2 | close m62 |
| 85 | ÇIKARIM | kayan | (256, 141, -331) → (415, 140, -100) (182 kare) | 335 → 256 | +2 | — |
| 106 | BELGE/EVIDENCE | kesme | (-21, 164, 552) | 221 | -1 | close m65, pair m64+m65 |
| 107 | BELGE/EVIDENCE | kesme | (10, 158, 305) | 303 | +3 | close m64 |

**Desteklenen animasyonlar.** Konuşma `talk` (native, `say` ile), `stand`, `walk` (eklenti/native), `turn`; `ANIM` dosya animasyonları mekândan bağımsız (STATİK). Backstage'de özel olarak görülen animasyon yok; bu mekânda kullanılanlar demoda: `stand`, `walk` (native kapı + eklenti), `talk`; fiziksel animasyon yok.

**Fiziksel etkileşim alanları.** Bilinmiyor. Koridorun genişliği (x yönü) yalnız 0 / −75 / −150 hatlarından biliniyor; MOVE için gereken 74+ birim boş zemin (R36) bu dar koridorda **doğrulanmadı**. Fiziksel saldırı için önerilmez (OYUN TESTİ GEREKİR).

**Ses seçenekleri** (güncel ayarlar ve ölçümler: §12). Sahne kendisi ortam sesi başlatmaz. `{"music":"on"}` sahne şarkısı (T1'de denendi: kapı girişinden kapanışa) — backstage'de ne çaldığı OYUN TESTİ GEREKİR. `{"wait":n}` **kullanılmaz** (yuhalama 79). Seyirci uğultusu gerekmez.

**Bilinen sınırlamalar.**

- Vince başlangıç zemini (0, 170) çıkarımdır; zemin yoksa karakter boşlukta/duvar içinde kalabilir.
- Koridorun duvarları/kapıları/dekoru bilinmiyor; yalnız oyunun kendi çekim gözleri "içeride" kabul edildi.
- Native kapı kamerası (77/83) kendi hattında kayar; oyuncu `walk` ile aynı hatta durursa kamera aktörün yakınından geçebilir (OYUN TESTİ GEREKİR).
- Kapı çıkışı için native animasyon/kapanma yok; çıkış yürüyüşü kapı hattında biter, karakter kapıdan geçmez.

## 5. Locker Room (soyunma odası)

| Alan | Değer |
|---|---|
| Place ID / Stage ID | 2 / 24 (EVIDENCE: `LOCATION_REFERENCE.md`) |
| JSON alias | `locker room`, `dressing room` |
| Demo | T2 — menü adı "NMU M51 T2 - LOCKER ROOM", dosya `stories/nmu_m51_t2_locker_room.json`, kadro: Triple H, X-Pac, Road Dogg, Mr. Ass |
| Maksimum doğrulanmış karakter | **4 (T2: Triple H, X-Pac, Road Dogg, Mr. Ass)** — IN-GAME VERIFIED. Beş kişi (T6) doğrulanmadı. |
| Doğrulama durumu | **IN-GAME VERIFIED / APPROVED (2026-12-20, T2 R1):** T2'nin dört karakterlik yerleşimi (47, 48 uzantısı, 46 uzantısı), mark 44→45 yürüyüşü (kesmede beliren Mr. Ass), konuşana özel çekimler (88-son, 91-son), grup geniş (94), iki kişilik (96 yeri), kapanış ve R1 sesi (uğultu 100, şarkı MIX 10). Kullanılmayan öğeler (aşağıdaki tablolarda VERIFIED olarak işaretlenmeyenler) kapsam dışıdır. |

**Koordinat sistemi.** Mark uzayı. Oda x = 0…350, z = −180…+225 aralığında mark'larla biliniyor. Dikkat: 38 ve 45 aynı yerde (235, −90), 39 ve 47 aynı yerde (155, −180), 40 ve 48 aynı yerde (85, −180): spot çiftleri iki farklı `at` ile aynı noktaya çağrılır, **iki karakter aynı mark'a konmaz** (R14). Yön 0° = +z, 90° = +x.

**Zemin yüksekliği.** y = 0 (EVIDENCE: 11 mark). Bank/dolap yüksekliği bilinmiyor.

**Native mark'lar** (EVIDENCE; mark uzayı, birim = oyun birimi, 30 kare ≈ 1 sn, yürüyüş 4 birim/kare):

| `at` | mark | x | y | z | yön° (0=+z, 90=+x) | Not |
|---|---|---|---|---|---|---|
| 1 | 38 | 235 | 0 | -90 | 225 |  |
| 2 | 39 | 155 | 0 | -180 | 45 |  |
| 3 | 40 | 85 | 0 | -180 | 45 |  |
| 4 | 44 | 0 | 0 | 225 | 0 |  |
| 5 | 45 | 235 | 0 | -90 | 225 |  |
| 6 | 46 | 305 | 0 | -90 | 225 |  |
| 7 | 47 | 155 | 0 | -180 | 45 |  |
| 8 | 48 | 85 | 0 | -180 | 45 |  |
| — | 41 | 350 | 0 | -113 | 270 | spot listesinde yok (`at` ile verilemez; yalnız `walk`/kapı çifti) |
| — | 42 | 150 | 0 | -85 | 90 | spot listesinde yok (`at` ile verilemez; yalnız `walk`/kapı çifti) |
| — | 43 | 150 | 0 | -150 | 90 | spot listesinde yok (`at` ile verilemez; yalnız `walk`/kapı çifti) |

**Kapılar ve çıkışlar.** Kapı mark'ı ve native giriş/çıkış **yok**. Karakterler `stand at` ile görünür başlar; sonradan gelen karakter kamera kesmesinde (R44d) mark 44 (0, 0, 225, 0°) üzerinde belirir (T2'de Mr. Ass). 44 odanın uzak (+z) ucudur; neresi kapı bilinmiyor.

**Güvenli karakter konumları.** Native: **38/45** (235, −90) yön 225°, **39/47** (155, −180) yön 45°, **40/48** (85, −180) yön 45°, **46** (305, −90) yön 225°, **44** (0, 225) yön 0°. T2'nin kullandığı: Triple H = spot 7 (47: 155, −180); Road Dogg = (50, −180) [ÇIKARIM: 40/48 hattında 35 birim uzantı]; X-Pac = (340, −90) [ÇIKARIM: 46 hattında 35 birim]; Mr. Ass (0, 225) → (235, −90). Mark 41 (350, −113), 42 (150, −85), 43 (150, −150) sahipsiz.

**Güvenli yürüyüş yolları.** Mr. Ass 44 → 45: (0, 225) → (235, −90), yön 225° (native 44→45 hattı [EVIDENCE], hat boyunca mobilya olup olmadığı bilinmiyor). Diğer yürüyüşler T2'de yok.

**Kamera preset'leri.** Oyunun kendi çekim gözleri (mark uzayında; CAM komutuna `−x` ile yazılır). BELGE = `SNAPSHOT_1_FINDINGS` adlandırdığı çekim; ÇIKARIM = numarası çekim tablosunda var, kullanımı adlandırılmamış:

| çekim | düzey | tür | göz (mark uzayı x,y,z) | yatay bakış° | dikey° | oyunun kullanımı |
|---|---|---|---|---|---|---|
| 86 | BELGE/EVIDENCE | kesme | (339, 183, -379) | 327 | -6 | two |
| 87 | BELGE/EVIDENCE | kesme | (35, 150, 90) | 142 | +0 | pair m38+m39 |
| 88 | ÇIKARIM | kayan | (14, 183, 107) → (212, 180, 123) (182 kare) | 150 → 189 | -8 | — |
| 89 | BELGE/EVIDENCE | kesme | (341, 195, -290) | 309 | -7 | close m38 |
| 90 | ÇIKARIM | kesme | (222, 96, 204) | 214 | +12 | — |
| 91 | ÇIKARIM | kayan | (90, 171, -81) → (174, 170, -295) (182 kare) | 98 → 47 | -4 | — |
| 92 | ÇIKARIM | kayan | (282, 165, -252) → (317, 164, -22) (182 kare) | 315 → 246 | -5 | — |
| 93 | BELGE/EVIDENCE | kesme | (409, 170, 16) | 242 | -1 | close m39, close m42 |
| 94 | BELGE/EVIDENCE | kesme | (-40, 76, 445) | 171 | +17 | close m44, one, wide |
| 95 | ÇIKARIM | kayan | (168, 268, 135) → (-119, 217, -15) (182 kare) | 178 → 118 | -21 → -13 | — |
| 96 | BELGE/EVIDENCE | kesme | (346, 210, -346) | 320 | -9 | pair m45+m47 |

**Desteklenen animasyonlar.** Konuşma `talk` (native, `say` ile), `stand`, `walk` (eklenti/native), `turn`; `ANIM` dosya animasyonları mekândan bağımsız (STATİK). Backstage'de özel olarak görülen animasyon yok; bu mekânda kullanılanlar demoda: `stand`, `talk` (dört karakter), eklenti `walk`; fiziksel animasyon yok.

**Fiziksel etkileşim alanları.** Bilinmiyor. 38/45 ile 39/47 arası 120 birim (kısa), 40–39 arası 70. MOVE için 74+ birim: 38–40 (150) hattı yeterli görünüyor ama dolap/bank konumları bilinmiyor → fiziksel etkileşim OYUN TESTİ GEREKİR.

**Ses seçenekleri** (güncel ayarlar ve ölçümler: §12). Ortam sesi yok (T2 tamamen sessiz: müzik ve CROWD yok). Dört kişilik grup konuşması için `talk` animasyonu. Müzik/ambiyans backstage'de OYUN TESTİ GEREKİR.

**Bilinen sınırlamalar.**

- X-Pac ve Road Dogg konumları native mark'tan 35 birim uzantı (ÇIKARIM): bank/dolap içine girebilir.
- Mr. Ass'ın görünüş yeri (0, 225) odanın dışı/duvar olabilir; kesmede belirdiği için kadrajda gözükmemesi hedeflendi.
- 4 karakter bu küçük odada birbirine yakın (≥ 100 birim denetimi geçti, ama kadraj/çakışma görsel olarak doğrulanmadı).
- Konuşana özel çekimler native çekim gözlerine (88-son, 91-son) dayanır; çekim 88/91 "çıkarım" düzeyi: çekimin native kullanımı kesin değil.

## 6. Pool Hall / Bar

| Alan | Değer |
|---|---|
| Place ID / Stage ID | 4 / 21 (EVIDENCE: `LOCATION_REFERENCE.md`) |
| JSON alias | `pool hall`, `sports lounge`, `bar` |
| Demo | T3 — menü adı "NMU M51 T3 - BAR", dosya `stories/nmu_m51_t3_bar.json`, kadro: Bradshaw, Faarooq |
| Maksimum doğrulanmış karakter | **2 (T3: Bradshaw, Faarooq)** — IN-GAME VERIFIED. |
| Doğrulama durumu | **IN-GAME VERIFIED / APPROVED (2026-12-20, T3 R1):** T3'ün konumları (51, 52), genel kayan çekim (97), yakın çekimler (99, 101, 103 yeri), 53→54 yürüyüşü, `drink` kapanışı ve R1 sesi (uğultu 112, tepki 74). Kullanılmayan öğeler (aşağıdaki tablolarda VERIFIED olarak işaretlenmeyenler) kapsam dışıdır. |

**Koordinat sistemi.** Mark uzayı. Bar mark'ları x = −125…300, z = −40…+200 aralığında. Mark 52 ve 50 aynı nokta (50, 200), 51 (−30, 135) ve 53 (−20, 135) birbirine 10 birim. Yön 0° = +z, 90° = +x.

**Zemin yüksekliği.** y = 0 (EVIDENCE: 6 mark). Bilardo masası/bar tezgâhı konumları bilinmiyor; dekor çakışması statik olarak ölçülemez.

**Native mark'lar** (EVIDENCE; mark uzayı, birim = oyun birimi, 30 kare ≈ 1 sn, yürüyüş 4 birim/kare):

| `at` | mark | x | y | z | yön° (0=+z, 90=+x) | Not |
|---|---|---|---|---|---|---|
| 1 | 51 | -30 | 0 | 135 | 45 |  |
| 2 | 52 | 50 | 0 | 200 | 225 |  |
| 3 | 49 | 300 | 0 | -40 | 315 |  |
| 4 | 50 | 50 | 0 | 200 | 0 |  |
| 5 | 53 | -20 | 0 | 135 | 225 |  |
| 6 | 54 | -125 | 0 | 135 | 180 |  |

**Kapılar ve çıkışlar.** Kapı mark'ı ve native giriş/çıkış **yok**.

**Güvenli karakter konumları.** Native: **51** (−30, 135) 45°, **52** (50, 200) 225°, **53** (−20, 135) 225°, **54** (−125, 135) 180°, **49** (300, −40) 315°, **50** (50, 200) 0°. T3: Bradshaw = spot 1 (51), Faarooq = spot 2 (52): aralık 103; Bradshaw 53'e yürür → (−125, 135), yön 70° (native 53→54 hattı).

**Güvenli yürüyüş yolları.** 53 → 54: (−20, 135) → (−125, 135), tamamı z = 135 hattında [ÇIKARIM: iki native mark arası düz hat].

**Kamera preset'leri.** Oyunun kendi çekim gözleri (mark uzayında; CAM komutuna `−x` ile yazılır). BELGE = `SNAPSHOT_1_FINDINGS` adlandırdığı çekim; ÇIKARIM = numarası çekim tablosunda var, kullanımı adlandırılmamış:

| çekim | düzey | tür | göz (mark uzayı x,y,z) | yatay bakış° | dikey° | oyunun kullanımı |
|---|---|---|---|---|---|---|
| 97 | BELGE/EVIDENCE | kayan | (122, 250, 6) → (200, 253, 354) (182 kare) | 328 → 236 | -24 | close m50 |
| 98 | BELGE/EVIDENCE | kesme | (-287, 160, -6) | 57 | -7 | wide |
| 99 | BELGE/EVIDENCE | kesme | (43, 142, 311) | 201 | +2 | close m51 |
| 100 | ÇIKARIM | kesme | (-50, 96, 350) | 159 | +6 | — |
| 101 | BELGE/EVIDENCE | kesme | (134, 188, -27) | 328 | -10 | close m52, pair m51+m52, one, two |
| 102 | ÇIKARIM | kesme | (84, 201, -53) | 315 | -7 | — |
| 103 | BELGE/EVIDENCE | kesme | (-216, 205, -37) | 46 | -8 | close m53 |
| 104 | ÇIKARIM | kesme | (123, 262, 117) | 133 | -25 | — |
| 105 | ÇIKARIM | kayan | (-140, 240, -16) → (140, 240, -16) (182 kare) | 2 | -1 | — |

**Desteklenen animasyonlar.** Konuşma `talk` (native, `say` ile), `stand`, `walk` (eklenti/native), `turn`; `ANIM` dosya animasyonları mekândan bağımsız (STATİK). Backstage'de özel olarak görülen animasyon yok; bu mekânda kullanılanlar demoda: `stand`, `talk`, `walk`, `drink` (ANIM 13; **oyunda hiç görülmedi**).

**Fiziksel etkileşim alanları.** Bilinmiyor. Dekor yoğun olabilir (bilardo masası, taburelere benzer mark'lar: 51/53 ve 52 yön olarak taburelere işaret ediyor olabilir). Oturma animasyonu yok (yeni sistem yazılmadı). Fiziksel saldırı için önerilmez.

**Ses seçenekleri** (güncel ayarlar ve ölçümler: §12). R0: `CROWD 0` düzey 14 → kayıtta sabit −63 dBFS (çalıştı, duyulmadı). R1: düzey 112 + tek alçak mırıltı (tepki 74, düzey 30); ayrıntı §12.2. Şarkı yok. `{"wait":n}` kullanılmaz.

**Bilinen sınırlamalar.**

- İçecek (`do:"drink"`, sahne animasyonu 13) hiç oyunda görülmedi; nesne türü 28 çıkarımı.
- Dekor/çakışma: kamera 101 (134, 188, −27) ve 99 (43, 142, 311) native gözlerdir, ama duvar/dekor tarafı bilinmiyor.
- CROWD 0 backstage'de arena sesi gibi çalarsa mekâna uymaz; çalmazsa ambiyans yok.

## 7. Parking Lot (otopark)

| Alan | Değer |
|---|---|
| Place ID / Stage ID | 5 / 22 (EVIDENCE: `LOCATION_REFERENCE.md`) |
| JSON alias | `parking lot`, `garage` |
| Demo | T4 — menü adı "NMU M51 T4 - PARKING LOT", dosya `stories/nmu_m51_t4_parking_lot.json`, kadro: Steve Austin, The Rock |
| Maksimum doğrulanmış karakter | **2 (T4: Steve Austin, The Rock)** — IN-GAME VERIFIED. |
| Doğrulama durumu | **IN-GAME VERIFIED / APPROVED (2026-12-20, T4 R1):** T4'ün konumları (67; mark 70 başlangıcı), genel çekim (108), FOLLOW kamerası, diyalog çekimleri, mark 70 yürüyüşü, kapı 3 çıkışı (74→75, çekim 113) ve kapanış (109 yeri), R1 sesi (uğultu 96). Kullanılmayan öğeler (aşağıdaki tablolarda VERIFIED olarak işaretlenmeyenler) kapsam dışıdır. |

**Koordinat sistemi.** Mark uzayı. Otopark mark'ları x = −380…+500, z = −200…+250 aralığında (en geniş mekân). Kapı hatları x ekseni boyunca: 70→71 (−300 → 0), 72→73 (−380 → −80), 74→75 (0 → −300). Yön 0° = +z, 90° = +x.

**Zemin yüksekliği.** y = 0 (EVIDENCE: 10 mark). Rampa/bordür bilinmiyor.

**Native mark'lar** (EVIDENCE; mark uzayı, birim = oyun birimi, 30 kare ≈ 1 sn, yürüyüş 4 birim/kare):

| `at` | mark | x | y | z | yön° (0=+z, 90=+x) | Not |
|---|---|---|---|---|---|---|
| 1 | 66 | 0 | 0 | -100 | 90 |  |
| 2 | 67 | 120 | 0 | -100 | 270 |  |
| 3 | 69 | -80 | 0 | -200 | 90 |  |
| 4 | 68 | 500 | 0 | 250 | 225 |  |
| 5 | 70 | -300 | 0 | -100 | 90 | kapı mark'ı |
| 6 | 72 | -380 | 0 | -200 | 90 | kapı mark'ı |
| — | 71 | 0 | 0 | -100 | 90 | spot listesinde yok (`at` ile verilemez; yalnız `walk`/kapı çifti) |
| — | 73 | -80 | 0 | -200 | 90 | spot listesinde yok (`at` ile verilemez; yalnız `walk`/kapı çifti) |
| — | 74 | 0 | 0 | -100 | 270 | spot listesinde yok (`at` ile verilemez; yalnız `walk`/kapı çifti) |
| — | 75 | -300 | 0 | -100 | 270 | spot listesinde yok (`at` ile verilemez; yalnız `walk`/kapı çifti) |

**Kapılar ve çıkışlar.** Üç kapı. **Kapı 1:** mark 70 (−300, −100) → 71 (0, −100), çekim 112 (152 kare kayan). **Kapı 2:** 72 (−380, −200) → 73 (−80, −200), çekim 114 (182). **Kapı 3 (çıkış):** 74 (0, −100) → 75 (−300, −100), çekim 113 (52). Native giriş = `walk` (mark'sız); native çıkış = kapı 3 (BELGE). Hepsi EVIDENCE/BELGE, oyunda görülmedi.

**Güvenli karakter konumları.** Native: **66/71** (0, −100) 90°, **67** (120, −100) 270°, **69/73** (−80, −200) 90°, **68** (500, 250) 225°, **70** (−300, −100) 90°, **72** (−380, −200) 90°. T4: Rock = spot 2 (67); Austin başlangıçta kapı 1 başında (70, kadraj dışı) → `walk mark 70` (0, −100) yön 90° → Rock'tan 120. Çıkış: `walk mark 74` → (−300, −100) yön 270°.

**Güvenli yürüyüş yolları.** 70 → 71 (kapı 1) ve 74 → 75 (kapı 3): x ekseninde 300 birim, EVIDENCE (oyunun kendi yürüyüşü). 72 → 73 kapı 2.

**Kamera preset'leri.** Oyunun kendi çekim gözleri (mark uzayında; CAM komutuna `−x` ile yazılır). BELGE = `SNAPSHOT_1_FINDINGS` adlandırdığı çekim; ÇIKARIM = numarası çekim tablosunda var, kullanımı adlandırılmamış:

| çekim | düzey | tür | göz (mark uzayı x,y,z) | yatay bakış° | dikey° | oyunun kullanımı |
|---|---|---|---|---|---|---|
| 108 | BELGE/EVIDENCE | kesme | (-116, 188, -267) | 45 | -9 | one, two, wide |
| 109 | BELGE/EVIDENCE | kesme | (-93, 122, 77) | 133 | +7 | close m67 |
| 110 | ÇIKARIM | kayan | (251, 72, 207) → (441, 73, -7) (182 kare) | 78 → 16 | +22 → +20 | — |
| 111 | BELGE/EVIDENCE | kesme | (166, 56, -241) | 314 | +22 | close m66, close m71 |
| 112 | BELGE/EVIDENCE | kayan | (-138, 114, -227) → (162, 114, -227) (152 kare) | 312 | +9 | door m70 |
| 113 | BELGE/EVIDENCE | kayan | (202, 163, -229) → (-98, 163, -229) (52 kare) | 301 | -2 | door m74 |
| 114 | BELGE/EVIDENCE | kayan | (-100, 109, -200) → (200, 109, -200) (182 kare) | 296 | +14 | door m72 |
| 115 | BELGE/EVIDENCE | kayan | (142, 192, -540) → (454, 188, -99) (182 kare) | 342 → 269 | -7 | close m70 |
| 116 | ÇIKARIM | kesme | (-51, 82, 52) | 134 | +15 | — |
| 117 | BELGE/EVIDENCE | kesme | (269, 108, -330) | 317 | +1 | pair m66+m67, pair m67+m71 |

**Desteklenen animasyonlar.** Konuşma `talk` (native, `say` ile), `stand`, `walk` (eklenti/native), `turn`; `ANIM` dosya animasyonları mekândan bağımsız (STATİK). Backstage'de özel olarak görülen animasyon yok; bu mekânda kullanılanlar demoda: `stand`, `walk` (native kapı + eklenti), `talk`, FOLLOW kamerası; fiziksel animasyon yok.

**Fiziksel etkileşim alanları.** Geniş alan (en uygun aday): 66–67 aralığı 120, 66–70 arası 300. Ama araç/dekor konumları bilinmiyor. Fiziksel saldırı T4'te yok; denenmedi.

**Ses seçenekleri** (güncel ayarlar ve ölçümler: §12). Açık alan; ambiyans yok. T4 sessiz (müzik/CROWD yok). Araç sesi/sokak ambiyansı için ses kaynağı bilinmiyor.

**Bilinen sınırlamalar.**

- FOLLOW ofseti (162, 114, −127) duvar/araca girebilir (kip 1: karakterin konumuna göre).
- Native kapı çıkışı 113 yalnızca 52 kare; `walk` bitmeden kamera kesilebilir.
- Araç sürme/animasyonu bu milestone dışı; araçların konumu bilinmiyor, 66/69 hatları arabaların içinden geçebilir.

## 8. Boiler Room (kazan dairesi)

| Alan | Değer |
|---|---|
| Place ID / Stage ID | 3 / 23 (EVIDENCE: `LOCATION_REFERENCE.md`) |
| JSON alias | `boiler room` |
| Demo | T5 — menü adı "NMU M51 T5 - BOILER ROOM", dosya `stories/nmu_m51_t5_boiler_room.json`, kadro: Mankind, Raven |
| Maksimum doğrulanmış karakter | **2 (T5: Mankind, Raven)** — IN-GAME VERIFIED (fiziksel etkileşim dahil). |
| Doğrulama durumu | **IN-GAME VERIFIED / APPROVED (2026-12-20, T5 R1):** T5'in konumları (76, 77), genel kayan çekim (120→118), diyalog çekimleri, kontrollü yaklaşma, Stunner (MOVE 4318/4319), düşen karakterin yerde kalması, ANIM 2171, sabit kapanış ve R1 sesi (uğultu 128). Kullanılmayan öğeler (aşağıdaki tablolarda VERIFIED olarak işaretlenmeyenler) kapsam dışıdır. |

**Koordinat sistemi.** Mark uzayı. Oda küçük: mark'lar x = −150…−50, z = −75…+35 aralığında. Yön 0° = +z, 90° = +x.

**Zemin yüksekliği.** y = 0 (EVIDENCE: 4 mark). Borular/basamaklar bilinmiyor.

**Native mark'lar** (EVIDENCE; mark uzayı, birim = oyun birimi, 30 kare ≈ 1 sn, yürüyüş 4 birim/kare):

| `at` | mark | x | y | z | yön° (0=+z, 90=+x) | Not |
|---|---|---|---|---|---|---|
| 1 | 77 | -50 | 0 | -10 | 225 |  |
| 2 | 79 | -150 | 0 | -75 | 225 |  |
| 3 | 76 | -150 | 0 | -75 | 45 |  |
| 4 | 78 | -120 | 0 | 35 | 180 |  |

**Kapılar ve çıkışlar.** Kapı mark'ı ve native giriş/çıkış **yok**.

**Güvenli karakter konumları.** Native: **77** (−50, −10) yön 225°, **76** (−150, −75) yön 45°, **79** (−150, −75) yön 225° (76 ile aynı nokta), **78** (−120, 35) yön 180°. T5: Raven = spot 1 (77), Mankind = spot 3 (76); 77–76 aralığı 119 birim (R14 uyumlu: MOVE ve ≥ 100). Mankind'in `walk mark 78`'i (−121, 11) yön 106° (Raven'dan 73.5).

**Güvenli yürüyüş yolları.** Mankind 76 → (−121, 11): doğrultu 78 mark'ının hattına yakın (ÇIKARIM). Raven yerinde TURN.

**Kamera preset'leri.** Oyunun kendi çekim gözleri (mark uzayında; CAM komutuna `−x` ile yazılır). BELGE = `SNAPSHOT_1_FINDINGS` adlandırdığı çekim; ÇIKARIM = numarası çekim tablosunda var, kullanımı adlandırılmamış:

| çekim | düzey | tür | göz (mark uzayı x,y,z) | yatay bakış° | dikey° | oyunun kullanımı |
|---|---|---|---|---|---|---|
| 118 | BELGE/EVIDENCE | kayan | (0, 172, -320) → (262, 177, -102) (182 kare) | 338 → 283 | -6 | close m79, pair m77+m79, two |
| 119 | BELGE/EVIDENCE | kesme | (-334, 75, -8) | 92 | +13 | close m77 |
| 120 | BELGE/EVIDENCE | kesme | (127, 103, -409) | 330 | +0 | one, wide |

**Desteklenen animasyonlar.** Konuşma `talk` (native, `say` ile), `stand`, `walk` (eklenti/native), `turn`; `ANIM` dosya animasyonları mekândan bağımsız (STATİK). Backstage'de özel olarak görülen animasyon yok; bu mekânda kullanılanlar demoda: `stand`, `talk`, `walk`, `TURN`; MOVE 4318/4319 (Stunner, M4R2'de onaylı), ANIM 2171 (kalkış/toparlanma, M4R2'de onaylı).

**Fiziksel etkileşim alanları.** **Tek fiziksel test alanı:** T5 (Stunner 4318/4319, Raven yerde, Mankind 2171). Düşüş yönü Raven'ın yönüne göre (T5'te +x, yaw 106°) — kazan/boru yerleşimi bilinmiyor, düşen karakter dekorun içine girebilir. Sabit kamera 120 (127, 103, −409) Raven'ın son yerini kadrajda tutmayabilir (yaklaşık hesap).

**Ses seçenekleri** (güncel ayarlar ve ölçümler: §12). Ortam sesi yok. Müzik/CROWD kullanılmadı (T5 sessiz). Boiler için uygun ses önerisi OYUN TESTİ GEREKİR.

**Bilinen sınırlamalar.**

- Oda küçük: iki karakter + fiziksel etkileşim ve kamera dar bir alanda; duvar arkasına geçme riski en yüksek mekân.
- Stunner kök hareketi (root motion) bu odada bilinmiyor.
- Mankind'in yürüyüş sonu (−121, 11) native mark 78 (−120, 35)'in 24 birim yakınında: ÇIKARIM.


## 9. JSON örnekleri

Aşağıdaki parçalar demolardan alınmıştır (`tools/gen_m51.py` üretir; elle yazmayın — komut blokları `tools/check.py` ile denetlenir). **Hiçbiri oyunda görülmedi.** Değer kodlaması: `7C00dddd` = +dddd, `7D00dddd` = −dddd (4 ondalık hane); CAM `7E000200` + göz x,y,z + bakış x,y,z (6 değer; referans §2). Aşağıdaki CAM değerlerindeki x, mark uzayının tersidir (K0).

**1) Mekân + mark'ta durma + sabit çekim kesmesi (T5 başı; Mankind spot 3, Raven spot 1):**

```json
{"place": "boiler room"},
{"who": "man", "do": "stand", "at": 3},  {"raw": "7E000100"}, {"raw": "7D000150"}, {"raw": "7C000000"}, {"raw": "7D000075"}, {"raw": "7C000045"},
{"who": "rav", "do": "stand", "at": 1},  {"raw": "7E000100"}, {"raw": "7D000050"}, {"raw": "7C000000"}, {"raw": "7D000010"}, {"raw": "7C000225"},
{"camera": "wide", "on": ["man", "rav"]}, {"raw": "7E000200"}, {"raw": "7C000127"}, {"raw": "7C000103"}, {"raw": "7D000409"}, {"raw": "7D000100"}, {"raw": "7C000164"}, {"raw": "7D000042"}
```

**2) Konuşana özel çekim + konuşma (T1; her `say` `"camera": false`):**

```json
{"camera": "close", "on": ["hhh"]}, {"raw": "7E000200"}, {"raw": "7D000118"}, {"raw": "7C000150"}, {"raw": "7C000137"}, {"raw": "7C000000"}, {"raw": "7C000164"}, {"raw": "7D000050"},
{"who": "hhh", "say": "Mr. McMahon. You wanted to see me?", "camera": false}
```

**3) Eklenti yürüyüşü: mark m → hedef, sonra duruş (T1; Vince 59'dan (0, 60)'a, yön 180°):**

```json
{"who": "vin", "do": "walk", "mark": 59, "wait": true},
{"raw": "7E000401"}, {"raw": "7C000000"}, {"raw": "7C000000"}, {"raw": "7C000060"}, {"raw": "7C000180"},
{"who": "vin", "do": "stand"}
```

(Eklenti bloğu `walk` adımından sonra gelir: hedef x, y, z, son yön; derleyici kuralı referans §2.1.)

**4) Native kapı girişi (T1; mark'sız `walk` oyunun kapı yürüyüşü + kapı kamerası 77/83; yalnız hall ve parking lot):**

```json
{"who": "hhh", "do": "walk", "wait": true}, {"who": "hhh", "do": "stand"}
```

**5) Kalıcı kapanış (T1; kadroda ikisi de, sabit CAM, 120 kare, sonrasında kamera adımı yok):**

```json
{"camera": "close", "on": ["vin"]}, {"raw": "7E000200"}, {"raw": "7D000118"}, {"raw": "7C000120"}, {"raw": "7D000113"}, {"raw": "7C000000"}, {"raw": "7C000164"}, {"raw": "7C000060"}, {"raw": "5B780000"}
```

(`5B780000` = 0x78 = 120 kare sessiz duraklama.)

**6) Fiziksel etkileşim (T5; MOVE Stunner, ANIM kalkış; alıcı bir daha adlandırılmaz — R34/R45):**

```json
{"raw": "7E000D00"}, {"raw": "7C000000"}, {"raw": "7C000001"}, {"raw": "7C004318"}, {"raw": "7C004319"}, {"raw": "7C000001"},
{"raw": "5B000000"}, {"raw": "7E000C00"}, {"raw": "7C000000"}, {"raw": "7C002171"}, {"raw": "7D000001"}, {"raw": "7D000001"}, {"raw": "5B8C0000"}
```

Tam dosyalar: `nmu-lab/directing/stories/nmu_m51_t1_hallway.json` … `t5_boiler_room.json`.

## 10. Doğrulama özeti

| Mekân | Demo | Statik denetim (`check.py`) | Oyun içi |
|---|---|---|---|
| Hallway | T1 | geçti | **IN-GAME VERIFIED / APPROVED** (M5.1 R1, 2026-12-20) |
| Locker Room | T2 | geçti | **IN-GAME VERIFIED / APPROVED** (dört karakter) |
| Bar | T3 | geçti | **IN-GAME VERIFIED / APPROVED** |
| Parking Lot | T4 | geçti | **IN-GAME VERIFIED / APPROVED** |
| Boiler Room | T5 | geçti | **IN-GAME VERIFIED / APPROVED** (Stunner dahil) |
| Beş karakterli backstage (T6) | yok | — | **DOĞRULANMADI** (başlanmadı) |
| 6–8 karakter | yok | — | **DOĞRULANMADI** (hedef değil) |

M5.1 **R1 paketi** (beş JSON, eklenti 0.7.0) NMU tarafından oyunda onaylandı: görsel prodüksiyon ve R1 ses düzenlemesi. Onay yalnız o JSON'ların kullandıklarını kapsar;
JSON'lara ve eklentiye bu onaydan sonra dokunulmadı.

**Kapsam dışı kalanlar (VERIFIED değil, önceki etiketleriyle):** demolarda kullanılmayan mark'lar ve çekim numaraları; ORBIT; hall kapı 2 (57→58) ve native kapı çıkışı; parking lot kapı 1–2 native girişi (T4 mark'lı yürüyüş kullandı) ve 72→73 hattı;
locker room ve bar'ın kullanılmayan yürüyüş hatları; backstage'de başka fiziksel hareketler (yalnız Stunner çifti onaylı); `MIX` ile başka ses düzeyleri.

## 11. Açık sorular (R1 sonrası)

T1–T5 R1 testinde NMU belirgin sorun bildirmedi; R0'daki görsel sorular (zemin, çakışma, kamera, kapanış, yeni sesler) onayla kapandı. Kalanlar yeni geliştirme gerektirir ve kapsam dışıdır:
1. Mekâna özel ambiyans (makine, rüzgâr, araç, bar) ve darbe/yürüyüş/düşme sesleri mevcut komutlarla yapılamıyor: **`SOUND` komutu önerisi** (§12.4).
2. Beş karakter backstage'de (T6): hangi mekânda, hangi yerleşimle? Doğrulanmadı.
3. Kullanılmayan kapılar, ORBIT ve başka fiziksel hareketler backstage'de denenmedi.

## 12. Mekân bazlı ses prodüksiyon standartları (M5.1 R1)

Ayrıntılı analiz: `M51_R1_AUDIO_REPORT.md`. Doğrulama sınıfları bu bölümde ayrı tutulur:
**IN-GAME VERIFIED** (NMU oynadı ve onayladı: M5.1 R1, 2026-12-20), **VİDEODAN ÖLÇÜLDÜ** (R0 ekran kaydı, dBFS), **KAYNAK** (kod), **TAHMİN** (hesap). R1 ayarları onaylandı; dBFS değerleri R1 kaydından **ölçülmedi** (tahmin olarak kalır).

### 12.1 Ortak bulgular

| Bulgu | Sınıf |
|---|---|
| Sahne kendiliğinden hiçbir ses başlatmaz: T2, T4, T5 kayıtlarında 38–48 sn **dijital sessizlik** | VİDEODAN ÖLÇÜLDÜ (R0 kayıtları) |
| `CROWD 0` backstage'de uğultu döngüsünü başlatır (bar: sabit, 500–2000 Hz ağırlıklı) | VİDEODAN ÖLÇÜLDÜ |
| Düzey 14 → −63 dBFS (duyulmaz, kullanıcı: "çok sessiz"). Düzey doğrusal; 128 ≈ −44 dBFS | −63: VİDEODAN ÖLÇÜLDÜ · diğer düzeyler: dBFS KAYNAK + TAHMİN; R1 ayarları IN-GAME VERIFIED (kulakla onaylandı) |
| Döngü her mekânda aynı örnek; tavan 128. Mekâna özel ortam (makine, rüzgâr, araç) sesi yok | KAYNAK + VİDEODAN ÖLÇÜLDÜ |
| Stunner/düşüş/yürüme sesleri sahnede çalmıyor (T5 sessiz) | VİDEODAN ÖLÇÜLDÜ |
| Oyunun kendi ambiyans düzeyi: alan < 20 → 128, = 20 → 112, > 20 → 80 | KAYNAK |
| Backstage şarkısı (`music on`): ≈ −18 dBFS, bas ağırlıklı, `music off` ≈ 2 sn'de kısar | VİDEODAN ÖLÇÜLDÜ (T1) |
| Tepki 73/74 alçak mırıltı olarak T1/T3'te (düzey 26–36) kullanıldı | IN-GAME VERIFIED (kabul edildi; türün kendisi ayrıca sınıflandırılmadı) |

Ses standartları (B12–B17): **B12** `{"wait"}` yok. **B13** yüksek seyirci tepkileri (71, 79, 81, 85–87, 82…) backstage'de kullanılmaz. **B14** ortam her sahnede ilk adımlarda `CROWD 0 <düzey> 0` ile başlar (dijital sessizlik olmaz). **B15** tepki 73/74 yalnız düzey ≤ 36 ve sahne başına ≤ 2 kez. **B16** `MIX` ile şarkı ≤ 28/128. **B17** kapanışta düzey değiştirilmez (sahne sonunda oyun düzeyi geri verir; sıçrama riski).

### 12.2 Mekân tablosu (R1 ayarları: IN-GAME VERIFIED / APPROVED, 2026-12-20)

| Mekân | Kullanılabilir sesler | Önerilen düzey (tahmini dBFS) | Başlatma / sonlandırma | Fiziksel etkileşim sesi | Sınırlama | Durum |
|---|---|---|---|---|---|---|
| Hallway | uğultu, şarkı 7, tepki 73/74 | uğultu 128 (≈ −44), şarkı MIX 28 (≈ −31), tepki 30–36 | `CROWD 0 128 0`; `{"music":"on"}` + `MIX 28 −1`; `{"music":"off"}` (2 sn kısılma); uğultuyu sahne sonu kapatır | yok | gerçek "uzak arena" örneği yok; kapı/adım sesi yok | IN-GAME VERIFIED (R1) |
| Locker Room | uğultu, şarkı 7 | uğultu 100 (≈ −46), şarkı MIX 10 (≈ −40) | `CROWD 0 100 0`; `music on` + `MIX 10 −1`; kapanışta `music off` | yok | R0'da tamamen sessizdi; şarkı bu kadar kısıkken nasıl duyulur bilinmiyor | IN-GAME VERIFIED (R1) |
| Bar | uğultu, tepki 74 | uğultu 112 (≈ −45), tepki 30 | `CROWD 0 112 0`; `CROWD 74 30 <gecikme>` | yok | jukebox/bar sesi yok; tepki türü doğrulanmadı | IN-GAME VERIFIED (R1; R0 düzey 14 duyulmadı) |
| Parking Lot | uğultu | uğultu 96 (≈ −46) | `CROWD 0 96 0` | yok | rüzgâr/araç yok; "uzak arena" olarak kalır | IN-GAME VERIFIED (R1) |
| Boiler Room | uğultu | uğultu 128 (≈ −44) | `CROWD 0 128 0` | **Stunner sessiz kalır** (mevcut sınırlama; Stunner görsel olarak onaylı; `SOUND` önerisi §12.4) | mekanik ambiyans yok; uğultu makine sesi değil | IN-GAME VERIFIED (R1) |

### 12.3 JSON örnekleri (R1; hiçbiri oyunda duyulmadı)

Ortam başlatma (sahnenin başında, `place`'ten sonra; 7E000A00 = CROWD: tepki 0 = uğultu döngüsü, düzey 128, gecikme 0):

```json
{"place": "boiler room"},
{"raw": "5B000000"}, {"raw": "7E000A00"}, {"raw": "7C000000"}, {"raw": "7C000128"}, {"raw": "7C000000"}
```

Alçak mırıltı (tepki 74, düzey 36, hemen; **tür doğrulanmadı**):

```json
{"raw": "5B000000"}, {"raw": "7E000A00"}, {"raw": "7C000074"}, {"raw": "7C000036"}, {"raw": "7C000000"}
```

Kısık backstage şarkısı (`music on`, sonra MIX: şarkı 10, uğultuya dokunma −1):

```json
{"music": "on"},
{"raw": "5B000000"}, {"raw": "7E000B00"}, {"raw": "7C000010"}, {"raw": "7D000001"}
```

### 12.4 Kayıtlı sonraki geliştirme: `SOUND` komutu (önerildi, ONAYLANMADI, başlanmadı)

Mevcut sınırlamalar korunur: mekâna özel ambiyans (makine/rüzgâr/araç/bar) ve darbe/yürüyüş/düşme sesleri yok; uğultu döngüsü tavanı 128 (≈ −44 dBFS tahmini) ve her mekânda aynı örnek.
Öneri (ayrıntı `M51_R1_AUDIO_REPORT.md` §5): `SOUND` komutu (eklenti değişikliği, aday sürüm 0.8.0) oyunun kendi ses tablosundan seçilen bir sesi başlatır. Önkoşul: ses kimliği kataloğu testi
(her kimlik tek tek; M4 seyirci testi gibi). Riskler: yanlış kimlik/bozulma, sahne sonunda sesin durdurulması (sızma), 0.7.0 onaylı davranışlarının korunması. **NMU onayı ve yeni milestone talimatı gelmeden başlanmaz.**

Doğrulama özeti (ses): R0 kayıtları ölçüldü; R1 ayarları NMU tarafından oyunda dinlenip onaylandı (dBFS ölçülmedi). `SOUND` ve mekâna özel sesler doğrulanmış değildir (yok).
