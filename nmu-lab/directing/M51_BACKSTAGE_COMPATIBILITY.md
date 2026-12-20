# M5.1 — Native Backstage Production: uyumluluk analizi (statik; oyunda doğrulanmadı)

Durum (2026-12-20): **M5.1 IN-GAME VERIFIED / APPROVED** (R1 paketi). Bu belge statik uyumluluk analizidir; onaylanan kapsam ve doğrulama durumu: `NMU_BACKSTAGE_LOCATION_LIBRARY.md` v1.0. Bu belge yalnız repodaki kaynak koddan, derleyicilerden ve onaylı belgelerden
çıkarılanları içerir. **Hiçbir satırı oyunda görülmedi.** Etiketler: KAYNAK (kod okundu), BELGE (repodaki belge),
STATİK (hesap/simülasyon), OYUN TESTİ GEREKİR, BİLİNMİYOR. "VERIFIED" yalnız NMU oyunda onaylayınca yazılır.

## 1. Veri durumu (2. aşama: boşluk kapandı)

Snapshot 1 çıktıları (`marks.csv`, `camera_moves.csv`, `camera_paths.csv`) kullanıcı tarafından 2026-12-19'da yeniden
yüklendi (aynı paket, `1 - Take a snapshot.bat`; yeni araç yazılmadı). Dosyalar bu depoya **yeniden dağıtılmadı**; yalnız beş
backstage mekânının 42 mark'ı (x, y, z, yön) ve 44 çekim gözü `data/backstage_geometry.json` dosyasına alındı. Bu veriler
oyunun belleğinden okunmuş sayılardır (EVIDENCE) — **oyunda görsel olarak doğrulanmış değildir**.

Kanıt düzeyleri: **EVIDENCE** (mark'lar, kapı hatları, belgelenmiş çekim gözleri), **ÇIKARIM** (iki mark arası düz hat,
mark hattının ≤ 35 birim uzantısı, numarası belgelerde adlandırılmamış çekimler), **DOĞRULANMAMIŞ** (veri yok: ör. T1'de
Vince'in başlangıç zemini (0, 0, 170)). Duvar, dekor ve zemin sınırı hiçbir veri kaynağında yok: bunlar yalnız oyunda
görülerek çözülür.

Üretim sonucu: beş demo (`tools/gen_m51.py`), kütüphane (`NMU_BACKSTAGE_LOCATION_LIBRARY.md`), `check.py` içinde backstage
denetimleri (kamera gözü = native göz/hat, konum notları). Ayrıntı: §5.

## 2. Komut uyumluluğu (statik)

Eklenti (0.7.0) hiçbir mekâna bağlı değil: mark tablosuna (0x801259AC), yürüyüş hedeflerine (0x8015C890) ve menü
kamerasına yazar; yalnız sahne dizisi (`FE_SEQ` 0x29–0x2E) ve sahne kareleri koşuludur (`nmu_directing.c`:
`nmu_on_scene_stage`, `nmu_on_overlay_frame`). Hiçbir yerde "ring", "stage" ya da mekân numarası denetimi yok (KAYNAK, grep).
Yani komutlar backstage'de **çalışır**; bilinmeyen şey **nasıl göründükleri** (duvar, dekor, zemin yüksekliği, ışık).

| Özellik | Backstage'de mekanizma | Backstage'e özgü risk | Durum |
|---|---|---|---|
| POS, FACE | Aynı mark tablosu yazımı | Koordinatlar mekâna ait olmalı (ring değerleri uygulanmaz); duvar/dekor içine konabilir | STATİK uyumlu; görünüm OYUN TESTİ GEREKİR |
| CAM | Menü kamerası, x aynalı, 33° | Duvarın arkasına geçme riski: set geometrisi repoda yok. Güvenli bölge, mekânın **kendi çekimlerinin** göz noktalarından çıkarılacak | Koordinat geldi (EVIDENCE): özel CAM yalnız native göz/hat bölgesinde (B3) |
| GLIDE, ORBIT | Aynı | ORBIT yarıçapı duvara çarpabilir; kapalı mekânlarda kullanma | OYUN TESTİ GEREKİR |
| FOLLOW (kip 0/1) | Aynı | Kip 1 mekân koordinatı gerektirmez ama göz ofseti duvara girebilir | OYUN TESTİ GEREKİR |
| WALK, XWALK, TURN | 4 / 12 birim/kare; oyunun kendi yürüme animasyonu | Çarpışma yok; yükseklik değişmez (R15): backstage zemin y değeri mark'lardan okunmalı | Koordinat geldi (EVIDENCE); görünüm OYUN TESTİ GEREKİR |
| Native kapı girişi | `walk` + `door`: mark m → m+1, oyunun kapı çekimi (hall 55→56 çekim 77, 57→58 çekim 83; otopark 70→71 112, 72→73 114, 74→75 113) | Yalnız hall (2) ve otopark (3) | KAYNAK (derleyici); oyunda denenmedi (bu projede) |
| Native kapı çıkışı | Yalnız otopark kapı 3 (74→75) "dışarı yürür" (BELGE) | Hall'da yok: WALK ile kapı mark'ına yürü, kamera kesmesiyle bitir | BELGE; OYUN TESTİ GEREKİR |
| ANIM, MOVE | Animasyon dosyaları mekândan bağımsız | MOVE için 74 birim aralıklı açık zemin (R36) | STATİK uyumlu |
| MUSIC, CROWD, MIX | Oyunun ses sistemi | Tepki 69–88 ring/stage'de ölçüldü; backstage'de çalıp çalmadığı bilinmiyor | OYUN TESTİ GEREKİR |
| BELT | Aynı | — | STATİK uyumlu |
| EXTRA / XWALK (5. güreşçi) | Model slotu 4 | Yalnız ring/stage'de oyunda doğrulandı; backstage ışık/poz yolu denenmedi | T6'ya ertelendi |
| Native entrance (`entrance`) | Yalnız `place stage` | Backstage'de **yok** (KAYNAK, §2.3 referans) | Kapsam dışı |
| Native diyalog (`say`) | Derleyici backstage'de `talk` (4) animasyonu ve mark'a göre yakın çekim seçer | Native çekimler oyunun kendi çekimleri | KAYNAK |
| Nesneler | Yalnız mikrofon (ANIM 3, 6, 7, 27) ve içecek (13, "drink") | Oturma/sandalye yok; ANIM 43–60 (alçak pozlar) hiç görülmedi | `drink` OYUN TESTİ GEREKİR |

## 3. Mekân başına yerel (native) kaynaklar — koordinatsız kullanılabilir

Yerel mark'lar (`at` sırası), oyunun yakın/iki kişilik çekimleri ve çekimin türü (SNAPSHOT_1 §4: yalnız aşağıdakiler
kayan çekim, diğerleri kesme).

| Mekân | Place / Stage | Spot'lar (`at` 1…) | Kapı mark'ları | Yerel çekimler (mark → çekim) | Kayan çekimler |
|---|---|---|---|---|---|
| Hallway | 1 / 20 | 59, 60, 62, 64, 65, 63 | 55→56, 57→58 | 59:79, 60:81, 62:84, 64:107, 65:106; ikili 59+60:78, 64+65:106; varsayılan 82; kapı 77, 83 | 82 (182 kare), 77 ve 83 (272) |
| Locker Room | 2 / 24 | 38, 39, 40, 44, 45, 46, 47, 48 | — | 38:89, 39:93, 44:94; ikili 38+39:87, 45+47:96; 1 kişi 94, 2 kişi 86, 3+ 94 | (belgelenmiş çekimlerde yok) |
| Boiler Room | 3 / 23 | 77, 79, 76, 78 | — | 77:119, 79:118; ikili 77+79:118; 1 kişi ve geniş 120 | 118 (182 kare) |
| Pool Hall / Bar | 4 / 21 | 51, 52, 49, 50, 53, 54 | — | 51:99, 52:101, 50:97, 53:103; ikili 51+52:101; geniş 98 | 97 (182 kare) |
| Parking Lot | 5 / 22 | 66, 67, 69, 68, 70, 72 | 70→71, 72→73, 74→75 | 66:111, 67:109, 70:115; ikili 66+67:117, 67+71:117; varsayılan/geniş 108; kapı 112, 114, 113 | 112 (152), 113 (52), 114 ve 115 (182) |

Kaynaklar: `mod/gen/storyc.py` (SPOTS, DOORS, DOORCAM, CLOSE, PAIR, SHOT1–3), `CAMERA_REFERENCE.md` §3,
`SNAPSHOT_1_FINDINGS.md` §4, §6. Hepsi BELGE/SNAPSHOT 1; bu çekimlerin **nasıl göründüğü** NMU'nun oyunda
göreceği şeydir.

Ses: backstage sahnesi kendiliğinden hiçbir ortam sesi başlatmaz (seyirci uğultusu 0x57'yi yalnız maç, giriş ve maç
sonu başlatır: referans §2.4). Seçenekler: (a) sessizlik + yalnız konuşma; (b) oyunun kulis müziği `{"music": "on"}`
(efekt 7, BELGE; sesi bu projede denenmedi); (c) `CROWD 0 <çok düşük düzey>` ile uzaktaki arenayı andıran kısık uğultu
(mekanizma onaylı, **backstage'deki sesi bilinmiyor**). `{"wait": n}` her mekânda tepki 79'u (yuhalama) çalar:
**backstage'de de yasak** (R28).

## 4. Demo tasarım ilkeleri (M5.1; uygulandı)

1. Her demo bağımsız bir JSON; menü adları "NMU M51 T1 - HALLWAY" … "T5 - BOILER ROOM". Biri bozulursa diğerleri etkilenmez.
2. Önce yerel mark/çekim; özel POS/WALK/CAM yalnız mekânın kendi mark'larına ve çekim gözlerine dayanır (kütüphane B2/B3).
3. Kapanış: mekâna özgü tek sabit CAM (native göz), 120 kare sessiz duraklama (K1–K3, R58). Ring kapanışı kopyalanmadı.
4. Güreşçi sayısı ≤ 4 (T6 ertelendi). Rol başına tek Superstar (R57). Maça `script` yok (R10).
5. Fiziksel saldırı (T5): yalnız M4R2'de onaylı Stunner çifti (MOVE 4318/4319, bitiş 1) ve ANIM 2171; alıcı bir daha adlandırılmaz (R45).

## 5. Statik denetim sonucu (oyun testi DEĞİL)

`python3 nmu-lab/directing/tools/check.py`: **293 OK, 0 FAIL.** Beş demo için: iki derleyici (`storyc.py` ve oyunun
`arcade_stories.cpp`) aynı baytları üretir; bloklar tam; sahne `wait` yok; eklenti modeli = C host testi (iki güreşçi sırası);
yürüyüşler/dönüşler hedefte biter; karakterler ≥ 100 birim; kafalar balon çizgisinin altında; kapanış standardı (K1–K7);
backstage kamera bölgesi (her sabit göz native göz ≤ 2, ≤ 45 yakın veya hat üzerinde); M4R2, DX, M4.6 ve aşamalı demolar
değişmedi; 93 mevcut hikâyede eklenti hiçbir şeyi değiştirmiyor; CROWD testi. Yumuşak notlar (rapor): T1'de Vince başlangıcı
**DOĞRULANMAMIŞ** (0, 170); T1 çıkış noktası (−75, −450) oyunun kapı 2 hattında.

Bilinmeyenler (oyun testiyle): duvar/dekor çakışması, kameranın dekor arkasına geçmesi, native kapı kamerasının aktöre yakınlığı,
`CROWD 0` ve `{"music":"on"}` backstage sesi, `drink` animasyonu, Stunner düşüş alanı (T5), FOLLOW ofseti (T4).
