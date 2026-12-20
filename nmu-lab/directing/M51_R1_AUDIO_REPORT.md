# M5.1 R1 — Backstage ses analizi ve revizyonu

Tarih: 2026-12-19 · Eklenti 0.7.0 (değişmedi, yeni ZIP yok) · Yalnız JSON/üretici değişti · **R1 oyunda test edildi ve NMU tarafından onaylandı (2026-12-20); dBFS değerleri R1 kaydından ölçülmedi (tahmin).** §5 öneri kayıtlıdır, onaylanmadı.

Etiketler: **KAYIT** = NMU'nun beş ekran kaydından ölçüldü (T1–T5.mp4, 48 kHz AAC; ölçüm dBFS RMS). **KAYNAK** = oyun kodu okundu
(`lifted.cpp`). **TAHMİN** = KAYIT + KAYNAK'tan hesap, oyunda doğrulanmadı. **DENENMEDİ** = R1'de yeni, kimse duymadı.

## 1. Beş kaydın kısa değerlendirmesi

| Demo | Görsel (kare örneklemesi) | Ses (KAYIT) |
|---|---|---|
| T1 Hallway | Koridor, kapı girişi, diyalog, iki kişilik çekim, kapanış temiz; değişiklik yok | Backstage şarkısı (`{"music":"on"}`) 5–54 sn boyunca sürekli, ≈ −18 dBFS (enerjinin %77'si 250 Hz altı); şarkı ≈ 2 sn'de kısıldı, ardından **3,5 sn dijital sessizlik** (kapanış). Yürüyüş, kapı, konuşma sesi yok |
| T2 Locker Room | Dört kişi, grup çekimi, kapanış temiz; değişiklik yok | **48 sn boyunca dijital sessizlik** (4,0–52,0 sn): müzik ve ortam sesi yoktu |
| T3 Bar | Bar, dekor, jukebox, dart; çakışma yok | `CROWD 0` düzey 14: sahne boyunca **sabit −63 dBFS** (±1 dB), 6,3 sn'den sahne sonuna. Spektrum 500–2000 Hz ağırlıklı (%85) kalabalık uğultusu. Duyulmaz |
| T4 Parking Lot | Otopark, FOLLOW, diyalog; çakışma yok | **38 sn dijital sessizlik** (8,3–46,6 sn) |
| T5 Boiler Room | Kazan, kafes, borular; Raven yerde kalıyor, kapanış temiz | **41 sn dijital sessizlik** (5,0–46,0 sn); **Stunner ve düşüş tamamen sessiz** (darbe sesi yok) |

Görsel kurguya dokunulmadı (kullanıcı: belirgin sorun yok; kareler de bunu doğruladı).

## 2. `CROWD 0` neden duyulmadı — üç sorunun ayrılması

| Soru | Cevap | Kanıt |
|---|---|---|
| **Başlatma** çalıştı mı? | **Evet, backstage'de çalışıyor.** T3'te uğultu 6,3 sn'den sahne sonuna sabit çaldı | KAYIT (−63 dBFS sabit, 500–2000 Hz) |
| **Düzey** neden düşük? | Düzey 14/128 seçilmişti. Oyunun kanal sesi **doğrusal** çarpılır (`apply_channel_volume_and_pan`: düzey × zarf × hız × ses, ≫ 13, üst sınır 0x7FFF). 14'te −63 dBFS ise 128'de ≈ **−44 dBFS** (TAHMİN). Oyunun kendi backstage düzeyi 80 (alan > 20) ya da 112 (alan = 20) ≈ −48 / −45 dBFS | KAYIT + KAYNAK (`keep_ambient_sound_playing`: <20 → 128, 20 → 112, >20 → 80) |
| **Backstage uyumluluğu**? | Engel yok: mekân denetimi yok, döngü backstage'de aynı çalıyor | KAYIT + KAYNAK |

Sonuç: sorun mekanizma değil, **düzeydi**. Ama kalıcı bir sınır var: uğultu döngüsü oyunda zaten çok kısık bir yatak (ringde bile en çok ≈ −44 dBFS;
onaylı R49 standardı 50–70 ≈ −51…−49 dBFS: duyulan seyirci tepkileri 69–88'den gelir). **Döngü en fazla 128'e çıkar**
(`crowd()` ve MIX 128 üstünü reddeder); daha yüksek ortam sesi için ikinci bir kaynak gerekir.

## 3. Elde olan ses kaynakları ve sınırları

| Kaynak | Backstage için | Not |
|---|---|---|
| Seyirci uğultusu (ses 0x57, `CROWD 0`, `MIX` ikinci değer) | **Kullanılabilir** (KAYIT) | Tek ambiyans döngüsü; her mekânda aynı örnek, farkı yalnız düzey yaratır. Tavan ≈ −44 dBFS |
| Seyirci tepkileri 69–88 | Yalnız alçak, tek seferlik "mırıltı" adayları: **73, 74** (§2.6: koyu, yumuşak, ≈ 3,6 sn; RMS −23,9 / −22,7 dBFS oyunun düzeyinde). Türleri **kulakla doğrulanmadı** | Yüksek tepkiler (71, 79, 81, 85–87…) ve `{"wait"}` (79) yok |
| Backstage şarkısı (`{"music":"on"}`, şarkı 7) | KAYIT: çalıyor, ≈ −18 dBFS, bas ağırlıklı | MIX ilk değeriyle (1–256, 128 normal) kısılabilir |
| Mekâna özel ortam sesi (makine, rüzgâr, araç, ziyafet) | **Yok** | Elde bilinen böyle bir ses kimliği yok. Aranması yeni bir komut ve ses kimliği taraması gerektirir (§5) |
| Yürüme/darbe/düşme sesleri | **Sahnede yok** (T5: Stunner sessiz) | Ses, animasyonun kare olaylarından gelir (`play_wrestler_sound`); sahnenin ANIM/MOVE'u bunu çalmıyor (KAYIT: T5 sessiz; neden KAYNAK çıkarımı). Yeni komut gerekir (§5) |

## 4. Yapılan değişiklikler (R1; yalnız JSON, görsel kurgu aynı)

Düzeyler doğrusal tahminle (14 → −63 dBFS; her ikiye katlama +6 dB). Hepsi **DENENMEDİ**; tahmin R1 kaydıyla ölçülecek.

| Demo | Ortam | Tahmini düzey | Eklenen |
|---|---|---|---|
| T1 Hallway | Uğultu 128 (uzak arena) + backstage şarkısı 128 → **28** (−13 dB) | uğultu ≈ −44; şarkı ≈ −31 | Kapı açılırken tepki 74 düzey 36, "Make it a good show" öncesi tepki 73 düzey 30 (hafif mırıltı; **tür doğrulanmadı**). Şarkı eskisi gibi çıkıştan önce kısılır |
| T2 Locker Room | Uğultu 100 + şarkı 7 çok kısık (MIX 10/128) | uğultu ≈ −46; şarkı ≈ −40 | Şarkı kapanışta kısılır. (T2 R0'da 48 sn sessizdi) |
| T3 Bar | Uğultu 14 → **112** | ≈ −45 | Genel çekim altında tepki 74 düzey 30 (tek) |
| T4 Parking Lot | Uğultu 96 | ≈ −46 | Yok |
| T5 Boiler Room | Uğultu 128 (tavan) | ≈ −44 | Yok; **Stunner sessiz kalır** |

Kuralların korunması: `{"wait"}` yok; yüksek tepki yok; ring ses standardı (R49–R52, M4.5/M4.6 demoları) değişmedi (`check.py` 293 OK); her demonun bütün CROWD/MIX
çağrıları iki ayrı modelle denetleniyor. Kapanışlar aynı (sabit CAM, 120 kare). Kapanışta düzey **kademeli azaltılmadı**: sahne sonunda oyun
döngüyü kendi düzeyine geri verir (`sound_reset`; modelde 128), kademe indirmek bitişte yukarı sıçrama yaratabilirdi. Sahne sonrası davranış ölçülmedi.

### Mekân bazlı sınırlar (dürüst özet)
- **Hallway:** hedef "uzak arena uğultusu" için en yakın seçenek uğultu + iki alçak mırıltı. Gerçek "uzaktan gelen arena" örneği yok.
- **Locker Room:** "hafif backstage ortamı" = çok kısık backstage şarkısı + uğultu. Başka kaynak yok.
- **Bar:** "doğal ortam uğultusu" = uğultu (kalabalık gürültüsü barda doğal durur) + tek mırıltı. Bardaki jukebox için ses yok.
- **Parking Lot:** "hafif çevresel ses": rüzgâr/araç sesi **yok**; uğultu kısık bir "uzak arena" olarak kalır (farkı yalnız düzey).
- **Boiler Room:** "karanlık, mekanik ambiyans" **mevcut seslerle yapılamıyor**: uğultu 500–2000 Hz kalabalık gürültüsü, makine sesi değil. En yüksek düzey (128) kullanıldı.

## 5. Mevcut sistemle yapılamayanlar — onay bekleyen öneri (uygulanmadı)

**M5.1 R2 adayı: `SOUND` komutu (eklenti değişikliği, sürüm 0.8.0).**
- *Ne:* `7E001200 <ses kimliği> <düzey> <döngü 0/1>`: oyunun kendi `play_sound` / ses tablosundan seçilen bir sesi başlatır. Yürüyüş adımı, darbe, düşme ve mekânın makine/rüzgâr gibi seslerinin **varsa** kullanılmasını sağlar.
- *Neden gerekli:* Stunner ve yürüyüş seslerini sahnede hiçbir mevcut komut çalmıyor (KAYIT); ortam çeşitliliği tek döngüye bağlı.
- *Bilinmeyen (önce araştırılmalı):* hangi ses kimliklerinin ne duyulduğu bilinmiyor (kimlik kataloğu yok). Önce bir "ses kataloğu" test hikâyesi (M4 seyirci testi gibi, her kimlik tek tek) gerekir; bu da eklenti değişikliğidir (yeni komut) ve oyun içi test turu ister.
- *Risk:* yanlış kimlik gürültü/bozulma verebilir; sahne bitince çalan sesin durdurulması (sızma) ayrıca ele alınmalı; 0.7.0 onaylı davranışları değişmemeli (komut yeni, eski hikâyeler etkilenmez); CI/derleme ve oyun testi gerekir.
- **Bu R1 kapsamında başlatılmadı; sizin onayınızı bekliyor.**

## 6. R1 oyun içi test (özet; ayrıntı `README.md`)
Beş JSON'u yeniden kopyalayın (aynı dosya adları). Her demoyu **ses açıkken** oynayıp kaydedin ve şunları belirtin: uğultu duyuluyor mu (hangi saniyede başladı), düzey nasıl (çok kısık / uygun / yüksek),
tepki 73/74 mırıltı gibi mi (ya da "ooh"/tezahürat gibi mi), T1/T2 şarkı seviyesi, sahne sonunda ses ani mi kesiliyor, **sahneden sonra menüde ya da maçta uğultu sürüyor mu**, T5'te yine sessiz mi.
Beğenmediğiniz bölümde yalnız düzey sayılarını değiştirmek yeterli olacak; kayıtlardan dBFS'yi ben ölçerim.
