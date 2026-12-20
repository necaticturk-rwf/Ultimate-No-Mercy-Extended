# NMU Directing — Story Mode sahne yönetimi teknik referansı

Ultimate No Mercy 0.87.0 + `nmu_directing.nrm` eklentisi (**0.7.0, M4.6 — şampiyonluk giriş etiketi; M4.5 ve M4.6 oyunda onaylandı**) için: komutlar (M1: POS, FACE, CAM; M2:
WALK, TURN, GLIDE, ORBIT, FOLLOW; M3: MUSIC; M3.1: CROWD, MIX; M4: ANIM, MOVE, BELT; M4R2: ANIM'in yeni değerleri ve
BELT'in girişte çalışması; **M4.5: EXTRA, XWALK — beşinci–sekizinci güreşçi, §2.8: beş kişilik statik sahne R2'de oyunda
doğrulandı, R5 dinamik beş kişilik demo ONAYLANDI; 6–8 denenmedi; R1: DIAG; M4.6: BELT'in üçüncü değeri = giriş etiketinde unvan, §2.9**), M4R tarifleri (sessiz duraklama, koridordan ringe giriş, hareket sonrası, köşe), **M4R2 hazır
tarifleri (§2.7)**, seyirci sesi kataloğu (§2.6), giriş ve yayın kuralları,
koordinat sistemi, kamera mesafesi kuralları, konuşma balonu kuralları, konuşmacı/dinleyici animasyon kuralları ve çalışan
JSON örnekleri. **Yeni bir segment bu dosya ve §7'deki örneklerle doğrudan JSON olarak yazılabilir.** Kaynak kod, JSON ve
oyun içi diyaloglar özgün dillerinde bırakıldı.

## 0. Doğrulama durumu

| Konu | Durum |
|---|---|
| Eklentinin yüklenmesi ve kancaların çalışması | **Oyunda doğrulandı** (M1.1 ve M1.2 log'ları: `0 hook(s) left to the live recompiler`) |
| POS ile konum ve yön | **Oyunda doğrulandı** (M1.2 kaydı: dört güreşçi istenen yerde ve yönde, oyunun kendi geniş çekiminde) |
| CAM'in yönü ve ölçeği (ayna x, 33° lens) | **Oyunda doğrulandı** (M1.2 kaydı: çekimler hesaplanan kadraja uydu) |
| Konuşma balonuna göre kadraj kuralı (§5) | Hesap + statik kontrol; M2 demosunda kullanıldı, **M2 oyun testinde sorun bildirilmedi** |
| Konuşmacı/dinleyici kuralları (§6) | KAYNAK (derleyici); M2 demosunda kullanıldı, **M2 oyun testinde sorun bildirilmedi** |
| FACE (yerinde dönüş) | Yalnızca statik. Oyunda henüz görülmedi (M2 demosunda yoktu) |
| M2: WALK, TURN, GLIDE, ORBIT, FOLLOW | **Oyunda doğrulandı** (M2 testi, 2026-12-17, kullanıcı raporu: yürüyüşler, dönüşler, kamera hareketleri ve takip doğal; sorun yok). Ayrıca kaynak + kare kare statik simülasyon |
| M3: MUSIC, yönetilen giriş, promo kesintisi (§2.2, §2.3) | **Oyunda olumlu test edildi** (M3 testi, 2026-12-17, kullanıcı raporu ve sesli kayıt: girişler, promo kesintisi ve sahne geçişleri iyi çalışıyor; müzik başladı, kesmelerde sürdü, kısılarak bitti). Tek düzeltme isteği ses dengesiydi → M3.1. Tema dosyalı güreşçi bu testte yoktu (yalnızca statik) |
| Sahne setinde (`place stage`) POS, WALK, FOLLOW | M3 testinde kullanıldı, **sorun bildirilmedi**. Setin sınırları ölçülmedi (§3.1) |
| M3.1: CROWD, MIX, sessiz bekleme (§2.4) | **Oyunda doğrulandı** (M3.1 testi, 2026-12-17, kullanıcı raporu: "Sonuç gayet başarılı"; Austin'in müziği önce net, seyirci tepkisi sonra). Tepki numaralarının türleri hâlâ bilinmiyor (R30; M4 seyirci testi) |
| M4: ANIM, MOVE, BELT (§2.5) | **Oyunda test edildi, kayıtta çalıştığı görüldü** (M4 testi, 2026-12-18, kayıt analizi). Eklenti yüklendi, hata yok. Kemer Rock'ın omzunda göründü. Stunner'da iki gövde hizalıydı ve iç içe geçmedi; ikisi de son karede kaldı. Austin'in geri verilmesi ve Rock'ın kalkışı (2153) oynadı. Kullanıcının itirazları koreografiyle ilgiliydi (girişler yoktu, Austin uzun süre çömelik kaldı, Rock kalktı) → M4R |
| M4R: sessiz duraklama `5Bnn0000` (R43) | **Oyunda çalıştı** (M4R testi, 2026-12-18, kayıt: 90 karelik duraklama ≈ 3,0 sn sürdü, ses çalmadı) |
| M4R: koridordan ringe giriş (§2.3: oyunun girişi, düz koridor, apron kesmesi, ANIM 2122 ile tırmanma) | **Oyunda çalıştı** (M4R testi, 2026-12-18): Rock'ın girişi, isim etiketi, koridor, apron ve tırmanma oynadı. **2122 ≈ 39 kare** (1,3 sn; iki tırmanışta ölçüldü). Kullanıcının itirazları: tırmanıştan sonra ≈ 1,7 sn donma (JSON: bekleme 90 kare, tırmanış 39 kare) ve sabit kamerada kadraj dışına yürüyüş (JSON); kemer girişte yoktu, ringde belirdi (eklenti: girişin okuduğu kemer baytı boştu) → M4R2 |
| M4R: hareket sonrası (§2.5) | M4R testi, 2026-12-18: Rock Stunner'dan sonra yerde kaldı; **−9 görünür bir kalkış oynatmadı** (Austin Stunner'ın son pozunda, çömelik kaldı); `taunt` üç kez tekrarlandı (sahne animasyonu `wait` boyunca döngüde); **Rock beyaz kapanışta kalktı** (eklentinin tutması yalnız sahne adımı 0x2A'da çalışıyordu) → M4R2 |
| Austin'in yönetilen girişi (`tron` balonuyla isim) | M4R testinde çalıştı; kullanıcı isim balonu yerine oyunun alt isim etiketini istedi → M4R2: oyunun kendi girişi (§2.3) |
| **M4R2 (eklenti 0.5.0):** BELT'in oyunun girişinde görünmesi, beyaz kapanışta pozun korunması, ANIM'de sahne animasyonları (taunt), tekrar sayısı, kendiliğinden geri verme ve zincirleme (§2.5, §2.7) | **Oyunda onaylandı** (M4R2 testi, 2026-12-18, kullanıcı: "M4 Revision 2 tarafımdan oyun içerisinde test edildi ve onaylandı"). ANIM 1–60'ın 0.5.0 davranışı 0.6.1'de aynen geri geldi (§2.5) |
| M4R2: Austin'in kalkışı için ANIM `2171` (0x2F8B, oyunun "kendi hareketinden sonra toparlanma" dosyası) | KAYNAK (durum 78, lifted.cpp:251054). **M4R2 onayıyla oyunda kabul edildi** |
| **M4.5 (eklenti 0.6.0):** ek güreşçiler 4–7 (EXTRA, XWALK; §2.8) | **OYUN TESTİNDE BAŞARISIZ** (2026-12-18): üç demo da beyaz ekranda kaldı, oyun çöktü (erişim ihlali). Çökme beşinci güreşçinin kurulumunun içinde (`M45R1_ROOT_CAUSE.md`). 0.6.0 belgelerindeki "güvenli", "sızıntı yok", "çökmez" ifadeleri yalnız statik simülasyondu: **doğrulanmamış** |
| **M4.5 Revision 1 (eklenti 0.6.1, tanı paketi):** ek güreşçinin kare kare kurulumu, kontrol noktası logu, DIAG (§2.8.3, §2.8.10) | **Oyunda test edildi (2026-12-18):** T0, T1, T2 GEÇTİ; **T3 ÇÖKTÜ** (`build_slot_model(4, 0, 0)` içinde, oyun belleğinde 0 adresine yazma; M4.5 ile aynı yol); T4/T5 denenmedi (`M45R1_ROOT_CAUSE.md` §12). Ek güreşçiler DENEYSEL; üretimde kullanma |
| **M4.5 Revision 2 (eklenti 0.6.2):** ek slotun el tamponlarının kurulumdan önce hazırlanması, kontrolü ve bırakılması (§2.8.3, §2.8.10) | **Oyunda test edildi (2026-12-19, kullanıcı raporu ve log):** T0, T3, T4, T5 **GEÇTİ**. Kurulum çökmesi tekrarlanmadı, beş güreşçi aynı sahnede göründü. Log: üç testin kontrol noktası dizisi beklenenle birebir aynı, bırakma satırları tam (45524 → 45564 → 45574 → 45534), çökme raporu yok. T3 çökmesinin nedeni (`keep_hand_pictures(4)`, boş el tablosu, `M45R1_ROOT_CAUSE.md` §13) düzeltmeyle ortadan kalktı. **Beş kişilik statik sahne (EXTRA ile yerleştirme): IN-GAME VERIFIED** |
| M4.5 dinamik kullanım: ek güreşçinin yürüyüşü ve dönüşü (XWALK), EXTRA −1, ANIM / MOVE / FOLLOW 4–7, ek güreşçili sahneden sonra maç | **Oyunda çökmeden çalıştı** (2026-12-19, ilk dinamik demo, kullanıcı raporu + kayıt + log): beş güreşçi aynı anda ringde, segment sonuna kadar oynadı, maç yüklendi. Kayıtta oynayanlar: Mr. Ass'in koridor ve ring yürüyüşü (XWALK), apron kesmesinde EXTRA −1, ek güreşçide ANIM 2122, MOVE 4→0 (Stunner). **Fiziksel etkileşim ve ses ONAYLANMADI** (kullanıcı). Hatalar JSON'daydı (§2.8.11) |
| ANIM 1–60 bir **ek güreşçide** | **Kullanma.** Değer onun KENDİ animasyon tablosunun sırasıdır (maç hareketleri), sahnenin "talk"ı değil: ilk dinamik demoda ANIM 4 4 bitiş 0 Mr. Ass'e bodyslam benzeri bir hareketi döngüde yaptırdı (kayıt + KAYNAK `func_800E609C`). Ek güreşçide yalnız dosya değerleri (1737–9458) |
| **M4.5 Revision 3 (eklenti 0.6.3):** CROWD cue 0 = arenanın seyirci uğultusu (§2.4) | Kaynak + statik simülasyon. R3 demosunda kullanıldı; uğultunun kendisi ayrıca onaylanmadı |
| M4.5 R3 DX demosu ("NMU M45 DX ASSAULT", 0.6.3) | **Oyunda test edildi (2026-12-19, kayıt + log):** çökme yok, beş güreşçi, maç yüklendi. **Onaylanan bölümler (kullanıcı):** DX'in koridorda belirmesi, ringe ilerlemesi, konuşmalar ve promo kesintisi, ringe girişi, saldırı öncesi sahne yönetimi. **Hatalı:** ayakta saldırı (iç içe geçme, karışan tepkiler), ipin uzaması, Austin'in çömelik donması, yerde temas yok, uzun yer değiştirmeler. Nedenler JSON'da (§2.8.11) |
| M4.5 R4 DX demosu (yalnız JSON, eklenti 0.6.3 aynen) | **Oyunda test edildi (2026-12-19, kayıt + log; kullanıcı: "büyük oranda istediğimiz sonuç"):** çökme yok, ip ve konum düzeltmeleri tuttu. **Başarılı:** Triple H'nin yumruğu + Austin'in düşüşü (2567), yerde tekme ve tepkiler. **Değişiklik istendi:** diğer üç yumruk isabet etmedi, Austin onlara tepki vermedi ("hurt" 23 görünür bir tepki üretmedi); tekmeler eşit ve uzun aralıklı; tepkiler fazla büyük |
| **M4.5 R5 DX demosu (yalnız JSON, eklenti 0.6.3 aynen)** | **IN-GAME VERIFIED / APPROVED** (2026-12-19, kullanıcı: "Sonuçtan tamamen memnunum. M4.5'i resmen onaylıyorum."). Kaydı (`Ultimate No Mercy 2026-12-19 15-15-07.mp4`, repoda değil) **beş kişilik dinamik sahne için başarılı prodüksiyon referansı**; ayrıca analiz edilmedi. Demo değiştirilmeyecek (§2.8.12) |
| **M4.5 (bütün milestone)** | **TAMAMLANDI / ONAYLANDI** (2026-12-19): beş kişilik statik sahne (R2) ve dinamik DX demosu (R5, eklenti 0.6.3). Onaylı durum: ön sürüm `nmu-directing-m4-5-r3` (0.6.3) + R5 JSON'u (`ee42828`) |
| **M4.6 (eklenti 0.7.0):** BELT'in üçüncü değeri, oyunun giriş etiketinde unvan satırı (§2.9) | **IN-GAME VERIFIED** (2026-12-19, kullanıcı raporu + kayıt + log): World Heavyweight, Intercontinental, Hardcore satırları doğru; unvansız giriş normal; kemersiz şampiyon (Holly) doğru; çökme yok, maç yüklendi; log 45600/45601/45603. |
| **M4.6 R1 demosu (yalnız JSON): tek Superstar'lı kadro, §4.2 kapanışı (§2.9.7)** | **IN-GAME VERIFIED / APPROVED** (2026-12-19, kullanıcı: "testler başarılı") |
| **M4.6 (bütün milestone)** | **TAMAMLANDI / ONAYLANDI** (2026-12-19): eklenti 0.7.0 (ön sürüm `nmu-directing-m4-6`, `22a8dfe`) + R1 demosu (`b35e949`) |
| **Segment kapanışı kamera standardı (§4.2)** | Kalıcı kural; **M4.6 R1 testinde oyunda doğrulandı** (yolun başındaki güreşçi, tek sabit CAM, 60 kare) |
| 6–8 güreşçi | **Oyunda hiç denenmedi**; hedef değil |
| **M5.1 — Native Backstage Production (JSON-only, eklenti 0.7.0 aynen; §2.10)** | **IN-GAME VERIFIED / APPROVED** (2026-12-20, kullanıcı: M5.1 R1 paketi oyunda test edildi, beş demonun görsel prodüksiyonu ve güncel ses düzenlemeleri kabul edildi). Kapsam: T1–T5'in kullandığı konumlar, çekimler, yürüyüşler, Stunner etkileşimi, ses ayarları. T6 (beş kişi backstage) ve 6–8 karakter **doğrulanmadı**. `NMU_BACKSTAGE_LOCATION_LIBRARY.md` v1.0 |
| **M5.1 R1 — backstage sesi (yalnız JSON; eklenti 0.7.0 aynen)** | **IN-GAME VERIFIED / APPROVED** (2026-12-20). R0 kayıt ölçümü (2026-12-19): T2/T4/T5 dijital sessiz, T3 `CROWD 0` düzey 14 = −63 dBFS (döngü çalışıyor, düzey düşük). R1 ayarları (uğultu 96–128, T1/T2 kısık şarkı, tepki 73/74 mırıltıları) NMU tarafından onaylandı; dBFS R1 kaydından ölçülmedi. Sınırlamalar korunur: mekâna özel ambiyans ve darbe/yürüme sesi yok; döngü tavanı 128. `SOUND` komutu önerisi (onaysız, başlanmadı): `M51_R1_AUDIO_REPORT.md` §5 |
| ANIM 1–60'ın sahne tablosundan çevrilmesi (0.6.0) | **Geri alındı** (0.6.1): onaylı M4R2 davranışı (0.5.0) aynen |
| Seyirci tepkileri 69–88 (§2.6) | M4 seyirci testi kaydında ölçüldü (2026-12-18): 16 tepki ses verdi; 75, 83, 84 ve 88 sessiz. **Tür yalnız 79 için kesin** (kullanıcı: sürekli yuhalama); diğerleri ses analizinden tahmin |

## 1. Kurulum

`NMU-Directing-M4.6.zip` içindeki `1 - Install NMU Directing.bat` on dosya kopyalar: eklenti
(`assets\mods\nmu_directing.nrm`, **0.7.0**), M4R2 demosu (`stories\nmu_m1_directing_demo.json`, menüde **NMU M4R2
DIRECTING DEMO**), seyirci tepkisi testi (`stories\nmu_m4_crowd_test.json`), beş tanı testi
(`stories\nmu_m45r1_t1_four_native.json` … `nmu_m45r1_t5_five_static.json`), onaylı DX demosu
(`stories\nmu_m45_dx_ambush_dynamic.json`, menüde **NMU M45 DX ASSAULT**) ve M4.6 testi
(`stories\nmu_m46_title_captions.json`, menüde **NMU M46 TITLE CAPTIONS**). Beklemedeki M4.5 demolarını (A, B, C) varsa siler.
Eklenti yoksa ya da bir komut hatalı yazılmışsa her komutun önündeki sıradan adım (yedek) aynen oynar; hikâye bozulmaz.
`2 - Remove the add-on only.bat` yalnız eklentiyi, `3 - Remove everything.bat` bu dosyaların hepsini kaldırır;
**`4 - Roll back to M4R2.bat`** onaylı M4R2 eklentisini (0.5.0, M4R2 sürümünün kendi dosyası) geri koyar, tanı testlerini,
DX demosunu ve M4.6 testini siler (M4R2 demosu ve seyirci testi kalır). **Onaylı M4.5 durumuna (0.6.3) dönmek için:** GitHub
ön sürümü `nmu-directing-m4-5-r3`'ün ZIP'ini aynı biçimde kur, sonra onaylı R5 DX demosunu bu paketteki
`stories\nmu_m45_dx_ambush_dynamic.json` ile değiştir (R3 ZIP'i demonun R3 sürümünü taşır). M4.6 testi kalırsa yalnız etiketler unvansız olur.

**Yeni bir segment yazma süreci:**
1. Hikâyeyi `mod/stories/README.md`'deki biçimde yaz (`cast`, `nodes`, `scene`, `match`). Komutları bu dosyanın
   tablolarından ve §7'nin örneklerinden kopyala; değerleri §3–§5'in kurallarıyla hesapla.
2. Maça `"script"` ile sonuç yazma (R10). Görünmesi gereken her güreşçiyi kadroya **tek Superstar** olarak yaz (R57).
   Son kamerayı §4.2'ye göre kur (R58).
3. JSON'u oyun klasöründeki `stories\` klasörüne koy. Oyun hikâyeleri açılışta kendi derleyicisiyle derler:
   `NoMercyRecompiled.log`'da kabul edilen hikâye `[stories] ad.json -> N bytes (başlık)`, reddedilen
   `[stories] ad.json: hata` satırıyla görünür.
4. Oyunda dene ve OBS ile sesli kaydet.
5. İstersen JSON'u repoya koyup statik denetim isteyebilirsin. `tools/check.py` hikâyeyi iki 0.87.0 derleyicisiyle derler
   ve eklentinin kodunu kare kare çalıştırır (konum, kamera, balon, gövde sıçraması). Şu an demoları (M4R2 ve üç M4.5) ve seyirci
   testini kare kare denetler. GitHub Actions (`NMU Directing` iş akışı) eklentiyi derler, denetler, Windows .bat
   dosyalarını dener ve ZIP'i yayımlar.

**Statik denetimin geçmesi görüntünün ve sesin doğru olduğunu kanıtlamaz; bunu yalnız oyun içi test doğrular.**

## 2. Komutlar (tam biçim)

Her komut, sıradan bir adımın **hemen arkasına** yazılan `raw` adımlarından oluşur. O sıradan adım komutun
yedeğidir.

| Komut | Başlık | Değerler | Nereye |
|---|---|---|---|
| POS | `7E000100` | x, y, z, yön (4 değer) | bir aktör adımının (`who` + `do`) hemen arkasına |
| FACE | `7E000300` | yön (1 değer) | bir aktör adımının hemen arkasına |
| CAM | `7E000200` | göz x, y, z, bakış x, y, z (6 değer) | bir kamera adımının (`camera`) hemen arkasına |
| WALK (M2) | `7E0004nn` | nokta sayısı nn = `01`–`08`; her nokta x, y, z; sonra son yön (3·nn + 1 değer) | `"do": "walk"` ya da `"run"` adımının hemen arkasına (`"wait": true` ile) |
| TURN (M2) | `7E000500` | yön (1 değer) | `"do": "walk"` adımının hemen arkasına (`"wait": true` ile) |
| GLIDE (M2) | `7E000600` | bitiş göz x, y, z, bitiş bakış x, y, z, kare sayısı (7 değer) | bir CAM'in hemen arkasına |
| ORBIT (M2) | `7E000700` | merkez x, y, z, yarıçap, göz y, başlangıç açısı, bitiş açısı, kare sayısı (8 değer) | bir kamera adımının hemen arkasına (CAM yerine) |
| FOLLOW (M2) | `7E000800` | güreşçi (0–3; **M4.5: 4–7 de**), kip (0/1), göz x, y, z, bakış y (6 değer) | bir kamera adımının hemen arkasına (CAM yerine) |
| MUSIC (M3) | `7E000900` | güreşçi (0–3, **M4.5: 4–7 de**: onun giriş müziği başlar; −1: müzik durur), kısma süresi (kare, 0–600; yalnızca durdururken) (2 değer) | beklemeyen sıradan bir adımın hemen arkasına; önerilen `{"raw": "5B000000"}` (§2.2) |
| CROWD (M3.1) | `7E000A00` | tepki (69–88), düzey (0–128; 0: oyunun düzeyi), gecikme (kare, 0–600) (3 değer) | MUSIC gibi: `{"raw": "5B000000"}` arkasına (§2.4) |
| MIX (M3.1) | `7E000B00` | müzik düzeyi (−1: dokunma, 0: oyunun düzeyi, 1–256), seyirci döngüsü düzeyi (−1, 0, 1–128) (2 değer) | MUSIC gibi: `{"raw": "5B000000"}` arkasına (§2.4) |
| ANIM (M4, M4R2) | `7E000C00` | güreşçi (0–3; **M4.5: 4–7 de**); animasyon (1737–9458: dosya 10000 + değer; **1–60: sahnenin kendi animasyonu**, ör. 18 taunt; −9: oyunun "bir sonraki" animasyonu; 0: sahnenin kendi animasyonuna dönüş); bitiş (0: döngü; 1: son karede kal; **2–9: o kadar oynat, son karede kal; −1…−9: 1–9 kez oynat, sonra kendiliğinden geri ver**); gecikme (kare, 0–600; **−1: üzerindeki animasyon bitince**) (4 değer) | MUSIC gibi: `{"raw": "5B000000"}` arkasına (§2.5) |
| MOVE (M4) | `7E000D00` | saldıran (0–7), alan (0–7; **M4.5: 4–7 de**), saldıranın animasyonu, alanın animasyonu (1737–9458), bitiş (0/1) (5 değer) | MUSIC gibi: `{"raw": "5B000000"}` arkasına (§2.5) |
| BELT (M4, M4R2, **M4.6**) | `7E000E00` | güreşçi (0–3), kemer (0–8: oyunun taşınan kemeri; −1: kemer yok), **isteğe bağlı unvan (M4.6: 0–6, giriş etiketinde unvan satırı; −1 yok; verilmezse eskisi gibi)** (2 ya da 3 değer). **M4R2: ardından gelen oyunun kendi girişinde de görünür** | MUSIC gibi: `{"raw": "5B000000"}` arkasına (§2.5) |
| **EXTRA (M4.5)** | `7E000F00` | güreşçi (4–7), Superstar (1–4095: oyunun numarası; **−1: oradaki, yeniden yerleştir**; **0: gider**), kostüm (0–3), x, y, z, yön (derece; 1000–1007) (7 değer) | MUSIC gibi: `{"raw": "5B000000"}` arkasına (§2.8) |
| **XWALK (M4.5)** | `7E0010nn` | güreşçi (4–7), koş (0 yürü / 1 koş), nn nokta (`00`–`08`; 00: yerinde dönüş) her biri x, y, z; son yön (−1: gittiği yön) (3·nn + 3 değer) | MUSIC gibi: `{"raw": "5B000000"}` arkasına (§2.8) |
| **DIAG (M4.5 R1, tanı)** | `7E001100` | düzey: 1 = bu sahnede ardından gelen EXTRA'lar yalnız denetlenir (hiçbir şey kurulmaz); 2 = kurulur ama hiç gösterilmez, poz ve animasyon yok; 0 = tam (varsayılan; her sahne başında 0) (1 değer) | MUSIC gibi: `{"raw": "5B000000"}` arkasına, EXTRA'dan önce (§2.8.10) |
| PAUSE (M4R; komut değil) | `{"raw": "5Bnn0000"}` | nn = beklenecek kare, **onaltılık** `01`–`FE` (1–254) | tek başına bir adım (R43) |

**Yön değerleri (POS, FACE, WALK, TURN):** derece (0–359). **1000–1003** (M4.5: **1000–1007**, 4–7 ek güreşçiler) = sahnedeki 0–3 numaralı güreşçiye doğru
(o anki konumuna göre hesaplanır; eklenti M2). WALK'ta **−1** = yürüdüğü yöne bakmaya devam.
**Güreşçi numarası:** sahnede adı ilk geçen güreşçi 0, ikinci 1, … (`place`'in `cast` listesi, `who`, `with`, `on`
sırasıyla; derleyici `gather`, KAYNAK).

**Değer yazımı:** `7C00dddd` = +dddd, `7D00dddd` = −dddd. Dört hane **ondalık** okunur (0000–9999).
Örnek: −150 → `{"raw": "7D000150"}`, 90 → `{"raw": "7C000090"}`, 0 → `{"raw": "7C000000"}`.

**Kurallar:**
- **R1 – yedek:** Komuttan önceki adım her zaman anlamlı olmalı (eklenti yoksa o oynar).
- **R2 – işaret anahtardır:** POS/FACE, aktör adımının işaretine (`at` ile seçilen spot) bağlanır. Aynı güreşçi aynı
  sahnede aynı işarete her konduğunda (her `say` satırında, her `do` adımında) yönlendirilen yerde kalır. Farklı bir
  `at` vermek ya da yürüme/giriş animasyonu bunu bitirir.
- **R3:** POS'tan sonra aynı işarette FACE yalnızca yönü değiştirir, konum korunur. Başka bir işarette FACE, o
  işaretin oyundaki konumunu kullanır.
- **R4:** CAM bir sonraki kamera komutuna kadar sürer. `say` adımı `"camera": false` almazsa kendi kamera komutunu
  ekler ve CAM'i bozar. **Özel kameralı sahnede her `say` adımına `"camera": false` yaz.**
- **R5:** `place` adımının `cast` listesi POS alamaz. `place` adımını yalnız yaz, sonra her güreşçi için bir aktör
  adımı + POS.
- **R6:** POS/FACE yalnızca yerinde duran animasyonlarda uygulanır (stand, mic, talk, point vb.). Yürüme ve koşma
  için WALK/TURN kullanılır; girişler hepsini yok sayar.
- **R7:** `if` / `then` / `else` içinde aynı güreşçiyi iki dalda aynı yedek işarete farklı POS ile koyma (eklenti
  yanlış olanı seçebilir).
- **R8:** Her güreşçiye ayrı yedek işaret (`at` 1, 2, 3, 4) ver. Eklenti güreşçiyi işaretini bir kareliğine
  değiştirerek yerleştirir; aynı anda aynı işaretteki iki güreşçi aynı yeri paylaşır.
- **R9:** Güreşçiler arasında merkezden merkeze en az 110–120 birim bırak (bir güreşçi ~60 birim geniş). Dönüşü
  (FACE) bir kamera adımının hemen arkasına koy; dönüş kesmede olur, ekranda kimse yerinde dönmez.
- **R10 – maç sonucu:** Hikâyelere NMU'nun onayı olmadan zorunlu maç sonucu (maçta `"script"` ile `"do": "end"` / `"winner"`)
  eklenmez.
- **R57 – kadro listesi (M4.6 R1):** `"rol": ["a", "b"]` listesinde oyun, oyuncunun seçtiğini, partneri, **oyunun seçtiği
  şampiyonları (rol 2/3; kaydın o şampiyonluğun sahibi)** ve önceki rolleri atlar (`story.c` `story_recast`, KAYNAK). Şampiyon
  olan bir güreşçi listede hep atlanır (M4.6: Triple H yerine The Rock). Mutlaka görünmesi gereken güreşçiyi tek Superstar
  yaz: `"rol": "triple_h"`. Liste yalnız gerçekten yedek kabul edilen roller için.
- **R58 – kapanış kamerası (M4.6 R1):** her segment §4.2'deki standartla biter.
- **R43 – sessiz duraklama (M4R):** `{"raw": "5Bnn0000"}` oyunun 11 numaralı efektidir (hiçbir şey yapmaz) ve nn kare
  bekler. **Ses çalmaz** (yalnız `{"wait": n}`, yani efekt 3 seyirci tepkisi 79'u çalar). **A ile geçilemez** (oyunun
  bekleme sayacı, KAYNAK: A yalnız sayaç negatifken beklemeyi bitirir). Kimseyi adlandırmaz, bu yüzden bir güreşçi ANIM/MOVE
  altındayken (R34) tek güvenli beklemedir. Onaltılık: 6 = `06`, 10 = `0A`, 30 = `1E`, 45 = `2D`, 60 = `3C`,
  90 = `5A`, 120 = `78`, 140 = `8C`, 150 = `96`, 180 = `B4`, 240 = `F0`, en çok 254 = `FE`. Daha uzun bekleme için
  ikisini art arda yaz.
- **R44 – aynı karede çalışan adımlar (M4R):** Bekleme içermeyen adımlar (aktör adımı, kamera, `place`, `5B000000` blokları)
  aynı karede art arda çalışır; eklenti onları o karenin sonunda uygular. Bundan beş tuzak çıkar (statik simülasyonda
  bulundu):
  - (a) Aynı güreşçiye POS ve ardından yürüyüş: yürüyüş, güreşçinin bu kareden önceki yerinden başlar. Arasına en az
    `5B0A0000` koy.
  - (b) İşaret m+1'de duran güreşçiye hemen `mark` m yürüyüşü: yürüyüşün hedefine ışınlanır. Duruşa bekleme ver
    (`{"who": X, "do": "stand", "wait": 15}`).
  - (c) `ANIM güreşçi 0` (geri verme) ve hemen yürüyüş: yürüyüş geri vermeden önceki kayıttan başlar. Arasına `5B060000`.
  - (d) Bir güreşçiyi yeni yere koymak ve kamera kesmesi aynı karede: bir kare eski kamerayla yeni yer görünür. Önce
    kamera adımı, sonra `5B010000`, sonra POS.
  - (e) Bir girişten (`entrance`) hemen önce BELT: girişten sonra uygulanır. Arasına `5B020000`. (0.5.0: böylece BELT
    girişin okuduğu kemer baytını girişten önce yazar ve kemer girişte görünür, §2.7-1.)

## 2.1 Hareket komutları (M2)

**WALK – yol boyunca yürüme/koşma.** Örnek: Austin üç noktadan geçip Rock'a (0 numara) bakarak durur.

```json
{"who": "stv", "do": "walk", "mark": 96, "wait": true},
{"raw": "7E000403"}, {"raw": "7C000170"}, {"raw": "7C000090"}, {"raw": "7C000050"}, {"raw": "7C000120"}, {"raw": "7C000090"}, {"raw": "7D000030"}, {"raw": "7C000050"}, {"raw": "7C000090"}, {"raw": "7D000020"}, {"raw": "7C001000"},
{"who": "stv", "do": "stand"}
```

- Yürüyüş güreşçinin **o anki yerinden** başlar (ekranda değilse yedek işaretten, `mark`). Noktalar sırayla izlenir;
  son noktada durur ve son yöne yerinde döner.
- **Hız oyunun kendisi:** `walk` karede 4 birim, `run` karede 12 birim (`walk_scene_actor_to_target`, KAYNAK). Animasyon
  oyunun kendi yürüme/koşma animasyonudur.
- **Dönüşler:** gideceği yöne 45°'den fazla ters duruyorsa önce yerinde döner (karede 4,2°). Yürürken karede en çok
  5,6° döner, bu yüzden noktalar arasında yumuşak bir kavis çizer. 90°'den keskin köşede durup döner. Son noktaya
  ancak ona 22,5° içinde bakarken girer.
- **Yedek (eklenti yoksa):** oyunun kendi yürüyüşü, işaret `mark` → `mark + 1`. Zararsız çiftler: `9`→`10` ve `1`→`2`
  (aynı noktada döner), `96`→`97` ((0, 150)'den ring ortasına yürür).
- Bittikten sonra güreşçinin işareti `mark + 1` olur (derleyici). O işaretteki her sonraki duran adım (`stand`, `say`,
  …) **onu yürüyüşün bıraktığı yerde ve yönde tutar** (yalnızca o adımın kendi FACE'i yönü değiştirir).
- Yürüyüşten sonra açıkça `{"who": X, "do": "stand"}` yaz (eklenti yoksa da durur).

**TURN – yerinde doğal dönüş.** Örnek: Rock yerinde Austin'e (1 numara) döner.

```json
{"who": "rck", "do": "walk", "mark": 9, "wait": true},
{"raw": "7E000500"}, {"raw": "7C001001"},
{"who": "rck", "do": "stand"}
```

Yerinde, karede 4,2° döner (90° yaklaşık 21 kare); konumu değişmez. Anında dönüş için (kamera kesmesinde) FACE.

**Hareket kuralları:**
- **R11:** WALK ve TURN'ü her zaman `"wait": true` ile yaz. Kare sayılı bekleme denenmedi.
- **R12:** Güreşçi yürürken ya da dönerken **A'ya basma**: A bu beklemeyi bitirir, güreşçi olduğu yerde durur.
- **R13:** Çarpışma önleme yok. Yolları, kimsenin içinden geçmeyecek ve kimseye 100 birimden fazla yaklaşmayacak
  biçimde planla (yolu ve hedefi diğer güreşçilerden en az 110 birim uzak tut).
- **R14:** `mark` ve `mark + 1` başka bir güreşçinin aynı anda kullandığı işaret olmasın (R8).
- **R15:** Noktaların y'si zemin yüksekliği olsun (ringde 90, ring dışında ve düz koridorda 0). Bir yürüyüş yüksekliği
  değiştiremez: zemin ile apron/ring arası ve rampa yürünemez. Ringe giriş için §2.3'ün kesmeli tarifini kullan (M4R).
- **R16:** Aynı anda iki güreşçinin birlikte yürümesi M2'de desteklenmiyor (her yürüyüş kendi bekleme adımında biter).

## 2.2 Müzik komutu (M3)

**MUSIC – bir güreşçinin giriş müziği, istenen anda.** Örnek: Austin'in (1 numara) müziği başlar; sonra 120 karede
(~4 sn) kısılarak biter.

```json
{"raw": "5B000000"}, {"raw": "7E000900"}, {"raw": "7C000001"}, {"raw": "7C000000"},
...
{"raw": "5B000000"}, {"raw": "7E000900"}, {"raw": "7D000001"}, {"raw": "7C000120"},
{"wait": 120}
```

- `{"raw": "5B000000"}` oyunun 11 numaralı efekt komutudur ve **hiçbir şey yapmaz** (KAYNAK: efekt 11–15 boş). MUSIC'in
  yedeği budur: eklenti yoksa müzik değişmez, hikâye bozulmaz.
- **Hangi şarkı:** oyunun o güreşçinin girişinde çaldığı şarkı (`func_8000AAF4`, ana modun yaması: kendi müzik yuvaları
  ve klasör temaları). Klasöründe tema dosyası (`theme.mp3` … `theme.bin`) olan güreşçide o dosya, programın kendi
  oynatıcısıyla yalnızca ses olarak çalar (`recomp_arcade_entrance_media`; ana modun ringde aynı iş için kullandığı yol,
  KAYNAK). Kostüm, sahnedeki kostümüdür.
- **Durdurma:** `−1, kare` oyunun kendi müzik kısmasıyla (`func_80017C64(0, kare, 0)`, oyunun maçta kullandığı yol) ve
  tema dosyasını aynı sürede kısar. `−1, 0` hemen keser.
- **Süreklilik:** müzik kamera kesmelerinde, `place` ile mekân değişiminde, yürüyüşlerde ve `tron` adımında sürer
  (bunların hiçbiri sahne müziğine dokunmaz, KAYNAK). Yeni bir sahne (yeni düğüm) müziği keser (oyunun sahne kurulumu).
  Eklentinin başlattığı tema dosyası sahne kararırken 30 karede kısılır.
- **Başlatma, önceki müziği keser:** yeni güreşçinin müziği başlarken çalan müzik hemen biter. Yumuşak geçiş için önce
  `−1, kare` + `{"wait": kare}`.

**Müzik kuralları:**
- **R22:** MUSIC, önündeki adım çalıştıktan **sonraki karede** uygulanır. Önündeki adım bekleyen bir adımsa (ör. `say`)
  müzik balon açılırken başlar. Anlık işaret için `5B000000` kullan.
- **R23:** MUSIC'i `if` / `then` / `else` içine koyma (eklenti dalın atlanıp atlanmadığını bilmez).
- **R24:** Oyuncu sahneyi atlarsa (skip) MUSIC uygulanmaz.
- **R25 (M3.1'de güncellendi):** Oyunun şarkısının düzeyi MIX ile ayarlanır (§2.4). Klasördeki **tema dosyasının**
  düzeyi **desteklenmiyor** (programın oynatıcısının düzey ayarı yok; oyunun ses ayarıyla çalar). Başlangıçta yavaş
  açılma (fade-in) kontrol edilemez: oyunun şarkısı oyunun kendi başlatma değerleriyle (`func_80017C64(şarkı, 0x20,
  0x50)`, sahne müziği), tema dosyası hemen başlar.
- **R26:** Chris Benoit (0x201; No Mercy Plus açıkken Big Show) için yalnızca oyunun şarkısı çalar: hangi klasörün onun
  olduğunu yalnızca ana mod bilir.
- **R27:** Bir takımın müziği için takımın bir üyesini seç (tek güreşçi, tek şarkı).

## 2.3 Girişler ve yayın akışı (M3, M4R, M4R2)

| Yol | Ne yapar | Sınır |
|---|---|---|
| `{"who": X, "do": "entrance", "wait": true}` (mevcut) | Oyunun kendi tam girişi: müziği, Titantron videosu, kendi kameraları, **ekranın altındaki isim etiketi** | Yalnızca `place stage`; süresi oyunun; giriş boyunca özel kamera yok. Müzik sonra `place ring`'de sürer (M3'te doğrulandı; isim etiketi M4R kaydında Rock'ta görüldü). Önünde BELT → kemer girişte (M4R2, §2.7-1) |
| `{"who": X, "do": "tag entrance", "with": Y, "wait": true}` (mevcut) | İki kişilik takım girişi | Aynı; Y sahnenin cast sırasında X'ten hemen sonra gelmeli. Oyunda denenmedi |
| **Yönetilen giriş** (M3: MUSIC + `tron` + WALK/FOLLOW) | Müzik istediğin anda; sahnede ekranda video ve balon; kendi kameranla sahnenin önüne yürüyüş | M3'te doğrulandı. **İsim etiketi yok**: isim `tron` balonunda görünür |
| **Koridordan ringe** (M4R, M4R2: POS + FOLLOW + WALK + CAM + ANIM 2122 bitiş −1) | Sahneden sonra arenada: düz koridorda yürüyüş, apron kesmesi, oyunun ringe tırmanma animasyonu, takip eden kamerayla ring içinde yürüyüş | Rampada yürüyüş yok; zeminden aprona çıkış kesmeyle gizlenir. M4R kaydında oynadı; M4R2 hâli (beklemesiz, takipli) **oyunda denenmedi** |

**Neden kesintisiz sahne → rampa → ring yürüyüşü yok (M4R araştırması, KAYNAK):**
- Oyunun girişi (`start_scene_entrance`, sahne adımı 0x2B) yalnız sahne setinde oynar. No Mercy'nin girişleri koridorda hiç
  yürümez.
- `place ring` arenayı sahnesi ve rampasıyla çizer. Ama 0.87.0'da rampanın ve sahnenin yükseklik bilgisi (ana modun
  `arena_ringstage` verisi, ROM modellerinden üretilir, repoda yok) yalnız maçtaki poz fonksiyonunda (`func_8012F9CC`)
  uygulanır; sahnelerde uygulanmaz. Ana modun `ringstage_ground_at` fonksiyonu dışa açık değil (`RECOMP_EXPORT` yok).
  Oyunun maçtaki zemin yüksekliği fonksiyonu (`func_8011E128`) maç belleğine bağlı; sahnede güvenli değil.
- Sonuç: rampada yürüyen güreşçi havada süzülür ya da zemine gömülür → **NOT SUPPORTED** (şimdilik). Çözüm, rampanın
  yüksekliğini ölçüp eklentiye koymak olur; araştırma ve oyun içi ölçüm ister (sonraki bir milestone).
- **Düz koridor yürünebilir:** bariyer açıklığından (z ≈ 530) eski kapı çizgisine (z 800) kadar koridor her arenada maç
  zemininin parçasıdır, **y = 0** (oyun zemin yüksekliğini yalnız z 800'den öte kullanır, `AISLE_Z` 800, KAYNAK). Koridor
  duvarları x ±140. **z 800'ü geçme.**
- Zeminden aprona çıkışın dosyası bulunamadı (oyun bunu durum makinesiyle yapar) → kesmeyle gizlenir.
- Ringe tırmanma (KAYNAK, durum 111, `lifted_changed.inc:18528`): apron üstünden ipler arasından girişi oyunun dosyası
  **0x2F5A = ANIM `2122`** oynatır (yetenek bitlerine göre 0x2F5B–0x2F5F = `2123`–`2127`). Güreşçi apronda, bir
  kenarın ortasından en fazla 180 birim içinde durur. **M4R kaydı: 2122 ≈ 39 kare (1,3 sn)** sürer ve güreşçiyi iplerin
  içinde, ayakta bırakır.

**Koridordan ringe tarifi** (M4R2 demosu; her güreşçi ve her kenar için aynı):

1. Sahnede: oyunun girişi (`entrance`, isim etiketiyle) ya da yönetilen giriş (MUSIC + `tron` + FOLLOW + WALK).
2. `{"place": "ring"}`.
3. Koridor: güreşçi (0, 0, 790) yön 180 (ringe doğru); kamera ringin içinden takip eder (FOLLOW kip 0, göz
   (110, 340, −60), bakış y 128); `5B0A0000` (R44a); WALK (0, 0, 420).
4. Apron kesmesi: önce kamera (CAM göz (520, 255, 130), bakış (0, 225, 275)), `5B010000` (R44d), sonra güreşçi apronda
   (0, 90, 275) yön 180, **aynı gözden FOLLOW** (bakış y 225) ve **ANIM 2122 bitiş −1**: tırmanış bir kez oynar ve güreşçi
   kendiliğinden sahneye döner (bekleme yok, donma yok). `5B2D0000` (45 kare ≈ 39 karelik tırmanış + 6 kare, R44c).
5. Ring içinde WALK promo yerine; kamera onu takip eder. Varınca promo çekimine kesme (CAM), sonra müzik `−1, 120`.

```json
{"place": "ring"},
{"who": "stv", "do": "stand", "at": 1},
{"raw": "7E000100"}, {"raw": "7C000000"}, {"raw": "7C000000"}, {"raw": "7C000790"}, {"raw": "7C000180"},
{"camera": "close", "on": "stv"},
{"raw": "7E000800"}, {"raw": "7C000001"}, {"raw": "7C000000"}, {"raw": "7C000110"}, {"raw": "7C000340"}, {"raw": "7D000060"}, {"raw": "7C000128"},
{"raw": "5B0A0000"},
{"who": "stv", "do": "walk", "mark": 96, "wait": true},
{"raw": "7E000401"}, {"raw": "7C000000"}, {"raw": "7C000000"}, {"raw": "7C000420"}, {"raw": "7C000180"},
{"camera": "close", "on": "stv"},
{"raw": "7E000200"}, {"raw": "7C000520"}, {"raw": "7C000255"}, {"raw": "7C000130"}, {"raw": "7C000000"}, {"raw": "7C000225"}, {"raw": "7C000275"},
{"raw": "5B010000"},
{"who": "stv", "do": "stand", "at": 1},
{"raw": "7E000100"}, {"raw": "7C000000"}, {"raw": "7C000090"}, {"raw": "7C000275"}, {"raw": "7C000180"},
{"camera": "close", "on": "stv"},
{"raw": "7E000800"}, {"raw": "7C000001"}, {"raw": "7C000000"}, {"raw": "7C000520"}, {"raw": "7C000255"}, {"raw": "7C000130"}, {"raw": "7C000225"},
{"raw": "5B000000"}, {"raw": "7E000C00"}, {"raw": "7C000001"}, {"raw": "7C002122"}, {"raw": "7D000001"}, {"raw": "7C000000"},
{"raw": "5B2D0000"},
{"who": "stv", "do": "walk", "mark": 96, "wait": true},
{"raw": "7E000402"}, {"raw": "7C000090"}, {"raw": "7C000090"}, {"raw": "7C000080"}, {"raw": "7C000075"}, {"raw": "7C000090"}, {"raw": "7D000010"}, {"raw": "7C001000"},
{"who": "stv", "do": "stand"}
```

Bu, Austin'in (1 numara, yedek işaret `at` 1, yürüyüş `mark` 96) bloğudur; Rock için (0 numara) `at` 3 ve `mark` 9.
M4R'deki iki sorunun nedeni JSON'du: tırmanıştan sonra 90 karelik bekleme (tırmanış 39 kare: ≈ 1,7 sn donma) ve ring
içindeki yürüyüşte sabit kamera. **Sınırlar:** zemin → apron adımı görünmez (kesme); ANIM altındayken güreşçiyi
adlandırma (R34); bitiş −1 ile geri verilene kadar WALK yazma (beklemeyi tırmanıştan kısa yapma).

**İsim etiketi (M4R2, KAYNAK):** ekranın altındaki isim etiketini yalnız **oyunun kendi girişi** gösterir
(`show_entrance_caption`: oyunun metin öğesi, `request_text_item`). Yönetilen girişte (MUSIC + `tron`) etiket yoktur; isim
`tron` balonunda görünür. İsim etiketi istiyorsan `{"who": X, "do": "entrance", "wait": true}` kullan; istemiyorsan
yönetilen girişi. Oyunun girişinde etiketi ayrıca kapatan bir anahtar yok (**NOT SUPPORTED**; eklenti etikete dokunmaz).
Her güreşçi için aynı: etiketteki ad oyunun güreşçi adıdır (`text_cast_names`).

- **`tron` adımı** (mevcut): sahnede (`place stage`) setin kendi ekranında videosunu oynatır; müziğe dokunmaz. Ringde,
  kendi ekranı olmayan arenada oyunun tam ekran Titantron kesmesine düşer; o kesme oyunun 0x37 şarkısını çalar ve
  MUSIC'i bozar. **Müzikli bir girişte `tron`'u sahnede kullan.** `tron` her zaman bir `say` ister; video balon
  kapanınca durur.
- **Ring giriş animasyonu (sahne animasyonu 1, "ring entrance"):** oyunda bir yolu var (`start_scene_entrance`, KAYNAK)
  ama denenmedi: **REQUIRES IN-GAME TEST.**
- **Giriş süresi:** oyunun kendi girişinde değiştirilemez. Yönetilen girişte ve koridorda süreyi sen belirlersin (yürüyüş
  uzunluğu: 120 birim ≈ 1 sn).

**Promo kesintisi tarifi, isim etiketiyle** (M4R2 demosu, M4R2-4 … M4R2-5): konuşan susar
(`{"who": X, "do": "stand", "wait": 15}`) → `{"place": "stage"}` → gelen güreşçinin oyunun girişi (`entrance`: müziği o
an başlar, video, oyunun kameraları, alt isim etiketi) → `place ring` + ringdekini yeniden POS (koridora dönük: yön 0) +
gelen güreşçi koridorda POS → tepki çekimi (CAM, yüzü görecek önden) + CROWD → koridordan ringe tarifi → WALK
karşısındakine (son yön 1000–1003) → ikili çekim + TURN → MUSIC `−1, 120` + sessiz bekleme → diyalog.

- **Oyunun girişinden önce MUSIC başlatma:** oyunun girişi şarkıyı kendisi baştan başlatır (`play_entrance_music`: giriş
  adımlarında şarkı 0, sonra güreşçinin şarkısı, KAYNAK). MUSIC + tepki çekimi + oyunun girişi = şarkı iki kez başlar.
- **Ringdekinin modeli:** oyunun girişi sırasında sahnedeki 0. aktör girişteki güreşçiyi gösterir (`show_entrance_caption`
  → `set_scene_cast_entry(0, …)`). `place ring`'den sonra ringdekinin modeli yeniden kurulur; kemeri de geri takılır
  (`update_story_scene_actor`, kostüm bitleri, KAYNAK). M4R kaydında Rock kemeriyle göründü; kısa bir model yükleme anı
  olup olmadığı **oyunda görülecek**.

```json
{"who": "rck", "camera": false, "say": "M4R2-4  Stone Cold? The Rock says\nAustin is finished. Fin..."},
{"who": "rck", "do": "stand", "wait": 15},
{"place": "stage"},
{"who": "stv", "do": "entrance", "wait": true},
{"place": "ring"},
{"who": "rck", "do": "stand", "at": 3},
{"raw": "7E000100"}, {"raw": "7D000040"}, {"raw": "7C000090"}, {"raw": "7D000010"}, {"raw": "7C000000"},
{"who": "stv", "do": "stand", "at": 1},
{"raw": "7E000100"}, {"raw": "7C000000"}, {"raw": "7C000000"}, {"raw": "7C000790"}, {"raw": "7C000180"},
{"camera": "close", "on": "rck"},
{"raw": "7E000200"}, {"raw": "7D000030"}, {"raw": "7C000255"}, {"raw": "7C000330"}, {"raw": "7D000040"}, {"raw": "7C000245"}, {"raw": "7D000010"},
{"raw": "5B000000"}, {"raw": "7E000A00"}, {"raw": "7C000071"}, {"raw": "7C000000"}, {"raw": "7C000020"},
{"raw": "5B320000"}
```

(Sonra Austin için koridordan ringe bloğu, yukarıda.)

**Promo kesintisi tarifi, yönetilen girişle** (M3 + M4R demoları; isim etiketi yok, isim `tron` balonunda): konuşan
susar → MUSIC başlat → MIX + CROWD (gecikme 90–120) → sessiz bekleme (`{"who": X, "do": "stand", "wait": 40}`, R28) →
tepki çekimi + TURN sahneye (yön ≈ 0) → `place stage` + gelen güreşçi POS + `{"camera": "wide"}` + `tron` → FOLLOW + WALK
sahnenin önüne → `place ring` + ringdekini yeniden POS → koridordan ringe → WALK karşısındakine → ikili çekim + TURN →
MUSIC `−1, 120` + `5B780000` → diyalog. Gelen güreşçinin müziği sürerken bütün beklemeleri sessiz yap (R28, R43).

```json
{"raw": "5B000000"}, {"raw": "7E000900"}, {"raw": "7C000001"}, {"raw": "7C000000"},
{"raw": "5B000000"}, {"raw": "7E000B00"}, {"raw": "7C000160"}, {"raw": "7C000048"},
{"raw": "5B000000"}, {"raw": "7E000A00"}, {"raw": "7C000087"}, {"raw": "7C000080"}, {"raw": "7C000090"},
{"who": "rck", "do": "stand", "wait": 40},
{"camera": "close", "on": "rck"},
{"raw": "7E000200"}, {"raw": "7C000159"}, {"raw": "7C000262"}, {"raw": "7C000157"}, {"raw": "7D000040"}, {"raw": "7C000246"}, {"raw": "7D000010"},
{"who": "rck", "do": "walk", "mark": 9, "wait": true},
{"raw": "7E000500"}, {"raw": "7C000000"},
{"who": "rck", "do": "stand", "wait": 50}
```

(M4R-5'in başı: Austin'in müziği, MIX, 90 kare sonra seyirci 87, Rock sessiz bekler; tepki çekimi ve Rock sahneye döner.)

## 2.4 Seyirci tepkisi ve ses dengesi (M3.1)

**M3 testindeki sorunun nedeni (KAYNAK + kayıt):** her `{"wait": n}` adımı oyunun 3 numaralı efektidir. Beklediği her
karede oyunun seyirci tepkisini (tepki 79, `play_crowd_cue(0x4F)`, `wait_scene_command`: lifted.cpp:137305) çalar; ses
biterse yeniden başlatır. Düzeyi alana göredir (128 / 112 / 80). M3 demosunda Austin'in müziği başlar başlamaz gelen
`{"wait": 40}` bu sesi müziğin üstüne bindirdi. Güreşçi adımının kendi beklemesi (`{"who": X, "do": "stand", "wait": n}`)
hiçbir ses çalmaz.

```json
{"who": "vin", "do": "stand"},
{"raw": "5B000000"}, {"raw": "7E000900"}, {"raw": "7C000001"}, {"raw": "7C000000"},
{"raw": "5B000000"}, {"raw": "7E000B00"}, {"raw": "7C000160"}, {"raw": "7C000048"},
{"raw": "5B000000"}, {"raw": "7E000A00"}, {"raw": "7C000079"}, {"raw": "7C000080"}, {"raw": "7C000100"},
{"who": "vin", "do": "stand", "wait": 40},
...
{"raw": "5B000000"}, {"raw": "7E000900"}, {"raw": "7D000001"}, {"raw": "7C000120"},
{"raw": "5B000000"}, {"raw": "7E000B00"}, {"raw": "7D000001"}, {"raw": "7C000000"},
{"wait": 120}
```

Sırasıyla: Austin'in müziği başlar; MIX müziği 160'a çıkarır, seyirci döngüsünü 48'e indirir; CROWD 100 kare (~3,3 sn)
sonra tepki 79'u 80 düzeyinde çalar; Vince sessizce 40 kare bekler. Sonda müzik 120 karede kısılır, MIX seyirci
döngüsünü oyunun düzeyine döndürür ve `{"wait": 120}` oyunun kendi tepkisini çalar.

- **CROWD – bir seyirci tepkisi.** Tepki numarası 69–88 (oyunun güreşçi seslerinin çaldığı tepkiler, 0x45–0x58;
  `play_wrestler_sound`, KAYNAK). Düzey 1–128; 0 = oyunun alana göre düzeyi. Gecikme: adım çalıştıktan sonra beklenen
  kare (0 = hemen). Oyunun kendi fonksiyonu çalar (`play_crowd_cue`), düzeyi oyunun kendi fonksiyonu kurar
  (`set_sound_volume`).
- **CROWD cue 0 – arenanın seyirci uğultusu (R3, eklenti 0.6.3).** `7E000A00 7C000000 <düzey> <gecikme>`. Oyunun kendi
  `play_crowd_cue(0)` → `keep_ambient_sound_playing` çağrısı (lifted.cpp:33466): maçın ve girişin başlattığı sürekli
  uğultu (ses 0x57). Düzey 1–128 MIX'in seyirci değeri gibi uygulanır; 0 = oyunun düzeyi. **Neden gerekli (KAYNAK +
  kayıt):** bu döngüyü oyunda yalnız maç (`update_rumble`), giriş (`reset_entrance_sequence`) ve maç sonu ekranı başlatır;
  hikâye sahnesi başlatmaz. CROWD 69–88'i kabul ettiği, MIX yalnız çalan döngünün düzeyini değiştirdiği için hiçbir
  mevcut komut onu başlatamıyordu. İlk dinamik demonun kaydında promo boyunca ve saldırıda ses **dijital sessizlikti**
  (5,5–25,5 sn, 52,5–86 sn). M3.1'de döngü duyuldu çünkü önce bir giriş onu başlatmıştı. 0.6.2 ve öncesi bu bloğu yok
  sayar (eski hikâyeler aynen). **Oyunda denenmedi.**
- **MIX – müzik ve seyirci döngüsünün düzeyi.** Müzik: oyunun çalan şarkısı ve **bundan sonra başlayan şarkılar**. 128
  aşağı yukarı oyunun normal düzeyidir (akışlı şarkılarda müzik ayarına göre 96 / 128 / 144, KAYNAK). `0` = şarkının
  MIX'ten önceki düzeyi. Seyirci döngüsü (sürekli kalabalık uğultusu, ses 0x57): 1–128; `0` = oyunun düzeyi. Döngünün
  düzeyini oyun alan değişince yeniden kurarsa eklenti seninkini tekrar uygular.
- **Bitiş:** MUSIC `−1` müziğin MIX düzeyini bitirir (kısılmaya dokunmaz). Sahne bittiğinde (kararma ya da yeni sahne)
  bekleyen CROWD'lar iptal olur, seyirci döngüsü oyunun düzeyine döner.

**Ses kuralları:**
- **R28:** Müziğin net duyulmasını istediğin yerde `{"wait": n}` yerine **sessiz bekleme** kullan:
  `{"who": X, "do": "stand", "wait": n}` (X, o an sahnede duran bir güreşçi; yeri ve yönü korunur, R2) ya da (M4R)
  sessiz duraklama `{"raw": "5Bnn0000"}` (R43). Seyirci tepkisi istediğin yerde CROWD (kendi zamanın, türün ve düzeyin,
  §2.6). `{"wait": n}` her zaman tepki 79'u (yuhalama) çalar: **promolarda kullanma.**
- **R29:** CROWD ve MIX, MUSIC gibi `5B000000` arkasına yazılır, adım çalıştıktan sonraki karede uygulanır (R22).
  `if` / `then` / `else` içine koyma (R23); sahne atlanırsa uygulanmaz (R24).
- **R30 (M4R'de güncellendi):** Tepkilerin ölçümleri ve olası türleri §2.6'da. **Kesin tür yalnız 79: yuhalama.**
  75, 83, 84, 88 sessiz. Aynı tepki zaten çalıyorsa yeniden başlamaz, yalnızca düzeyi değişir.
- **R31:** Müzik düzeyi 128'in üstü sesi yükseltir; oyunun kendi sınırı 256 (`set_music_volume`). Bozulma olup
  olmadığı oyunda denenmedi: **160–176 ile başla.**
- **R32:** Klasördeki tema dosyası çalarken MIX'in müzik değeri etkisizdir (R25); seyirci değerleri çalışır.
- **R33:** Aynı anda en fazla 4 gecikmeli CROWD bekleyebilir; fazlası yok sayılır.

**Kesintisiz seyirci standardı (R3; bütün NMU cutscene'leri için):**
- **R49:** Her segment ilk adımlarında `CROWD 0 <düzey 50–70> 0` ile başlar: uğultu segment boyunca, promo, kesme ve
  duraklamalarda da sürer. Hiçbir anda tam sessizlik olmaz.
- **R50:** Müzik çalarken `MIX <160> <35–45>` (uğultu müziği bastırmaz); müzik kısılınca `MIX −1 <taban>` ile tabana dön.
  Konuşmada taban 50–70.
- **R51:** Olaylarda tepki CROWD 69–88 ile yükselir (giriş, kesinti, açıklama, laf sokma, tehdit, yumruklaşma, saldırı,
  düşme, finisher, final) ve kendiliğinden biter; uğultu altta sürer. Saldırı boyunca tabanı MIX ile geçici yükselt
  (90–100), sonra indir.
- **R52:** Saldırı ve düşmelerde **85, 86, 87 kullanma** (§2.6: tuş sayımına eşlik eden seyirci gibi duyuldu). `{"wait"}`
  hâlâ yasak (R28).

## 2.5 Animasyonlar, ikili hareketler ve kemer (M4, M4R2)

**Nasıl çalışır (KAYNAK).** Sahnedeki güreşçinin animasyonu her karede yeniden seçilir: `show_scene_cast` sahne
animasyonunu `scene_cast_values`'a (0x80104CD8) yazar, `start_actor_animation` farklıysa onu 0. kareden başlatır,
`pose_and_light_scene_actor` dosyayı oynatır ve sonunda başa sarar (lifted.cpp:74443, 177615–177727). ANIM bu değeri
her karede kendi değeriyle değiştirir; "son karede kal" kareyi son karede tutar. Animasyon numarası 0x2DD9–0x4C02
arasındaysa oyun **o dosyayı** doğrudan oynatır (`actor_animation_file`), yani oyunun maçta kullandığı her hareket dosyası
sahnede oynatılabilir. Sahne, sürücüye "yerinde tut" bayrağı vermez: hareketin yer değiştirmesi dosyanın içindedir.
Bir animasyon bitip başkası başladığında eklenti yeni dosyanın 0. karesini çizimden önce oyunun kendi sürücüsüyle
hesaplar ve güreşçinin yerini kemikleri olduğu yerde kalacak biçimde kaydırır. Bu yüzden animasyon sonunda **ışınlanma
olmaz**. Yere yatan bir gövdede yönü de korur. Oyunun sürücüsü yeni animasyonun ilk 5 karesinde pozu yumuşatır
(`settle_keys`, arcade_bones.cpp).

- **ANIM** – bir güreşçiye bir animasyon dosyası. Değer = dosya − 10000 (onluk): 0x37EE = 14318 → `4318`.
  - **`1`–`60` (M4R2):** sahnenin kendi animasyonu (`do` adlarının sayıları, tablo aşağıda: 18 `taunt`, 19–21 `taunt 2`–`4`,
    24 `win taunt`). Oyun bunu güreşçinin kendi dosyasına çevirir (`actor_animation_file`); yani her güreşçinin kendi
    tauntı oynar. Sayı, sahnenin tablosundan (0x8012588C) geçirilmeden güreşçinin animasyon tablosunun o sırasına
    gider (0.5.0; M4R2 demosundaki taunt böyle oyunda onaylandı). 0.6.0 sayıyı tablodan çeviriyordu; onaylı davranışı
    sessizce değiştirdiği için **0.6.1'de geri alındı**.
  - `−9`: oyunun, güreşçinin son animasyonunun bitiş pozundan sonra oynattığı animasyon (tablo 0x800F62C0). KAYNAK;
    **M4R kaydı: Stunner'dan sonra Austin'de görünür bir kalkış oynatmadı.** Kalkış için 2171 ya da 2153 kullan.
  - `0`: güreşçiyi sahneye geri verir; sahnenin kendi animasyonu (son aktör adımındaki, ör. `stand`) kaldığı yerden döner.
  - **Bitiş (M4R2):** `0` döngü; `1` bir kez, son karede kal; `2`–`9` o kadar kez, son karede kal; **`−1`…`−9` 1–9 kez
    oynat, sonra kendiliğinden geri ver** (ANIM 0 gerekmez; geri verme anında gövde kemiklerin olduğu yerde kalır).
    Sahne animasyonları da dosyalar gibi döngüde oynar: `{"do": "taunt"}` + `wait 120` tauntı 3 kez oynatır (M4R kaydı).
  - Gecikme: komutun adımı çalıştıktan sonra beklenecek kare (0–600). **`−1` (M4R2, zincir):** güreşçinin üzerindeki
    ANIM/MOVE son oynayışını bitirince, arada kare kalmadan başlar; üzerinde animasyon yoksa hemen. Aynı anda en fazla 4
    gecikmeli ya da zincirli ANIM.
  - **Beyaz kapanış (M4R2):** sahnenin son adımında (0x2E, kapanış) son ANIM'in pozu da tutulur. Sahne bitince eklenti
    hiçbir şey tutmaz; maç her zamanki gibi kurulur.
- **MOVE** – iki kişilik hareket: iki dosya aynı karede başlar. Alanın yeri: eklenti 0. karede iki olasılığı da oyunun
  sürücüsüyle dener ve gövdeler ayrık kalanı seçer:
  - ortak başlangıç noktası: alan, saldıranın yerinde ve yönünde (repo'daki `native_test` böyle oynatır);
  - kendi başlangıç noktası: alan, saldıranın 73,5 birim önünde, ona dönük (önden kilitlenme mesafesi).
- **BELT** – güreşçinin vücuduna oyunun girişlerde taşınan kemerini bağlar (`set_belt_model`, gövde düğümü 3; kostüm
  bitleri `scene_men_costumes`). Modeli henüz yüklenmemişse oyun, modeli kurarken takar. `−1` kemeri kaldırır.
  - Kemer `0` büyük olasılıkla WWF şampiyonluk kemeri (`set_belt_carrier` 0'ı bazı güreşçiler için 7 ve 8'e çevirir, KAYNAK).
  - 1–8'in hangi kemer olduğu **bilinmiyor**.
  - M4R kaydı: kemer Rock'ın **omzunda** göründü.
  - **Girişte kemer (M4R2):** oyunun girişi kemeri BELT'in bitlerinden değil, hikâyenin kemer baytından okur
    (`start_scene_entrance`, lifted.cpp:134700: `story_cast_belts` 0x800BD5A2 → `set_belt_carrier`). M4R'de bu bayt boştu:
    Rock girişte kemersiz, ringde kemerli göründü. 0.5.0'da BELT bu baytı da yazar (kemer + 1; −1 → 0). Sahne bitince
    (kapanış adımı) eski değerine döner; maç kurulurken oyun zaten dördünü de siler (lifted.cpp:89801–89804).
    **Oyunda denenmedi.** Girişte kemer 0, bazı güreşçilerde 7 ya da 8 olabilir (yukarıdaki kural).
  - Kemer sahneler (`place`) ve kamera kesmeleri boyunca kalır: model yeniden kurulursa oyun kostüm bitlerinden yeniden
    takar (`update_story_scene_actor`, lifted.cpp:177734, KAYNAK).

**Bilinen animasyon dosyaları** (değer = dosya − 10000):

| Hareket | Saldıran | Alan | Kaynak |
|---|---|---|---|
| Stone Cold Stunner | `4318` (0x37EE) | `4319` (0x37EF) | DOCUMENTED (`native_test/tools/export.py:20`, oyunun hareket kayıtlarından) + Snapshot 1 (sahne ID 32/33). **M4 kaydında oynadı**: hizalı, iç içe geçmeden |
| Rock Bottom | `4330` (0x37FA) | `4331` (0x37FB) | DOCUMENTED (export.py) |
| Clothesline | `3381` (0x3445) | `3383` (0x3447) | DOCUMENTED (export.py) |
| Suplex | `3235` (0x33B3) | `3237` (0x33B5) | DOCUMENTED (export.py; alanın dosyası +2) |
| Yumruk / darbe alma | `5044` (0x3AC4) | `5031` (0x3AB7) | DOCUMENTED (export.py); ikili dosya değil: iki ayrı ANIM. **R3 kaydı:** 5044 saldıranı **≈ 62 birim (±15) ileri taşır** (kök hareketi; R54); 5031 Austin'i ≈ 180° döndürdü: tepki olarak kullanma |
| Tekme | `6867` (0x41E3) | – | DOCUMENTED (export.py). **R3 kaydı:** ayaktaki rakibe bel hizasında; bacak ≈ 9–10. karede uzanır; yerde yatanın **üstünden geçer** (temas görünmez). **R4 kaydı: ≈ 31 kare** (±2); saldıran yerinden kaymaz |
| Ayakta, yerinde darbe tepkisi (R4) | – | sahne ID `23` "hurt" (0x31F3) | Snapshot 1; sahnenin bloğunda, "doubled over" (DOCUMENTED). **R4 testi (kullanıcı):** Austin bu yumruklara tepki vermedi. Darbe tepkisi olarak kullanma (R5'te kullanılmıyor) |
| Yerden kalkış | `2153` (0x2F79), `2158` (0x2F7E) | – | DOCUMENTED (export.py; `native_test` ikili hareketten sonra 2153'ü oynatır). 2153 **M4 kaydında oynadı** (Rock'ın kalkışı) |
| Ringe tırmanma (apron → ring, M4R) | `2122` (0x2F5A); yetenek bitlerine göre `2123`–`2127` | – | KAYNAK (durum 111, `lifted_changed.inc:18528`). **M4R kaydında oynadı: ≈ 39 kare** |
| Kendi hareketinden sonra toparlanma (M4R2) | `2171` (0x2F8B); sonra oyun `2157` (0x2F7D) ile döner | – | KAYNAK (durum 78, `wrestler_state_78_recovering`, lifted.cpp:251054: hareketini bitiren saldıran önce bunu oynar). Austin'in Stunner sonrası kalkışı için. **Oyunda denenmedi** |
| Köşeye çıkma (ring içinden) | `2084`–`2087` (0x2F34–0x2F37) | – | KAYNAK (durum 10, lifted.cpp:238392). Yatay kayma oyunun kodunda: sahnede direğe çıkmaz. Kullanma (aşağıda) |
| Köşe tepesinde bekleme / apron tarafından çıkma / iniş | `2092` / `2093`–`2096` / `2089`, `2090`, `2097`, `2098` | – | KAYNAK (aynı durum). Denenmedi |
| Düşme / yerde | sahne ID 29 (0x3121) / 30 (0x3127) | – | Snapshot 1 (oyunun sahne animasyonları: `do` ile) |
| Duruş / yürüyüş / koşu | `1737` / `1752` / `7523` | – | DOCUMENTED (export.py) |
| Chokeslam | **bilinmiyor** | **bilinmiyor** | Hareket numarası belli (Huge Chokeslam 1520, `mod/NOTES.md`), dosyaları ROM'daki hareket kayıtlarında |
| Ayakta darbe alma, önden (R3) | – | `2565`, **`2567` (R4 kaydı: yumruktan 10 kare sonra başlatıldı, ≈ 22. karede yerde; kullanıcı onayladı)**, `2569`, `2571`, `2573` (0x3115 … 0x311D, hasara göre) | KAYNAK (`hit_reaction_file`, lifted.cpp:190900). Dayanıklılık < 100 ise +14. **R3 kaydı: hepsi yere düşürme tepkisi** — 2567 ayaktaki Austin'i sırtüstü düşürdü (görüldü); yerde yatana oynatılınca onu kaldırıp yeniden düşürür: yalnız son darbede, bir kez |
| Ayakta darbe alma, arkadan (R3) | – | `2566`, `2568`, … (0x3116 …) | KAYNAK (aynı). R3'te yerdeki Austin'e oynatıldı (yanlış kullanım). Ayakta **oyunda denenmedi** |
| Yerde (sırtüstü) darbe alma (R3) | – | `2901` / `2902` / `2903` (0x3265–0x3267: hasar < 11 / 11–30 / ≥ 31) | KAYNAK (durum 99, `wrestler_state_99_lying_man_hit`, lifted.cpp:81705). Yüzüstü: `2904`–`2906`. Bitiş 1 ile tutulursa adam yerde kalır. **R4 kaydında oynadı, kullanıcı beğendi:** 2901 küçük, ≈ 12 kare; 2902 orta (bacaklar kalkar), ≈ 23 kare; 2903 büyük, ≈ 33 kare (±2) |
| ~~Sahnenin yumruğu (dosya olarak, R3)~~ | **`1876` YANLIŞ: 0x2E64**, 0x2E54 değil | – | **Dönüşüm hatası (R3).** 0x2E64 durum 9'un "apron'daki tag ortağı" dosyası (lifted.cpp:74544/74585): **ipi tutar** — R3'te ipi ringin ortasına çekti (§2.5.1, §2.8.12). **Kullanma (R53).** Sahne ID 15 "punch"ın dosyası 0x2E54 = `1860` ise durum 5'in koşarak çarpışma dosyasıdır (lifted.cpp:142678): **yanıltıcı ad**, yumruk değil |
| Kollar havada (dosya olarak) | **`2746`** (0x31CA) | – | Snapshot 1 (sahne ID 17). R3'teki `2762` (0x31DA) **dönüşüm hatasıydı**: başka, bilinmeyen bir dosya. R4'te kullanılmıyor. **Oyunda denenmedi** |
| Yerdeki rakibe stomp (R3, araştırma) | **dosya bilinmiyor** | – | Oyunun hareketi **4510 Stomp** (moveset girişi 222; koşarak 4530, giriş 223; yüzüstü yatana 8080/8090, giriş 210; sırtüstü yatana giriş 209). KAYNAK (`wrestler_state_41_42_stomp_downed_man`: `start_moveset_entry(.., 0xDE/0xDF)`, lifted.cpp:188214) + R1 çökme dökümünde güreşçilerin hareket tabloları. Dosya numarası hareketin `file 0x1F0` tablosunda (`0x8015A700`, yalnız maç kurulurken bellekte): dökümde yok. Bulmak için maç sırasında alınmış bir bellek görüntüsü gerekir |

**Yerde bekletip kaldırma** (M4 demosunun sırası, M4 kaydında oynadı; burada `{"wait"}` yerine sessiz duraklama):

```json
{"raw": "5B000000"}, {"raw": "7E000D00"}, {"raw": "7C000001"}, {"raw": "7C000000"}, {"raw": "7C004318"}, {"raw": "7C004319"}, {"raw": "7C000001"},
{"raw": "5BB40000"},
{"raw": "5B000000"}, {"raw": "7E000C00"}, {"raw": "7C000001"}, {"raw": "7C000000"}, {"raw": "7C000000"}, {"raw": "7C000000"},
{"raw": "5B960000"},
{"raw": "5B000000"}, {"raw": "7E000C00"}, {"raw": "7C000000"}, {"raw": "7C002153"}, {"raw": "7C000001"}, {"raw": "7C000000"},
{"raw": "5B820000"},
{"raw": "5B000000"}, {"raw": "7E000C00"}, {"raw": "7C000000"}, {"raw": "7C000000"}, {"raw": "7C000000"}, {"raw": "7C000000"},
{"raw": "5B060000"},
{"who": "rck", "do": "walk", "mark": 9, "wait": true}, {"raw": "7E000500"}, {"raw": "7C001001"}
```

Sırasıyla:
1. Austin (1) Rock'a (0) Stunner yapar; ikisi de son karede kalır.
2. 180 kare (6 sn) sonra Austin sahneye geri verilir (ayakta durur). M4 kaydı: böyle geç geri verilen Austin ~3,5 sn
   çömelik kaldı → M4R2'de 2171 zinciriyle kaldırılır (aşağıda).
3. 150 kare (5 sn) sonra Rock kalkış animasyonunu oynar (2153).
4. 130 kare sonra Rock geri verilir; `5B060000` (R44c); kalktığı yerde Austin'e döner (TURN, §2.1).

**Animasyon kuralları:**
- **R34:** ANIM ya da MOVE bir güreşçide oynarken, `ANIM güreşçi 0` onu geri verene kadar **o güreşçiyi adlandıran
  hiçbir aktör adımı** yazma (`who` + `do`, `say` ile `who`). Bir aktör komutu oyunun animasyonunu yeniden başlatır
  (`actor_stream_restart`).
- **R35:** Biri animasyondayken `place`, `if` ve anlatıcı balonu (`who`'suz `say`) yazma: derleyici bunlardan sonra
  herkese aktör komutu yazar. Hareketten önce konuşan her güreşçiyi `{"who": X, "do": "stand"}` ile bitir.
  `check.py` bunu denetler.
- **R36 – MOVE'dan önce:** iki güreşçiyi **merkezden merkeze ~74 birim** arayla, yüz yüze koy (ör. x = −40 ve 34; TURN
  1000+n). Alanın gövdesi saldıranın 73,5 birim önünden başlar; başka bir yerde duruyorsa ilk karede oraya sıçrar.
  R9'un 110–120 birimi yalnız konuşma içindir; hareketten önce yaklaştır (WALK).
- **R37:** Yere düşüren hareketlerde alana `bitiş 1` ver: hareket bitince yerde kalır. Kaldırmak (yalnız istenirse) için
  kalkış dosyası 2153 bitiş −1 (kendiliğinden geri verir).
- **R38 (M4R'de düzeltildi):** Süreler sahne karesidir: **30 kare ≈ 1 sn** (M4 kaydı). Eklenti bir dosyanın kaç kare
  sürdüğünü önceden bilmez. Hareketin bitmesini sessiz duraklamayla bekle (R43). M4 kaydı: Stunner'ın saldıran yarısı
  MOVE'dan ≈ 67–75 kare sonra oturuşta biter. M4R kaydı: Austin'i çömelik pozda bırakır.
- **R39:** Geri verilen güreşçinin yeri **gövdesinin bıraktığı yerdir**, POS'taki yer değil. Sonra TURN ve WALK kullan,
  çünkü ikisi de durduğu yerden başlar. POS onu eski yerine ışınlar; POS'u yalnız bir kamera kesmesinde kullan.
- **R40:** Senkron vuruş için iki ayrı ANIM ve gecikme kullan. Örnek: saldırana `5044` gecikme 0, alana `5031`
  gecikme 10–15. Gecikme değeri tahmin, oyunda ayarlanacak.
- **R41:** Kemer hareketler boyunca vücutta kalır. Kemeri **elde tutmak ya da havaya kaldırmak M4'te yok**: kemerin elin
  düğümüne bağlanması gerekir → M4.1.
- **R42:** Sandalye ve diğer objeler M4'te yok → M4.1. Oyun objeyi `item_flags` ile ele bağlar, ama menü tarafı yalnız
  bazı obje havuzlarını yükler. Yüklenmemiş bir havuzdaki obje oyunu çökertebilir (`attach_part_mesh_from_pool`
  denetim yapmaz, KAYNAK). Bilinenler: 7 mikrofon, 28 içecek; sandalyenin numarası bilinmiyor. Mikrofon zaten oyunun
  `mic` animasyonuyla geliyor.

### Hareket sonrası ve animasyon geçişleri (M4R, M4R2)

Yeni komut yok: M4R2, ANIM'e sahne animasyonlarını (1–60), tekrar sayısını (bitiş 2–9, −1…−9), kendiliğinden geri vermeyi
ve zinciri (gecikme −1) ekledi. Hazır bloklar §2.7'de.

| İstenen | Nasıl | Durum |
|---|---|---|
| İki kişilik hareket | MOVE saldıran, alan, iki dosya, bitiş 1 (R36 mesafesiyle, yüz yüze) | M4 ve M4R kayıtlarında oynadı |
| Saldıranı ayağa kaldırmak | ANIM saldıran `2171` bitiş `−1` gecikme `−1`: hareketin saldıran yarısı biter bitmez oyunun toparlanma dosyası bir kez, sonra kendiliğinden sahnenin animasyonu (`stand`) | **Oyunda denenmedi** (M4R'deki −9 görünür bir şey yapmadı) |
| Alanı yerde tutmak | MOVE bitiş 1 ve alanı segment sonuna kadar **hiçbir adımda adlandırmamak** (R45). 0.5.0: beyaz kapanışta da | M4R kaydında yerde kaldı ama kapanışta kalktı → 0.5.0 **oyunda denenmedi** |
| Alanı kaldırmak (yalnız istenirse) | ANIM alan `2153` bitiş `−1` | 2153 M4 kaydında oynadı; −1 denenmedi |
| Taunt, bir kez | ANIM güreşçi `18` bitiş `−1` (her güreşçinin kendi tauntı). `{"do": "taunt"}` + `wait` kullanma (döngü: M4R'de 3 kez) | **Oyunda denenmedi** |
| Taunt türü | 18 `taunt`, 19–21 `taunt 2`–`4`, 24 `win taunt` | Sayılar KAYNAK (derleyici); görünüşleri denenmedi |
| Taunt tekrar sayısı | bitiş `−n` (n kez, sonra geri ver) ya da `n` (n kez, son karede kal), n 1–9 | statik |
| Taunt zamanlaması | gecikme kare (0–600) ya da `−1` (önceki ANIM/MOVE bitince) | statik |
| Taunt sonrası başka animasyon | ikinci ANIM gecikme `−1`; son halka bitiş `−n` ile geri verir | statik |
| Animasyondan animasyona geçiş | Yeni ANIM doğrudan ya da zincirle: eklenti gövdeyi kemiklerin olduğu yerde tutar (ışınlanma yok), oyunun sürücüsü ilk 5 karede yumuşatır | KAYNAK + M4 kaydı |
| Hareketten sonra yürüyüş | geri verildikten sonra (bitiş −n ya da ANIM 0) → `5B060000` (R44c) → WALK (durduğu yerden, R39) | statik |
| Ring köşesine yürüme | WALK köşenin önüne (ör. (180, 90, −180), iplerin içi < 205) | statik |
| Köşeye çıkıp taunt | Desteklenmiyor (aşağıda) → ayakta tek taunt | NOT SUPPORTED (şimdilik) |
| Segment sonuna kadar poz | son ANIM bitiş `1` ya da `n` (son karede kal) ya da MOVE bitiş 1; kapanışta da tutulur | 0.5.0; **oyunda denenmedi** |
| Öbürünün animasyonuna dokunmamak | ANIM/MOVE yalnız adı verilen güreşçiye uygulanır. Tek tehlike, herkese aktör komutu yazan adımlar (R35) | KAYNAK + `check.py` |

**Stunner ve sonrası** (M4R2 demosu, M4R2-9 ve M4R2-10):

```json
{"who": "stv", "do": "walk", "mark": 96, "wait": true},
{"raw": "7E000401"}, {"raw": "7C000034"}, {"raw": "7C000090"}, {"raw": "7D000010"}, {"raw": "7C001000"},
{"who": "stv", "do": "stand"},
{"camera": "two", "on": ["rck", "stv"]},
{"raw": "7E000200"}, {"raw": "7D000050"}, {"raw": "7C000235"}, {"raw": "7D000450"}, {"raw": "7D000050"}, {"raw": "7C000180"}, {"raw": "7D000010"},
{"raw": "5B000000"}, {"raw": "7E000D00"}, {"raw": "7C000001"}, {"raw": "7C000000"}, {"raw": "7C004318"}, {"raw": "7C004319"}, {"raw": "7C000001"},
{"raw": "5B000000"}, {"raw": "7E000A00"}, {"raw": "7C000085"}, {"raw": "7C000000"}, {"raw": "7C000050"},
{"raw": "5B000000"}, {"raw": "7E000A00"}, {"raw": "7C000087"}, {"raw": "7C000000"}, {"raw": "7C000080"},
{"raw": "5B000000"}, {"raw": "7E000C00"}, {"raw": "7C000001"}, {"raw": "7C002171"}, {"raw": "7D000001"}, {"raw": "7D000001"},
{"raw": "5B8C0000"},
{"camera": "two", "on": ["rck", "stv"]},
{"raw": "7E000200"}, {"raw": "7C000020"}, {"raw": "7C000270"}, {"raw": "7D000760"}, {"raw": "7C000020"}, {"raw": "7C000210"}, {"raw": "7D000060"},
{"raw": "5B000000"}, {"raw": "7E000A00"}, {"raw": "7C000082"}, {"raw": "7C000000"}, {"raw": "7C000000"},
{"raw": "5B1E0000"},
{"raw": "5B000000"}, {"raw": "7E000C00"}, {"raw": "7C000001"}, {"raw": "7C000018"}, {"raw": "7D000001"}, {"raw": "7D000001"},
{"raw": "5B000000"}, {"raw": "7E000A00"}, {"raw": "7C000077"}, {"raw": "7C000000"}, {"raw": "7C000015"},
{"raw": "5B780000"}
```

Sırasıyla:
1. Austin (1) Rock'ın (0) 74 birim önüne yürür, ona döner (R36).
2. Kesme: ikili çekim. MOVE: Stunner; ikisi de son karede kalır. Darbe anında tepki 85 (gecikme 50), sonra 87 (80).
3. ANIM 1 `2171` bitiş −1 gecikme −1: Austin'in Stunner yarısı biter bitmez oyunun toparlanma dosyası bir kez, sonra
   kendiliğinden ayakta duruş. `5B8C0000` (140 kare) toplam bekleme.
4. Kesme: geniş çekim; tepki 82; `5B1E0000` (30 kare); ANIM 1 `18` bitiş −1 gecikme −1: Austin'in kendi tauntı bir kez,
   sonra ayakta; tepki 77. **Rock hiç adlandırılmaz:** Stunner'ın son karesinde, kapanış bitene kadar yerde.

**2171 oyunda doğal görünmezse** iki yedek yol (yalnız `7C002171` değişir): (a) `7C002153` (sırt üstünden kalkış;
çömelikten uygun olmayabilir), (b) ANIM bloğunu sil ve yerine `5B5A0000` + ANIM 1 `0`: Austin geri verilir, oyunun
sürücüsü pozu 5 karede ayakta duruşa yumuşatır (hızlı bir geçiş).

**Köşeye çıkma (M4R araştırması, KAYNAK):** oyunun köşeye çıkışı (durum 10, lifted.cpp:238392) dosyaları oynatır (ring
içinden `2084`–`2087`; tür = hareket bayrağı ve yetenek biti; tepede bekleme `2092`; apron tarafından `2093`–`2096`; iniş
`2089`, `2090`, `2097`, `2098`). Ama direğe yatay kaymayı ve yükselmeyi dosya değil oyunun kodu yapar
(`start_placement_slide`); sahnede bu kod çalışmaz, güreşçi zeminde "tırmanır". **Tek bir animasyon dosyası yetmez:**
çıkış dosyası + kayma + yükseklik + tepede bekleme dosyası + taunt + iniş gerekir. Köşe tauntı oyunda hareket 11240
("Taunt 008"); dosyası bilinmiyor ve oyunun güreşçilerinin taunt yuvalarında köşe tauntı yok. → **Şimdilik desteklenmiyor**
(M4R2 demosu tauntı ayakta, olduğu yerde yapar). Yapılabilmesi için eklentiye kayma ve yükseklik eklenmeli (ölçüm ister,
sonraki bir milestone).

**Geçiş kuralları:**
- **R45 – alanı yerde tutmak:** MOVE'a bitiş 1 ver ve segment sonuna kadar alanı adlandırma: ne aktör adımı, ne `say`,
  ne `ANIM 0`, ne `place`, `if` ya da anlatıcı balonu (R34, R35). 0.5.0 onu kapanış (beyaz ekran) boyunca da tutar
  (KAYNAK: kapanış adımı 0x2E her karede sahneyi yeniden çizer ve sahnenin kendi `stand` değerini yazar; M4R'de Rock'ı
  bu kaldırdı). Sahne bitince eklentinin hiçbir etkisi kalmaz; maç her zamanki gibi kurulur.
- **R46 – saldıranı kaldırmak:** saldıranın son karesi (Stunner: çömelik) uzun tutulursa doğal görünmez. MOVE'un hemen
  ardından ANIM saldıran `2171` bitiş −1 gecikme −1 yaz; hareketten sonraki bekleme en az saldıran yarısı + toparlanma
  kadar olsun (Stunner: 140 kare).
- **R47 – geçiş sırası:** geri verildi mi (bitiş −n ya da ANIM 0)? → `5B060000` → WALK/TURN → `{"who": X, "do": "stand"}`
  → konuşma. Taunt için `do` yerine ANIM 18 bitiş −1. Bir güreşçiyi geri vermeden onu adlandıran adım yazma (R34): bitiş
  −n ile kendiliğinden geri verilecekse, adımdan önceki bekleme animasyonların toplamından uzun olmalı.
- **R48 – kesmeler:** Yerdeki güreşçiyi bir kamera kesmesinden sonra da göstermek için yalnız kamera adımı yaz; kamera
  adımı kimseyi adlandırmaz.

**Animasyon numaraları ve doğrulama durumu** (`do` adları sahne animasyonu; sayılar ANIM dosyası):

| Ad / değer | Ne | Durum |
|---|---|---|
| `stand` (2) | Ayakta duruş | **Oyunda doğrulandı** (M1.2–M4) |
| `mic` (3) | Mikrofonla konuşma (ring, sahne) | **Oyunda doğrulandı** (M1.2–M4) |
| `talk` (4) | Konuşma (kulis) | KAYNAK; bu projede denenmedi |
| `walk` (10) / `run` (22) | Yürüme / koşma (WALK ile) | walk **oyunda doğrulandı** (M2–M4); run denenmedi |
| `entrance` (0) | Oyunun tam girişi | **Oyunda doğrulandı** (M3) |
| `tag entrance` (26) | Takım girişi | Denenmedi |
| `taunt`, `taunt 2`–`4`, `win taunt` (18–21, 24) | Güreşçinin kendi tauntları | `taunt` M4R kaydında oynadı (`wait 120` ile 3 kez, döngü). M4R2: ANIM 18 bitiş −1 (bir kez), **oyunda denenmedi** |
| `shout` 5, `point` 6, `interview` 7, `shrug` 8, `rub face` 9, `turn away` 11, `drink` 13, `punch` 15, `fist up` 16, `arms up` 17, `hurt` 23, `hold out mic` 27, `swing` 28, `fall` 29, `down` 30, `get up` 33, `bring it` 41 | Derleyicinin adları | Denenmedi; duygusal tepkiler sonraki bir milestone'da |
| `laugh` (14) | **Gülme değil**: maçtaki sersemleme (çöküyormuş gibi) | KAYNAK + kullanıcının M1 öncesi testi. **Kullanma** |
| ANIM `4318` / `4319` | Stunner saldıran / alan | M4 kaydında oynadı |
| ANIM `2153` | Yerden kalkış | M4 kaydında oynadı |
| ANIM `2122` | Apron → ring tırmanma | M4R kaydında oynadı (≈ 39 kare) |
| ANIM `2171` | Kendi hareketinden sonra toparlanma | Denenmedi (M4R2 demosu) |
| ANIM `−9` | Oyunun bitiş pozuna göre sonraki animasyonu | M4R kaydı: Stunner'dan sonra görünür bir değişiklik yok. Kullanma |
| ANIM `4330`/`4331`, `3381`/`3383`, `3235`/`3237`, `5044`, `5031`, `6867` | Rock Bottom, clothesline, suplex, yumruk, darbe alma, tekme | DOCUMENTED; denenmedi |

**Seyirci tepkisi testi:** `stories/nmu_m4_crowd_test.json` ("NMU M4 CROWD TEST"). Seyirci döngüsünü kısar (MIX 24), sonra
her balonda tek bir tepki çalar: balon açıldıktan 20 kare sonra, oyunun düzeyinde, 69'dan 88'e. Sonuçlar §2.6'da.

### 2.5.1 İpler, saldırı mesafesi ve sıralı darbeler (M4.5 R4)

**İp hatası (R3) – teknik açıklama (KAYNAK + kayıt, KANIT):**

- **Ne görüldü:** İp ringin ortasına doğru uzadı, Triple H ipi çekiyormuş gibi göründü. İlk kez 88,50. saniyede,
  ≈ 90,5. saniyede bitti. Bu aralık, Triple H'nin `ANIM 1876` oynadığı simülasyon kareleriyle (3117–3178) birebir aynı.
- **Neden:** `1876` = 0x2E64, durum 9'un apron'daki tag ortağı dosyası. Benim dönüşüm hatam: 0x2E54 sanılmıştı.
  - Animasyon dosyalarında kare olayları var (`run_animation_frame_events`, lifted.cpp ≈ 31673–31850): 0xC8–0xDB ipleri
    iter, 0xDC ve üstü ipi tutar.
  - `set_rope_holder` (lifted.cpp:36131) ipi, el kemiğinin bulunduğu çeyreğe göre seçer, **mesafe ne olursa olsun**.
  - `pull_ropes_to_holders` tutulan ipi her karede o ele çeker. Ringin ortasındaki bir güreşçi bu yüzden ipi ortaya
    kadar uzatır.
  - İp ancak dosyanın kendi bırakma olayıyla ya da dosya değişince bırakılır (`start_animation_stream` →
    `release_slot_rope_holds`, lifted.cpp:31468). R3'te bu, Triple H geri verildiğinde oldu.
- **Sınıf:** JSON'daki animasyon seçimi. Eklenti ya da fizik hatası değil. İpleri gizlemek, kamerayla saklamak ya da
  ring fiziğini kapatmak gerekmez ve yapılmadı.
- **Mr. Ass'ın iplerin arkasında kalması (R3):** son konumu (−110, −245) iplerin dışındaydı (|z| > 205). JSON hatası.

**Kurallar:**

- **R53 – ringde ip olaylı dosya yok:** Ring içinde yalnız oyunda görülmüş ya da kaynağa göre ayakta, ring içi bir
  durumun dosyasını kullan. Apron, ip, köşe ve tag durumlarının dosyaları (durum 9, 10 vb.) yasak. Bir değeri her
  zaman kaynaktaki onaltılık dosya numarasından çevir (değer = dosya − 10000) ve dönüşümü ikinci kez kontrol et.
  Bütün konumlar iplerin içinde olmalı (|x|, |z| < 205).
- **R54 – saldırı mesafesi ve kök hareketi:**
  - 5044 saldıranı ≈ 62 birim ileri taşır. Saldıranı hedeften **≈ 135** uzağa koy: yumruğun sonunda ≈ 73 kalır.
    74'ten başlayan yumruk (R3) hedefin içine girdi.
  - Dört kişi aynı hedefi çevreliyorsa komşu ikisi yumruk sonunda 73·√2 ≈ 103 aralıkta kalır.
  - Yumruğun ardından saldıran olduğu yerde kalır (geri verme gövdeyi bırakır): geri yürüyüş yok.
  - Düşme yönündeki çizgide (yerdeki gövdenin üstü) kimse durmamalı.
- **R55 – sıralı darbeler:**
  - Aynı anda tek saldıran. Hedefin tepkisi saldırının 10. karesinde başlar (R3 kaydında uzanma ≈ 9–10 kare).
  - Sonraki darbe, önceki tepki bitmeden başlamaz: R4'te iki darbe arası **64 kare** (≈ 2,1 sn).
    Tepki dosyasının gerçek uzunluğu bilinmiyor; tepki daha uzunsa yeni ANIM onu baştan başlatır (`begin` her
    ANIM'de 0. kareden başlar, KAYNAK).
  - Tepki dosyası sırayla:
    - ayakta: yerinde tepki (sahne 23);
    - son darbede: bir kez yere düşürme (2567, bitiş 1);
    - yerde: yalnız yerde darbe dosyaları (2901–2903, bitiş 1).
  - Tepki her zaman bir darbeyle aynı adımda yazılır; darbesiz tepki yok.
  - **R55a – yerde grup saldırısı (M4.5 R5 demosu):**
    - Aralıklar eşit değil (15–29 kare) ve sabit bir sıra yok. Bir saldıranın toparlanması sürerken başkası tekmeye
      başlayabilir: ANIM'ler güreşçi başına ayrı.
    - Austin'in yeni tepkisi, bir öncekinin uzunluğu bitince başlar (2901 ≈ 12, 2902 ≈ 23, 2903 ≈ 33 kare). Austin'de
      tek ANIM vardır; iki tepki aynı anda onu süremez.
    - Aynı saldıran ancak kendi tekmesi bittikten sonra (≥ 31 kare) yeniden tekme atar.
    - Tepkilerin çoğu küçük (2901), arada orta (2902), en sertte büyük (2903).
- **R56 – mesafe denetimi (`check.py`, R4):**
  - Duran iki güreşçi ≥ 100.
  - Biri yürürken yanından geçilen ≥ 75 (DX'in koridoru ve apronu, oyunda onaylı).
  - Aynı yöne bakan, omuz omuza dizilmiş iki güreşçi ≥ 65 (koridorun başındaki DX dizilişi, oyunda onaylı).
  - Bir vuruşun iki tarafı, vuruşun **kendi** karesinden 120 kare önce muaf tutulur. Önceki sürümde iki tarafın
    animasyonu aynı karede başlamazsa çift bütün sahne boyunca muaf kalıyordu: bu hata düzeltildi ve R3'te gizli
    kalan bu üç onaylı yakınlığı açığa çıkardı.

## 2.6 Seyirci sesi kataloğu (M4R)

**Nasıl çalışır (KAYNAK, `play_crowd_cue`, lifted.cpp:33415):** tepki numarası oyunun 16 bitlik tablosundan
(`crowd_cue_sounds`, 0x80048238) bir ses seçer. Tablodaki değer negatifse hiçbir şey çalmaz. Aynı ses zaten çalıyorsa
yeniden başlamaz. CROWD'un düzeyi 0 ise düzey kameranın alanına göredir: 128 / 112 / 80. Tepkiler bir kez çalar;
sürekli uğultu ayrı bir döngüdür (ses 0x57, MIX).

**"11 numaralı ses" = tepki 79.** Seyirci testinde 11. balon (`CUE 79 (11/20)`). Her `{"wait": n}` adımı (oyunun 3 numaralı
efekti) beklediği her karede bu tepkiyi çalar ve bitince yeniden başlatır (lifted.cpp:137305). NMU promolarındaki sürekli
yuhalamanın nedeni budur. **Farklı tepkiler için:** promoda `{"wait": n}` yerine sessiz duraklama (R43) ya da güreşçi
beklemesi kullan ve tepkiyi CROWD ile istediğin anda ver.

**Ölçüm (M4 seyirci testi kaydı, 2026-12-18):** her balonda tek tepki, oyunun düzeyinde, seyirci döngüsü kısık. Kaydın
arka planı dijital sessizlik olduğundan her sesin başı ve sonu net ölçüldü. **Süre:** sesin duyulduğu süre (≈ −60 dBFS
eşiği; tepki balondan ≈ 0,6 sn sonra başlar). **Yoğunluk:** sesin ortalama düzeyi (RMS), bu kayıttaki diğer tepkilere göre:
Yüksek ≥ −18,5 dB, Orta −18,5 … −22 dB, Düşük < −22 dB. **Tür:** yalnız 79 kulakla doğrulandı (kullanıcı). Diğerlerinin
türü **ses analizinden tahmindir** (frekans dengesi, başlama hızı, ritim); soru işaretlidir ve doğrulanmış sayılmaz.

| Audio ID | Tür (Reaction Type) | Açıklama (ölçüm) | Yoğunluk | Süre | Önerilen kullanım (tahmin) | Doğrulama |
|---|---|---|---|---|---|---|
| 69 | Kabaran tezahürat? | Geniş bantlı uğultu; yavaş kabarır (tepe 1,6 sn'de), sonra söner | Orta (−20,4 dB) | 4,35 sn | Bir güreşçinin ringe varışı, önemli açıklamadan önce | Unverified |
| 70 | Tezahürat ya da alkış? | Geniş bant, hızlı başlar (0,4 sn) | Düşük (−22,5) | 4,30 sn | Konuşmalar arası hafif tepki | Unverified |
| 71 | Tezahürat ya da alkış? | Geniş bant, hızlı başlar; 70'ten parlak ve güçlü | Yüksek (−17,5) | 3,60 sn | Popüler güreşçinin girişi, yüz yüze gelme | Unverified |
| 72 | Tezahürat ya da alkış? | Geniş bant, hızlı başlar, parlak | Orta (−20,6) | 4,55 sn | Konuşmalar arası tepki, kemerin gösterilmesi | Unverified |
| 73 | Mırıltı / uğultu? | En koyu seslerden (düşük frekans payı yüksek), yumuşak | Düşük (−23,9) | 3,70 sn | Sessiz gerilim | Unverified |
| 74 | Mırıltı / uğultu? | Koyu, yumuşak, çabuk söner | Düşük (−22,7) | 3,55 sn | Konuşmalar arası alçak tepki | Unverified |
| 75 | – | Balon boyunca (≈ 7 sn) dijital sessizlik | – | – | Kullanma | **Silent in Test** |
| 76 | Alkış (el çırpma)? | En parlak (yüksek frekans), en zayıf, sonuna kadar sürer | Düşük (−25,3) | 4,00 sn | Hafif alkış | Unverified |
| 77 | Alkış? | Parlak, hızlı başlar | Orta (−21,4) | 4,20 sn | Seyirciye taunt | Unverified |
| 78 | "Ooh / aah"? | En tonlu (insan sesi gibi) tepki; yavaş kabarır (1,3 sn) | Düşük (−23,3) | 3,45 sn | Şaşkınlık, beklenmedik gelişme | Unverified |
| **79** | **Yuhalama (boo)** | Tonlu, düşük frekanslı; yavaş kabarır (1,5 sn) | Yüksek (−18,2) | 3,25 sn (`{"wait"}` sürdükçe yeniden) | Seyircinin bir güreşçiyi yuhalaması, heel promosu | **In-Game Verified** (M3 kaydı + kullanıcı: "sürekli yuhalama") |
| 80 | Kısa tepki? | Kısa, ortasında tepe yapar, tonlu | Yüksek (−17,3) | 2,45 sn | Bir sözün hemen ardından | Unverified |
| 81 | Ritmik tezahürat ya da ritmik yuhalama? | En güçlü. 79 gibi düşük frekanslı ve tonlu, ama hızlı başlar ve ≈ 1,3 Hz ritimli | Yüksek (−15,3) | 3,05 sn | Yüz yüze gerilim | Unverified |
| 82 | Uzayan, kabaran uğultu? | Uzun; tepe geç (2,6 sn), sonuna kadar güçlü | Orta (−20,9) | 5,30 sn | Hareket sonrası, segment sonu | Unverified |
| 83 | – | Dijital sessizlik | – | – | Kullanma | **Silent in Test** |
| 84 | – | Dijital sessizlik | – | – | Kullanma | **Silent in Test** |
| 85 | Kısa patlama ("ooh"?) | Çok kısa, hızlı başlar (0,3 sn), düşük frekans payı yüksek | Orta (−20,5) | 1,60 sn | **Saldırıda kullanma (R52):** ilk dinamik demoda Stunner'dan sonra (85 + 87) kullanıcı "hakemin 1-2-3 sayımına eşlik eden seyirci" duydu; kayıtta 85 0,9 sn'lik bir patlama, 87 hemen ardından | Unverified (sayım benzeri olasılık) |
| 86 | Kısa patlama? | 85'e çok benzer | Orta (−19,6) | 1,60 sn | Saldırıda kullanma (R52; 85 ile aynı tür olabilir) | Unverified |
| 87 | Büyük tezahürat (pop)? | En uzun; çok hızlı başlar (0,24 sn), geniş bant | Orta (−20,1) | 5,45 sn | Popüler güreşçinin girişi, büyük hareket, beklenmedik gelen | Unverified |
| 88 | – | Dijital sessizlik | – | – | Kullanma | **Silent in Test** |

**Sessiz numaraların olası nedenleri:**
- *Çok alçak sesle çalmış:* olası değil. Kayıt o balonlar boyunca tam dijital sessizlik; diğer tepkiler aynı ayarla açıkça
  duyuldu.
- *Eklenti tetiklememiş:* olası değil. Bütün numaralar aynı yoldan (CROWD → `play_crowd_cue`) çağrıldı; 74 ve 76 çaldı,
  75 çalmadı.
- *Oyunun tablosunda ses yok (negatif değer) ya da ses bankasında yüklü değil:* en olası neden. Oyunun kodu negatif
  değerde hiçbir şey çalmaz (KAYNAK). Tablo ROM verisinde olduğu için kesinleşmedi: **UNKNOWN** (bir bellek görüntüsüyle
  okunabilir). Başka bir mekânda ya da maçta çalıp çalmadıkları bilinmiyor.

**Diğer sesler ve müzik:**

| Ses | Nasıl | Ne | Doğrulama |
|---|---|---|---|
| Seyirci döngüsü (ses 0x57) | Başlatma: CROWD 0 (R3, §2.4); düzey: MIX ikinci değer | Sürekli kalabalık uğultusu | Düzey **In-Game Verified** (M3.1, bir giriş başlatmıştı); CROWD 0 ile başlatma **denenmedi** |
| Sahne beklemesinin tepkisi (79) | `{"wait": n}` | Yuhalama, bekleme boyunca yeniden | **In-Game Verified** |
| Güreşçinin giriş müziği | MUSIC (§2.2) ya da `entrance` | Oyunun şarkısı ya da klasördeki tema | **In-Game Verified** (M3) |
| Müziğin kısılması ve düzeyi | MUSIC `−1, kare`; MIX ilk değer | | **In-Game Verified** (M3, M3.1) |
| Kulis müziği (şarkı 7) | `{"music": "on"}` / `"off"` | Oyunun kulis müziği | DOCUMENTED |
| Şarkı 0x37 | Ringde `tron` (oyunun Titantron kesmesi, efekt 4) | Bilinmiyor | KAYNAK; sesi UNKNOWN |
| Şarkı 0x3E | `{"effect": 9}` (40 kare sonra) | Bilinmiyor | KAYNAK; sesi UNKNOWN |
| Menü sesleri 0x15 / 0x4A / 0x49 | `{"effect": 0}` (kararmayla) / `1` / `2` | Bilinmiyor | KAYNAK; sesi UNKNOWN |
| Giriş adının sesi (0x48) | Oyunun girişi (isim yazısıyla) | | KAYNAK |

**Durumlara göre öneri (tahmin; türler oyunda doğrulanınca güncellenecek):**

| Durum | Önerilen tepki | Not |
|---|---|---|
| Popüler güreşçinin ringe gelmesi | 87, koridorda 71 | Müzik önce net duyulsun: gecikme 60–90 kare, MIX (§2.4) |
| Önemli açıklama | 69 | Açıklamanın hemen ardından |
| Yuhalama | **79** | Tek doğrulanmış tür |
| Beklenmedik gelen | 78 ya da 85, sonra 87 | |
| Saldırı, darbe | 82, 79 (heel saldırısı) | **85/86/87 kullanma (R52)** |
| Büyük hareket | 78 (an) + 82 | 85+87 M4R demosunda kullanıldı; ilk dinamik demoda Stunner'dan sonra tuş sayımına eşlik eden seyirci gibi duyuldu (kullanıcı) |
| Kemerin gösterilmesi | 86 ya da 72 | |
| Seyirciye taunt | 77 | |
| Yüz yüze | 81 ya da 71 | |
| Konuşmalar arası | 70, 72, 74, 76, 80, 86 dönüşümlü; düzey 60–90 | Aynı tepkiyi art arda kullanma |

CROWD örneği (bir sözün ardından tepki 86, oyunun düzeyinde, hemen):
`{"raw": "5B000000"}, {"raw": "7E000A00"}, {"raw": "7C000086"}, {"raw": "7C000000"}, {"raw": "7C000000"}`.

## 2.7 Hazır tarifler (M4R2)

Her blok tek başına bir sahneye kopyalanabilir (`rck` = 0 numara, `stv` = 1 numara; kendi cast sıranla değiştir). Değerler
onluk: `7C00dddd` artı, `7D00dddd` eksi. Kural numaraları §2.5'te. **Hepsi eklenti 0.5.0 ister; durum: KAYNAK + statik
simülasyon, oyunda denenmedi** (aksi yazmadıkça).

**1. Girişte şampiyonluk kemeri.** BELT oyunun girişinden önce; arada 2 karelik sessiz duraklama (R44e). Kemer giriş, koridor,
ring ve promo boyunca kalır.

```json
{"place": "stage"},
{"raw": "5B000000"}, {"raw": "7E000E00"}, {"raw": "7C000000"}, {"raw": "7C000000"},
{"raw": "5B020000"},
{"who": "rck", "do": "entrance", "wait": true}
```

**2. Kemerin sahneler arasında korunması.** Bir şey yazma: kemer `place` değişimlerinde, kamera kesmelerinde, girişlerde ve
hareketlerde kalır (oyun modeli yeniden kurarken kostüm bitlerinden yeniden takar, §2.5). Kaldırmak için kemer `−1`:

```json
{"raw": "5B000000"}, {"raw": "7E000E00"}, {"raw": "7C000000"}, {"raw": "7D000001"}
```

Sahne bitince kemer baytı eski hâline döner; maçta kemer yok (oyun maç kurulurken siler). Kemeri elde tutmak ya da
havaya kaldırmak yok (M4.1).

**3. Giriş isim etiketi.** Etiketi yalnız oyunun kendi girişi gösterir (§2.3). Konuşanı sustur, sahneye geç, girişi oynat;
`say` ya da `tron` balonu yazma. Etiket istemiyorsan yönetilen giriş (MUSIC + `tron`, §2.3; isim balonda görünür).

```json
{"who": "rck", "do": "stand", "wait": 15},
{"place": "stage"},
{"who": "stv", "do": "entrance", "wait": true}
```

**4. Giriş alanından ringe.** §2.3'teki koridordan ringe bloğu (koridor + FOLLOW, apron kesmesi, ANIM 2122 bitiş −1, takipli
yürüyüş). Rampada yürüyüş yok (NOT SUPPORTED, §2.3).

**5. Yürüyüşte kamera takibi.** Kamera adımından hemen sonra CAM yerine FOLLOW; WALK'tan önce. Kip 0: kamera sabit bir gözden
döner (ör. apron tarafı); varınca CAM ile promo çekimine kes.

```json
{"camera": "close", "on": "rck"},
{"raw": "7E000800"}, {"raw": "7C000000"}, {"raw": "7C000000"}, {"raw": "7C000520"}, {"raw": "7C000255"}, {"raw": "7C000130"}, {"raw": "7C000225"},
{"who": "rck", "do": "walk", "mark": 9, "wait": true},
{"raw": "7E000401"}, {"raw": "7D000040"}, {"raw": "7C000090"}, {"raw": "7D000010"}, {"raw": "7C000180"},
{"camera": "close", "on": "rck"},
{"raw": "7E000200"}, {"raw": "7D000040"}, {"raw": "7C000262"}, {"raw": "7D000310"}, {"raw": "7D000040"}, {"raw": "7C000240"}, {"raw": "7D000010"}
```

Kip 1 (kamera onunla gider; göz = güreşçinin yeri + (60, −340), yükseklik 245):

```json
{"camera": "close", "on": "rck"},
{"raw": "7E000800"}, {"raw": "7C000000"}, {"raw": "7C000001"}, {"raw": "7C000060"}, {"raw": "7C000245"}, {"raw": "7D000340"}, {"raw": "7C000225"}
```

Kadraj kuralları: R20 (yol kadrajın ortadaki %80'inde), bakış y 225 ve yukarısı (balon payı, §5).

**6. İkili hareketten sonra saldıranın kalkması.** MOVE'un hemen ardından ANIM saldıran `2171` bitiş −1 gecikme −1
(R46). Saldıranın hareket yarısı bitince toparlanma bir kez oynar, sonra kendiliğinden ayakta duruş. Alan yerde kalır.

```json
{"raw": "5B000000"}, {"raw": "7E000D00"}, {"raw": "7C000001"}, {"raw": "7C000000"}, {"raw": "7C004318"}, {"raw": "7C004319"}, {"raw": "7C000001"},
{"raw": "5B000000"}, {"raw": "7E000C00"}, {"raw": "7C000001"}, {"raw": "7C002171"}, {"raw": "7D000001"}, {"raw": "7D000001"},
{"raw": "5B8C0000"}
```

**7. Alanın yerde tutulması.** MOVE bitiş `1` (blok 6'daki son `7C000001`) ve segment sonuna kadar alanı **hiçbir adımda
adlandırma** (R45): ne `who` adımı, ne `say`, ne ANIM, ne `place`, `if` ya da anlatıcı balonu. Kamera adımları serbest
(R48). 0.5.0 onu kapanışta da tutar. Kaldırmak yalnız açık bir talimatla: ANIM alan `2153` bitiş −1.

**8. Normal taunt (bir kez).** ANIM güreşçi `18` bitiş −1 (gecikme −1: önceki animasyonu bitince; animasyonu yoksa hemen).
Güreşçinin kendi tauntı bir kez oynar, sonra ayakta duruş. `{"do": "taunt"}` + `wait` döngüde tekrar eder; kullanma.

```json
{"raw": "5B000000"}, {"raw": "7E000C00"}, {"raw": "7C000001"}, {"raw": "7C000018"}, {"raw": "7D000001"}, {"raw": "7D000001"},
{"raw": "5B780000"}
```

`5B780000` (120 kare) tauntın süresinden uzun olmalı; sonra güreşçiyi adlandıran bir adım yazılabilir (R47). Tür: 18
`taunt`, 19–21 `taunt 2`–`4`, 24 `win taunt`.

**9. Köşe tauntı.** Köşeye çıkma **NOT SUPPORTED** (tek dosya yetmez: kayma + yükseklik gerekir, §2.5). Doğrulanabilen yol:
köşenin önüne yürü, ona dön, ayakta bir taunt.

```json
{"who": "stv", "do": "walk", "mark": 96, "wait": true},
{"raw": "7E000401"}, {"raw": "7C000180"}, {"raw": "7C000090"}, {"raw": "7D000180"}, {"raw": "7C000165"},
{"who": "stv", "do": "stand", "wait": 10},
{"raw": "5B000000"}, {"raw": "7E000C00"}, {"raw": "7C000001"}, {"raw": "7C000018"}, {"raw": "7D000001"}, {"raw": "7C000000"},
{"raw": "5B780000"}
```

**10. Taunt tekrar sayısı ve zamanlaması.** Bitiş `−n`: n kez, sonra geri ver; `n`: n kez, son karede kal (n 1–9).
Gecikme: kare (0–600) ya da −1. İki kez `taunt 2`, sonra geri ver:

```json
{"raw": "5B000000"}, {"raw": "7E000C00"}, {"raw": "7C000001"}, {"raw": "7C000019"}, {"raw": "7D000002"}, {"raw": "7C000000"},
{"raw": "5BB40000"}
```

30 kare sonra `win taunt`, bir kez, son karede kalır (segment sonu pozu için):

```json
{"raw": "5B000000"}, {"raw": "7E000C00"}, {"raw": "7C000001"}, {"raw": "7C000024"}, {"raw": "7C000001"}, {"raw": "7C000030"}
```

**11. Taunt sonrasında başka animasyona geçiş.** Zincir: ikinci ANIM gecikme −1 (birincisi bitince, arada kare yok). Son
halka bitiş −n ile geri verir. Taunt bir kez (son karede kal), sonra `taunt 2` bir kez ve geri ver:

```json
{"raw": "5B000000"}, {"raw": "7E000C00"}, {"raw": "7C000001"}, {"raw": "7C000018"}, {"raw": "7C000001"}, {"raw": "7C000000"},
{"raw": "5B000000"}, {"raw": "7E000C00"}, {"raw": "7C000001"}, {"raw": "7C000019"}, {"raw": "7D000001"}, {"raw": "7D000001"},
{"raw": "5BF00000"}
```

Tauntten sonra yürüyüş: geri verildikten sonra (bekleme tauntın süresinden uzun) WALK durduğu yerden başlar.

```json
{"raw": "5B000000"}, {"raw": "7E000C00"}, {"raw": "7C000001"}, {"raw": "7C000018"}, {"raw": "7D000001"}, {"raw": "7C000000"},
{"raw": "5B960000"},
{"who": "stv", "do": "walk", "mark": 96, "wait": true},
{"raw": "7E000401"}, {"raw": "7C000120"}, {"raw": "7C000090"}, {"raw": "7C000060"}, {"raw": "7C001000"}
```

**12. Segment sonuna kadar animasyon durumu.** Son animasyona bitiş `1` (ya da `n`) ver ve o güreşçiyi bir daha adlandırma:
son karede kalır, **beyaz kapanışta da** (0.5.0). Hareket alanı için MOVE bitiş 1 (blok 7), taunt sonu pozu için blok
10'un ikincisi. Bitiş −n ile geri verilen güreşçi sahnenin kendi animasyonuna (son `do`, ör. `stand`) döner ve kapanışta
o animasyonu oynar. Sahne bitince hiçbir şey tutulmaz; maç her zamanki gibi başlar.

## 2.8 Ek güreşçiler: beşinci–sekizinci aktör (M4.5; R2: eklenti 0.6.2 — beş kişilik statik sahne oyunda doğrulandı; R3: 0.6.3)

**Durum: M4.5 (0.6.0) oyunda çöktü. R1 (0.6.1): T0–T2 geçti, T3 çöktü (slot 4'ün el tamponları boştu,
`M45R1_ROOT_CAUSE.md` §13). R2 (0.6.2, 2026-12-19): T0, T3, T4, T5 oyunda GEÇTİ: beş güreşçi aynı sahnede, sabit
yerlerinde. Beş kişilik statik sahne IN-GAME VERIFIED. Ek güreşçinin yürüyüşü, animasyonu, ikili hareketi ve kamera
takibi henüz oyunda görülmedi (dinamik demo, §2.8.11); 6–8 hiç denenmedi.** Üretimde yalnız statik yerleşimi (EXTRA ile
koyma, sabit kalma) kullan; dinamik komutları demo onaylanana kadar deneysel say. İnceleme: `M45R1_ROOT_CAUSE.md`; ilk
araştırma: `M45_ACTOR_CAPACITY_REPORT.md`.

### 2.8.1 Kapasite ve slotlar

- **Sahnede en çok 8 güreşçi:** sahnenin kendi 4'ü (0–3) + eklentinin 4 ek güreşçisi (4–7). R1 testleri
  en çok 5 kullanır (T5). 6–8 kodda var ama **R1'in hedefi değil, oyunda hiç denenmedi** (§2.8.6).
- **0–3:** sahnenin güreşçileri, eskisi gibi: hikâyenin adımlarının (`who`) ilk adlandırma sırası. Derleyicilerin
  sınırı aynen kalır (storyc.py:255 ve arcade_stories.cpp:766: "a scene shows 4 Superstars at most").
- **4–7:** eklentinin güreşçileri. **`cast` listesine yazılmaz, hiçbir `who`/`camera on`/`say who` adımı onları
  adlandıramaz.** Yalnız eklentinin blokları (EXTRA, XWALK, ANIM, MOVE, FOLLOW, MUSIC, yön 1004–1007) onları görür.
  Model slotu = güreşçi numarası (4 → slot 4). Oyunun maç motoru 4–7'ye bu sırada dokunmaz (önyüz: `$gp` = 4).
- **Şema ve derleyici değişikliği yok.** Bloklar sıradan `raw` adımlarıdır; iki 0.87.0 derleyicisi aynı baytları
  üretir (statik denetim). Eklenti yoksa ek güreşçi görünmez, hikâye geri kalanıyla aynen oynar.
- **Superstar numarası:** oyunun numarası (onluk). Örnekler: Mr. Ass 259 (0x103), Triple H 257, X-Pac 258,
  Road Dogg 260, Stone Cold 2. Liste: `mod/stories/_voices.json`.

### 2.8.2 Komutlar

**EXTRA** — `7E000F00` + 7 değer: güreşçi (4–7), Superstar, kostüm (0–3), x, y, z, yön.
- Superstar 1–4095: onu getirir. **R1:** kuyruğa alınır; sahnenin dört güreşçisi yüklendikten sonra karede tek
  oyun çağrısıyla 7 adımda kurulur (statik simülasyonda EXTRA'dan ~24 kare, ≈ 0,8 sn sonra görünür; oyunda süre
  dört güreşçinin yüklenmesine bağlı) (§2.8.3).
- **−1:** oradaki güreşçiyi yeni yere ve yöne koyar (POS/FACE'in karşılığı). Gizlenmişse geri getirir.
- **0:** gider (modeli hemen gizlenir, 2 kare sonra bırakılır).
- Aynı güreşçi zaten oradayken başka bir Superstar verilirse **yok sayılır**: önce 0, sonra yenisi.
- Yön: derece ya da 1000–1007 (o güreşçiye doğru).

**XWALK** — `7E0010nn` + 3·nn + 3 değer: güreşçi (4–7), koş (0/1), nn nokta (x y z), son yön.
- Oyunun yürüyüş/koşu animasyonları (10 / 22) ve hızları (kare başı 4 / 12 birim). Önce noktaya döner, sonra yürür;
  keskin köşede durup döner; son noktada istenen yöne döner (−1: gittiği yön).
- **nn = 00: yerinde dönüş** (TURN'ün karşılığı; ör. `7E001000`, güreşçi, 0, yön).
- Yürüyüşün beklemesi yoktur (sıradan bir `walk` adımı değil): ardından süresi kadar `5Bnn0000` koy
  (mesafe / 4 kare + dönüş için ~20 kare). Yürürken ona ANIM vermek yürüyüşü bitirir.

**Ek güreşçide çalışan diğer komutlar:**

| Komut | Ek güreşçide (4–7) | Not |
|---|---|---|
| POS / FACE | **EXTRA −1** ile | POS/FACE bir aktör adımına bağlı; ek güreşçinin aktör adımı yok |
| WALK / TURN | **XWALK** ile | |
| CAM, GLIDE, ORBIT | Evet (koordinatla) | Kamera bloklarının güreşçi bilgisi yok; ek güreşçinin yerine bakar |
| FOLLOW | **Evet**, güreşçi 4–7 | |
| ANIM | **Evet** (1–60 onun kendi dosyaları; 1737–9458; −9; 0) | 0: duruşa (yürürken yürüyüşe) döner |
| MOVE | **Evet**, saldıran ya da alan 4–7 | Demo C: Mr. Ass (4) → Austin (0) Stunner |
| MUSIC | **Evet**, onun giriş müziği | Klasör teması da (ana modun kuralı) |
| Yön 1004–1007 | **Evet** (POS, FACE, WALK, TURN, EXTRA, XWALK) | |
| BELT | **Hayır** (0–3) | Kemer baytları 4 girişlik dizide (story_cast_belts); dışına yazılmaz |
| Oyunun adımları: `who` + `do`, `camera` + `on`, `say` + `who`, `entrance` | **Hayır** | Derleyici ve önyüz 0–3 |
| Konuşma | Anlatıcı balonu (`say`, `who` yok) + `ANIM ek 4 0` (konuşma), sonra `ANIM ek 0 0` | Balonda adı satırın içinde yaz |

### 2.8.3 Yaşam döngüsü ve temizlik (R1/R2; KAYNAK + statik simülasyon; R2 log'unda T3–T5'te bu sırayla çalıştı)

- **Kurulum (R1):** EXTRA kuyruğa alınır. Sahne en az 2 kare çalıştıktan ve dört güreşçinin her biri yüklendikten
  sonra (yükleme geri sayımı 0, yüklenen = istenen, karenin yükleme kilidi 0x800F6364 boş) her karede **tek** adım:
  1 akış (yığından 2 × 0x80 bayt) · 2 `build_slot_model(slot, 0, 0)` (önyüzün 0–3 için yaptığı yer tutucu kurulum),
  gizli · 3 görünüş ve model: `superstar_packed_looks` → `unpack_costume_looks` → `superstar_size` →
  `copy_actor_looks` → `build_model_from_looks` → `set_slot_loaded_id` (sahne yükleyicisinin çağrıları) ·
  4 `load_actor_moveset` · 5–6 `run_slot_load_step(slot, 0)`, sonra `(slot, 1)` · 7 yerleştirme, duruş animasyonu,
  ilk poz.
- **Adım 1b (R2), 1 ile 2 arasında, kendi karesinde: slotun el tamponları.** Modelin dokularını kuran
  `set_up_model_textures` (ana modun `skel_textures`'ı) 1. aşamanın sonunda `keep_hand_pictures(slot)` çağırır; o, el
  parçalarının resmini slotun dört el girişine kopyalar (`0x804DD860 + slot × 0x50`, girişler 0x14: +4 uzunluk, +0xC ve
  +0x10 tamponlar). Ana modun `hands_frame`'i el pozlarını slotun dört üçlü havuzuyla çizer (`0x804DC660 + slot × 0x90`,
  havuzlar 0x24). `load_hand_meshes` ikisini de yalnız maçın kendi slotları için hazırlar ($gp: dört kişilik hikâyede
  4). Adım 1b ek slot için aynısını yapar: `0x80048468`'deki dört dosyayla `set_entry_picture(giriş, dosya + 1, dosya)`
  ve `allocate_triple_pool(havuz)`; yalnız el meshleri yüklüyse (`0x800484EC` ≠ 0) ve yalnız boş olan girişler için.
  `build_slot_model`'den ve `run_slot_load_step(slot, 1)`'den önce girişler denetlenir: hepsi dolu değilse oyun
  çağrılmaz, kurulum iptal edilir (cc 39). Model bırakılırken adım 1b'nin kurduğu girişler ve havuzlar da bırakılır
  (`free_three_buffers`, `free_triple_pool`), yalnız hâlâ onlarsa. Sonra her kare oyunun `pose_and_light_scene_actor`'ı (sahnenin dördünden sonra). Aynı anda tek ek güreşçi
  kurulur; dört güreşçi 300 karede (10 sn) yüklenmezse EXTRA reddedilir.
- 0.6.0 tek karede maç kurucusunu (`build_slot_model(slot, id, kostüm)`) sahnenin kurulum karesinde çağırıyordu: oyunda
  çöktü.
- **Gider:** EXTRA 0; bir `place` adımı (gizlenir; hemen ardından EXTRA −1 ya da aynı Superstar onu geri getirir);
  sahnenin beyaz kapanışı (ekran 0xB0'ı geçince, 16 karelik kararmanın 12. karesi); önyüz sahneden çıkınca; yeni bir
  sahnenin kuruluşu. Model gizlendikten **2 kare sonra** bırakılır (`free_model_slot` + akışın iki tamponu + R2: el
  tamponları), sahne
  maça geçmeden önce. Oyun slotu kendisi yeniden kurduysa yalnız tamponlar bırakılır.
- Kurulmakta olan bir ek güreşçi sahne biterken **iptal edilir**: kurulmuş parçalar gizlenir ve 2 kare sonra bırakılır.
- **Ön kontroller:** sahnenin 4 girişlik dizilerine (cast, işaret, kostüm, kemer, ekran maskesi) hiç yazılmaz. Geçersiz
  numara (8, 3, Superstar 5000, kostüm 4), olmayan ek güreşçiye −1/XWALK/ANIM/MOVE ve 4–7'ye BELT hiçbir şey yapmaz.
  Yığında 384 KB'tan az boş yer, çizim listesinde/kayıt havuzunda yer yoksa ya da slotun mesh havuzu doluysa EXTRA
  reddedilir (güreşçi gelmez, sahne dört güreşçiyle sürer). **Bir oyun fonksiyonunun içindeki hata yakalanamaz**
  (`M45R1_ROOT_CAUSE.md` §6).
- **Log:** her adımdan önce ve sonra birer satır (§2.8.10).

### 2.8.4 Kamera kuralları (beş kişi)

- Oyunun `camera` adımları (`wide`, `close` + `on`, `two`) yalnız 0–3'ü kadraja alır. **Beş kişilik her çekimi CAM
  (ya da GLIDE/ORBIT/FOLLOW) ile yaz.**
- Beş kişilik geniş çekim: ring ortası (0, 90, 0) çevresinde yarıçap 140–150'de beş kişi için göz (0, 262, −640…−700),
  bakış (0, 232, −10…−30) (Demo A/C). Yan çekim: göz (−640, 262, z), bakış (0, 232, z).
- §4 ve §5'in kuralları aynen: baş tepesi yarım yüksekliğin 0,36'sını geçmez; kamera bir güreşçiye 100 birimden yakın
  olmaz. Beş kişide öndeki güreşçi kameraya yaklaşır: çekimi dıştan (çemberin dışından) al.
- Ek güreşçinin yakın çekimi: göz onun 200 birim önünde, y 253; bakış onun yerinde y 249.

### 2.8.5 Yerleşim kuralları

- Merkezden merkeze **en az 100 birim** (MOVE ve vuruş çiftleri hariç; R9). Beş kişide bir çember ya da yay: yarıçap
  140–150 (Demo A/C), yay 220 (Demo B).
- Vuruş çifti (bir güreşçide ANIM, hemen ardından alanda ANIM): yumruk ~80, tekme ~100 birim (oyunda denenmedi).
- Ek güreşçi yürürken çarpışma denetimi yoktur (oyunun yürüyüşü de yapmaz): yolu boş noktalardan geçir.

### 2.8.6 Bilinen sınırlamalar

- **Kapanış:** ek güreşçi beyaz kapanışın son ~4 karesinde (ekran neredeyse beyazken) kaybolur; sahnenin dördü
  kapanışın sonuna kadar kalır.
- **Başlık / aksesuar (R1):** görünüş sahne yükleyicisinin yolundan; yalnız `set_match_object_model` ve
  `set_actor_belt` yok (4 girişlik diziler). Şapka/maske gibi parçalar farklı görünebilir (OYUN TESTİ GEREKİR).
- **Bellek:** oyunda kaç ek güreşçinin doku ve yığın belleğine sığdığı bilinmiyor. Model katmanında 32 slot, çizim
  listesinde 4800 ve kayıt havuzunda 3372 yer var (KAYNAK); doku belleği ve yığın oyunda ölçülmedi. Ret satırları:
  4513x–4517x (§2.8.10). Ön kontroller çökmeyi önlemeyi amaçlar; önlediği oyunda gösterilmedi.
- **Kemer yok**, oyunun `entrance` girişi yok, kendi balonu yok (anlatıcı balonu).
- Sahnenin `"wait"` ve yürüyüş beklemeleri ek güreşçiyi beklemez: süreyi `5Bnn0000` ile ver.
- Sahne sonrası: R2'nin T3–T5'inde model sahne kararırken bırakıldı (log 45524 → 45534) ve testler geçti. Dinamik bir
  sahneden (yürüyüş, animasyon, ikili hareket) sonra maçın başlaması **dinamik demoda doğrulanacak**.

### 2.8.7 Başarısız ya da reddedilen yollar

- Sahnenin 4 girişlik dizilerini ve derleyicileri 8'e genişletmek: dizilerin arkasında başka değişkenler var
  (bellek bozulması); 93 hikâye ve ana mod etkilenirdi. **Reddedildi.**
- Önyüzün model bırakma fonksiyonuna (free_models_after_front_end, func_800DA388) kanca: 0.87.0'ın derlenmiş
  48 kanca yerinden biri değil. **Yapılamaz**; temizlik eklentinin kendi kare kancasında, kararma sırasında.
- Dekoratif kopya ya da sahte aktör: istenmedi; ek güreşçi gerçek bir modeldir (kendi kaydı, animasyonu, yürüyüşü).
- Ek güreşçiyi sahnenin kendi yükleme fonksiyonuyla (`step_actor_model_load`) kurmak: önyüzün 4 girişlik dizileri
  üzerinden çalışır. 0.6.0 maç yolunu seçti ve oyunda çöktü; **R1** o fonksiyonun içindeki çağrıları, 4 girişlik
  dizilere dokunanlar (`set_actor_belt`, `set_match_object_model`) hariç, aynı sırayla kendisi yapar.
- Tek karede maç kurucusu (`build_slot_model(slot, id, kostüm)`, 0.6.0): **oyunda çöktü** (M4.5 testi).

### 2.8.8 Kopyalanabilir beş kişilik başlangıç (Demo A'dan; T5 aynı dizilişi kullanır — R2'de oyunda doğrulandı)

```json
{"place": "ring"},
{"who": "stv", "do": "stand", "at": 3},
{"raw": "7E000100"}, {"raw": "7C000000"}, {"raw": "7C000090"}, {"raw": "7C000000"}, {"raw": "7C000180"},
{"who": "hhh", "do": "stand", "at": 1},
{"raw": "7E000100"}, {"raw": "7D000121"}, {"raw": "7C000090"}, {"raw": "7D000070"}, {"raw": "7C001000"},
{"who": "xpc", "do": "stand", "at": 2},
{"raw": "7E000100"}, {"raw": "7C000121"}, {"raw": "7C000090"}, {"raw": "7D000070"}, {"raw": "7C001000"},
{"who": "rdd", "do": "stand", "at": 4},
{"raw": "7E000100"}, {"raw": "7D000096"}, {"raw": "7C000090"}, {"raw": "7C000115"}, {"raw": "7C001000"},
{"raw": "5B000000"},
{"raw": "7E000F00"}, {"raw": "7C000004"}, {"raw": "7C000259"}, {"raw": "7C000000"},
{"raw": "7C000096"}, {"raw": "7C000090"}, {"raw": "7C000115"}, {"raw": "7C001000"},
{"camera": "wide"},
{"raw": "7E000200"}, {"raw": "7C000000"}, {"raw": "7C000262"}, {"raw": "7D000640"},
{"raw": "7C000000"}, {"raw": "7C000232"}, {"raw": "7D000010"},
{"raw": "5B5A0000"},
{"say": "Five on screen.", "camera": false}
```
Austin (0) ortada, kameraya dönük (180); Triple H, X-Pac, Road Dogg ve Mr. Ass (EXTRA 4, Superstar 259, kostüm 0,
(96, 90, 115)) çevresinde, hepsi Austin'e dönük (1000). `cast`: `{"stv": [...], "hhh": [...], "xpc": [...], "rdd": [...]}`
— Mr. Ass `cast`'ta yok.

**Ek güreşçi yürür, döner ve Stunner yapar (Demo C'den):**
```json
{"raw": "5B000000"},
{"raw": "7E001001"}, {"raw": "7C000004"}, {"raw": "7C000000"},
{"raw": "7C000000"}, {"raw": "7C000090"}, {"raw": "7C000074"}, {"raw": "7C001000"},
{"raw": "5B320000"},
{"raw": "5B000000"},
{"raw": "7E000D00"}, {"raw": "7C000004"}, {"raw": "7C000000"}, {"raw": "7C004318"}, {"raw": "7C004319"}, {"raw": "7C000001"}
```
XWALK: 4 yürür (koş 0) bir noktaya, (0, 90, 74), sonra Austin'e döner (1000); 50 kare bekle; MOVE: 4 saldırır, 0 alır,
Stunner dosyaları 4318/4319, son karede kal. (Demo C'de araya Austin'in TURN'ü girer.)

**Ek güreşçinin konuşması (Demo B'den):** anlatıcı balonu + konuşma animasyonu, sonra geri verme:
```json
{"raw": "5B000000"},
{"raw": "7E000C00"}, {"raw": "7C000004"}, {"raw": "7C000004"}, {"raw": "7C000000"}, {"raw": "7C000000"},
{"say": "Mr. Ass: Smack your own self.", "camera": false},
{"raw": "5B000000"},
{"raw": "7E000C00"}, {"raw": "7C000004"}, {"raw": "7C000000"}, {"raw": "7C000000"}, {"raw": "7C000000"}
```

### 2.8.9 Cutscene Production Studio için devir notu

- Studio'nun aktör modeli: **0–3** sahne güreşçisi (`cast` + `who`), **4–7** ek güreşçi (Superstar numarası +
  kostüm; `cast`'a yazılmaz). Ek güreşçi için üretilecek bloklar: EXTRA (giriş/yer/yön/çıkış), XWALK (yürüme/dönme),
  ANIM/MOVE/FOLLOW/MUSIC (numara 4–7). POS/FACE/WALK/TURN/BELT ve oyunun adımlarını 4–7 için **üretme**.
- Ek güreşçinin repliği: `say` (who yok, `"camera": false`) + ANIM 4 öncesi/sonrası (§2.8.8).
- Beş kişilik her çekim CAM/GLIDE/ORBIT/FOLLOW; oyunun `camera` adımı yalnız 0–3 içindir.
- Her `place` adımından sonra ek güreşçiyi EXTRA −1 ile yeniden koy (place onu gizler).
- XWALK'tan sonra süre kadar `5Bnn0000` (mesafe/4 kare + ~20).
- Sınırlar: en çok 8; kemer yok; kapanışın son ~4 karesinde görünmez. Oyunda doğrulanana kadar 6–8 kullanma.
- **Üretim standartları (M4.6 R1, bütün segmentler):** her şablon §4.2'nin kapanış bloğuyla biter (tek sabit CAM, ≥ 60
  kare, ardından kamera değiştiren adım yok, kadrosuz `place` yok); görünmesi gereken her güreşçi kadroda tek Superstar
  (R57); şampiyon etiketi BELT'in üçüncü değeriyle (§2.9).
- Doğrulama durumu: **R2'de T5 oyunda geçti: Studio statik ek güreşçi (EXTRA ile yerleştirme, sabit duruş, CAM ile
  beş kişilik çekim) üretebilir.** Dinamik bloklar (XWALK, EXTRA −1, ANIM / MOVE / FOLLOW 4–7) dinamik demo oyunda
  onaylanana kadar deneysel; 6–8 üretme.

### 2.8.10 Kontrol noktaları (R1/R2 log satırları)

Satır: `[heap] first region: F KB free (largest L KB); second: 45ccs KB in use`. `45ccs` bellek değil: `cc` adım, `s`
güreşçi (4–7; sahne için 0). F / L: o anda oyun yığınının boş belleği ve en büyük blok. Satır hemen yazılır: son satır
çökmeden sonra da log'da kalır. Kare başına satır yok.

| cc | Anlamı | cc | Anlamı |
|---|---|---|---|
| 01 | eklenti etkin (oturumun ilk sahnesi) | 20 / 21 | akış açılmadan önce / sonra |
| 02 | ek güreşçili sahne (bu sahnede ilk EXTRA/DIAG) | 22 / 23 | `build_slot_model(slot, 0, 0)` önce / sonra |
| 03 | sahnenin dört güreşçisi yüklendi | 24 / 25 | görünüş + `build_model_from_looks` önce / sonra |
| 04 | kaynaklar: F = kullanılan sahne kaydı, L = kullanılan çizim nesnesi | 26 / 27 | `load_actor_moveset` önce / sonra |
| 05 | DIAG düzeyi (s = düzey) | 28 / 29 | `run_slot_load_step(slot, 0)` önce / sonra |
| 10 | EXTRA alındı | 30 / 31 | `run_slot_load_step(slot, 1)` önce / sonra |
| 11 | kuyruğa alındı | 32 | DIAG 2: kuruldu, gösterilmedi |
| 12 | DIAG 1: yalnız denetlendi | 33 / 34 | ilk poz önce / sonra (gösterildi) |
| 13 | ret: değer aralık dışı, slot dolu ya da başka biri orada | 35 | ilk çizilen kare tamamlandı |
| 14 | ret: yığında yer yok | 50 | gizlendi |
| 15 | ret: kayıt havuzu / çizim listesi dolu | 52 / 53 | `free_model_slot` + akış önce / sonra |
| 16 | ret: akış tamponları ayrılamadı | 54 | slot oyunca yeniden kurulmuş: yalnız akış bırakıldı |
| 17 | ret: dört güreşçi 10 sn'de yüklenmedi | | |
| 18 | iptal: sahne, kurulum bitmeden bitti | | |
| 19 | adım sonucu hatalı (mesh havuzu / kemik çizim nesnesi yok): parçalar bırakıldı | | |
| **R2:** 36 / 37 | adım 1b: slotun el tamponları önce / sonra | **R2:** 38 | el girişi 0'ın tamponu (F) ve havuz 0'ın noktaları (L): değer × 1024 = adres (0: yok) |
| **R2:** 39 | ret: el tamponları eksik; oyun çağrılmadı, kurulum iptal | **R2:** 56 / 57 | adım 1b'nin el tamponları bırakılmadan önce / sonra (52 ile 53 arasında) |

**"Önce" satırı (çift) var, "sonra" satırı (tek) yoksa çökme o çağrının içindedir.** T5'in beklenen dizisi (R2): 45020,
45104, 45114, 45030, 45044, 45204, 45214, 45364, 45374, 45384, 45224 … 45314, 45334, 45344, 45354, (kapanışta) 45504,
45524, 45564, 45574, 45534. T3'te 45314'ten sonra 45324 (DIAG 2: gösterilmedi), kapanışta 45524, 45564, 45574, 45534.

### 2.8.11 Dinamik beş kişilik demo (R3: DX dörde bir saldırı; eklenti 0.6.3)

> R3'ün oyun testi ve onun yerine geçen R4 demosu: §2.8.12. Aşağıdaki R3 tablosu geçmiş kaydıdır.

**İlk dinamik demo (R2 sonrası, 0.6.2) – oyun testi 2026-12-19:** çökme yok, beş güreşçi aynı anda ringde, segment bitti,
maç yüklendi. Kayıt analizi (kare + ses), hataların nedenleri:

| Görülen | Neden | Sınıf |
|---|---|---|
| Koridorda "Shawn Michaels ve X-Pac" | Koridordaki ikili, Triple H rolünün listesindeki yedek **Shawn Michaels** (Triple H kayıtta başka bir rolde, büyük olasılıkla şampiyon) ve ek güreşçi **Mr. Ass**'ti (sarışın, yeşil tayt). Liste rolü, başka rolün tuttuğu güreşçiyi atlar (`story_recast`, mod/src/story.c) | KAYNAK + kayıt (Triple H'nin hangi rolde olduğu: GÜÇLÜ OLASILIK) |
| X-Pac ve Road Dogg ringde beliriyor | Teknik zorunluluk değil, **demonun kurgusu**: ikisi kısa çekimlerde yan apronlardan tırmandı | JSON |
| Mr. Ass bodyslam benzeri hareketi döngüde yapıyor, Austin alıcı değil | `ANIM 4 4 0 0`: değer 4, bitiş 0 = döngü (ANIM 4 0'a kadar). Ek güreşçide 1–60 **onun kendi animasyon tablosunun** sırasıdır (maç hareketleri), sahnenin "talk"ı değil. MOVE eşleşmesi yoktu: tek kişilik bir saldırı dosyası, alıcısız | JSON (doğrulanmamış bir yolun kullanımı) + ek güreşçinin tablosu |
| Stunner'dan sonra Mr. Ass ≈ 2 sn çömelik | MOVE bitiş 1 saldıranı son pozunda tutar; 2171 zinciri ancak sonra ve yavaş | JSON |
| Promo ve saldırı sessiz | Seyirci uğultusu hikâye sahnesinde hiç başlamıyor (§2.4, CROWD 0) | Eklentide eksik özellik → 0.6.3 |
| Stunner'dan sonra "1-2-3 sayımına eşlik eden seyirci" | Tepki 85 (86,0 sn, 0,9 sn patlama) + 87 (87,1 sn'den, 6,8 sn) | Kayıt; tür doğrulanmadı (§2.6, R52) |

**R3 demosu:** `stories/nmu_m45_dx_ambush_dynamic.json` (menüde **"NMU M45 DX ASSAULT"**, aynı dosya adı, canon dışı).
Austin (0), Triple H (1), X-Pac (2), Road Dogg (3) sahnenin kendi güreşçileri, **her rol tek Superstar** (yedek yok);
Mr. Ass ek güreşçi 4 (EXTRA, Superstar 259). Yeni komut yalnız CROWD 0. Statik denetim (iki derleyici, simülasyon, iki
güncelleme sırası) geçti; **oyunda denenmedi**.

| Sıra | Ne olur | Komutlar |
|---|---|---|
| 1 | Uğultu baştan (CROWD 0, 60). Austin'in iki replikli promosu; Mr. Ass koridorun başında, kadraj dışında | CROWD 0, EXTRA |
| 2 | DX müziği promoyu keser: önce müzik, 2 sn sonra yuhalama; Austin koridora döner | MUSIC 1, MIX 160/40, CROWD 79 (60 kare) |
| 3 | **Dördü birden koridorun başında** (sabit çekim); Triple H'nin repliği | POS ×3 (y 0, z 760) |
| 4 | Triple H ve Mr. Ass birlikte yürür (kamera onlarla); sonra X-Pac, sonra Road Dogg | WALK + XWALK aynı anda, FOLLOW |
| 5 | Kesme: dördü ön apron'da, birkaç kare arayla birlikte tırmanır | POS / EXTRA −1, ANIM 2122 bitiş −1 (gecikme 0/4/8/12) |
| 6 | Austin'i dört yandan çevirirler (geniş); Austin her birine döner; müzik kısılır, uğultu tabana döner | XWALK (Austin'in düşme çizgisinin dışından), WALK, TURN 1001–1003, MUSIC −1, MIX −1 60 |
| 7 | Yüz yüze: Triple H (omuz üstü ikili), Austin (yakın) | CAM |
| 8 | Birer adım yaklaşırlar; yumruklar: üç tur (tek tek, daha hızlı, dördü birden); Austin her yumrukta yönüne göre sarsılır | ANIM 5044 / 1876; Austin 5031, 2567, 2565, 2566 (art arda aynı dosya yok); MIX taban 96 |
| 9 | Triple H'nin clothesline'ı Austin'i yere indirir | Kesmede ikisi 74 arayla yüz yüze (POS), MOVE 1→0 3381/3383 bitiş 1, Triple H zincirle geri verilir (`ANIM 1 0 0 −1`) |
| 10 | Yerde: tek tek, ikişer, dördü birden tekme; Austin her darbede yerde sarsılır ve kalkmaz | ANIM 6867; Austin 2901/2902/2903 bitiş 1 (tutulur) |
| 11 | Geri çekilirler; Austin yerde; tauntlar; beşi geniş çekimde; kapanış; sıradan maç (sonuç yazılmadı) | ANIM 18 (yerliler), ANIM 4 2762 (Mr. Ass, dosya), CROWD 79, MIX 72 |

- **Kamera (R3):** yalnız seviyeye yakın çekimler (göz y 275–290, bakış y 230–260; ring dışı uzaklık ≤ 720, M1.2'de doğrulanan
  geniş çekim aralığı). Çevreleme ve final geniş, ilk yumruklar orta, toplu saldırı karşı köşeden, yerde tekme alçak açı.
  Hiçbir çekimde önde duran biri Austin'i kapatmaz; kafa üstleri balon kuralında (§5) her karede.
- **Seyirci:** R49–R52. 79, 82, 69, 78, 71/72/73 kullanıldı; 85/86/87 yok.
- **Kurtarma (R3):** hiçbir saldıran son pozunda tutulmaz. Yumruk ve tekmeler bitiş −1 (oynar, kendiliğinden geri verilir);
  clothesline'dan sonra Triple H zincirle geri verilir. Yalnız Austin bilerek tutulur (yerde kalsın diye).
- **Yerdeki tekme:** 6867 ayaktaki rakibe atılan tekmedir; yerdeki adamın üstünden geçebilir. Oyunun stomp'u (hareket
  4510) dosyası bilinmiyor (§2.5). **Bu demonun en riskli bölümü.**
- **Dört kişi tek alıcıya eş zamanlı MOVE: kullanılmadı.** MOVE iki gövdeyi tek bir başlangıç noktasına bağlar (R36); dört
  ayrı MOVE aynı alıcıyı dört yere çekerdi. Yerine bağımsız ANIM'ler, Austin'in tepkileri 10–12 kare sonra.
- **Kontrol listesi (oyunda):** README a–h.

### 2.8.12 R3/R4 testleri ve R5 demosu (DX saldırısı, yalnız JSON; eklenti 0.6.3 aynen) — R5 OYUNDA ONAYLANDI (2026-12-19)

**R3 oyun testi (2026-12-19; kayıt 146,4 sn, 60 fps + log):** eklenti yüklendi, çökme yok, maç yüklendi. Kullanıcının
onayladığı bölümler: girişten saldırı öncesine kadar (1–8). Kayıt analizi (saniye = video süresi):

| An | Görülen | Neden | Sınıf |
|---|---|---|---|
| 85,55 | Triple H'nin yumruğu (5044) onu ≈ 62 ileri taşıdı, Austin'in içine girdi ("DX birbirine vuruyor") | 74 uzaktan başladı; kök hareketi hesaba katılmadı (R54) | JSON, KANIT |
| 85,89 | Austin ≈ 180° döndü | 5031 tepki olarak dönme içeriyor | JSON (dosya seçimi) |
| 86,62 – 88,09 | 2567 Austin'i düşürdü; 2565 / 2566 yerdeki Austin'i kaldırıp yeniden düşürdü ("tepkiler karışıyor") | 0x3115 serisi düşürme tepkileri; tepkiler 12 kare arayla üst üste | JSON |
| 88,50 – 90,5 | İp ortaya uzadı | `1876` = 0x2E64 (apron'daki tag ortağı, ip tutar) | JSON (dönüşüm hatası), §2.5.1 |
| ≈ 94,5 – 109,5 | Austin çömelik dondu | Clothesline MOVE 3381/3383 bitiş 1 Austin'i 0x3447'nin son karesinde (yarı oturur) tuttu, DX tek tek uzun yürüdü | JSON |
| 109,5 | Austin çömelmeden yatar hâle sıçradı | İlk yerde darbe (2901) tutulan pozun üstüne | JSON |
| Yerde | Ayak gövdenin üstünden geçti; bazı tepkiler tekmeden önce; bir tepki tekmesiz | 6867 ayakta tekme; ikili / dörtlü tekmelerde tek tepki (gecikme 12); `ANIM 0 2902` tekmesiz | JSON + dosya sınırı |
| 119 – 136,5 | Uzun geri yürüyüş, taunt, bekleme; Mr. Ass iplerin dışında | Son konum (−110, −245) iplerin dışında | JSON |

**R4 demosu:** `stories/nmu_m45_dx_ambush_dynamic.json` (menüde yine **"NMU M45 DX ASSAULT"**). 1–8. bölümler R3 ile
adım adım aynı (339 adım; karşılaştırma ile doğrulandı). Yalnız ilk yumruktan sona kadar yeniden yazıldı. İlk
yumruktan segment sonuna ≈ 19 sn (R3: ≈ 55 sn).

| Sıra | Ne olur | Komutlar ve senkron |
|---|---|---|
| 9a | Kesme (Austin'in ön-solu, orta çekim): dördü 15–25 birim geri adım. Austin (0, 0) Triple H'ye dönük | CAM (−475, 275, 399) → (−10, 225, 0); POS: Triple H (0, 135) 180, X-Pac (135, 0) 270, Road Dogg (−135, 0) 90; EXTRA 4 −1 (0, −135) 0; MIX −1 96; CROWD 79 90 |
| 9b | Mr. Ass arkadan, X-Pac sağdan, Road Dogg soldan: tek tek yumruk; Austin her birinde sarsılır | Saldıran `ANIM a 5044 −1 0`; Austin `ANIM 0 23 −1 10` (aynı adım); darbeler arası 64 kare |
| 9c | Road Dogg'un yumruğuyla birlikte Mr. Ass düşme çizgisinden çekilir | `XWALK 4 0 (−60, 90, −140) 1000` (kendi yumruğundan 128 kare sonra: geri verildikten çok sonra; XWALK ANIM'i keser, KAYNAK) |
| 9d | Kesme (Austin'in ön-sağı, 80° fark): Triple H'nin yumruğu Austin'i sırtüstü düşürür, Austin yerde kalır | CAM (310, 275, 537) → (0, 225, 0); CROWD 78 (12), 82 (30); `ANIM 1 5044 −1 0` + `ANIM 0 2567 1 10` (tutulur) |
| 10 | Kesme (yüksek geniş, batı): X-Pac ve Road Dogg yumruk yerlerinden birer küçük adım (≈ 17), Mr. Ass yerinde döner, Triple H ayakucunda. Tek tek tekme; Austin her tekmede yerde sarsılır, kalkmaz | CAM (−599, 470, −160) → (0, 235, 0); MIX −1 100; POS X-Pac (87, −10) 240, Road Dogg (−87, −10) 120; EXTRA 4 −1 (−60, −140) 37; tekme `ANIM a 6867 −1 0` + `ANIM 0 2901/2902/2903 1 10`; tekmeler arası 64 kare |
| 11 | Aynı geniş çekimde (beşi birden): Triple H'nin kendi tauntı bir kez; uğultu tabana; kapanış; sıradan maç | `ANIM 1 18 −1 0`; CROWD 79 80 (6); MIX −1 60 |

- **Sıra (kullanıcının örneğinden farklı):** Mr. Ass → X-Pac → Road Dogg → Triple H.
  - Austin diyalogdan beri Triple H'ye dönük ve öyle kalıyor. Düşürme tepkisi onu sırtüstü, arkaya (−z) düşürür.
  - Örnekteki sıra (Triple H önce, Mr. Ass sonda) arkadan gelen son darbeyle Austin'i Mr. Ass'ın üstüne ya da yüzüstü
    düşürürdü. Bunu önlemek için Austin'in ve DX'in ek dönüş ve yürüyüşleri gerekirdi.
  - Nakavtı lider Triple H yapar.
- **Kamera:** üç çekim (ayakta saldırı, nakavt, yer + final), hepsi Austin'in önünden ya da yanından. Ekranda kişi
  kutularının örtüşmesi ölçüldü:
  - ilk üç yumrukta 0;
  - nakavtta Triple H Austin'in %14'ünü örter (temas anı);
  - yerde ve finalde yerdeki gövde açık, X-Pac'ın %3'ü örtülü.
- **Yer değiştirme:** saldırı başında üç POS + bir EXTRA (15–25 birim), Mr. Ass'ın 95 birimlik tek çekilmesi, yer
  kesmesinde iki küçük POS (≈ 17). Geri yürüyüş yok, kapanışta yürüyüş yok.
- **Mesafeler (statik):** yumruk sonunda komşu saldıranlar 103 aralıkta (R54); yerde tekmeciler gövdenin ortasına
  ≈ 100, birbirine ≥ 120; herkes iplerin içinde.
- **Seyirci (R49–R52 aynen):** uğultu taban 60; saldırıda 96–100'e çıkar; 79 (yuhalama), 78 ve 82 (darbe) eklenir;
  sonra 79 ve tabana dönüş. 85/86/87 yok.
- **Kaldırılanlar:** 1876 (ip), 2762 (yanlış dönüşüm), 5031 (dönme), 2565/2566 (yerde düşürme), clothesline
  MOVE'u (çömelme), saldırı sonrası yürüyüşler, eşzamanlı yumruk ve tekmeler.
- **Sınırlar (OYUN TESTİ GEREKİR):**
  - "hurt" (23) ve 5044'ün gerçek uzunluğu bilinmiyor.
  - 5044'ün ≈ 62 birimlik ileri taşıması bir kayıttan, ±15 doğrulukla ölçüldü.
  - 2567'nin son karesi yatar poz varsayıldı.
  - Yerdeki gövdenin yeri (0, −15…−110) tahmin.
  - 6867 bel hizasında tekme: yerdeki gövdeye gerçek temas gösteremez. Tepki, bacağın uzandığı kareye (10)
    bağlandı. Gerçek stomp dosyası (hareket 4510) maç sırasında alınmış bir bellek görüntüsü gerektirir (§2.5).

**R4 testi (2026-12-19; kayıt 105 sn + log):** çökme yok, temizlik satırları normal (45524 → 45564 → 45574 → 45534).
Kayıttan ölçülenler (±2 kare): Triple H'nin yumruğu ≈ 40 kare; Austin 2567'nin ≈ 22. karesinde yerde; 6867 ≈ 31
kare; 2901 ≈ 12, 2902 ≈ 23, 2903 ≈ 33. Tekmeler 64 kare arayla başladığı için her tekmeden sonra ≈ 1 sn boşluk kaldı
("sırasını bekliyor" görüntüsü).

**R5 demosu (aynı dosya ve menü adı; 1–8. bölümler aynı, 339 adım karşılaştırıldı):** saldırı kesmesinden sona ≈ 11 sn.

| Sıra | Ne olur | Komutlar ve senkron |
|---|---|---|
| 9 | Nakavt çekimine kesme. Triple H 135'e (R4 ile aynı), Mr. Ass düşme çizgisinin dışına (−60, −140); X-Pac ve Road Dogg yerinde (110). 15 kare sonra Triple H'nin tek yumruğu, Austin düşer ve yerde kalır | CAM (310, 275, 537) → (0, 225, 0); POS; EXTRA 4 −1; MIX −1 96; CROWD 79; 78 (12), 82 (30); `ANIM 1 5044 −1 0` + `ANIM 0 2567 1 10` |
| 10 | Yumruktan 40 kare sonra (Austin yere indikten ≈ 9 kare sonra) yüksek geniş çekime kesme. X-Pac ve Road Dogg birer küçük adım, Mr. Ass döner, Triple H ayakucunda. 7 tekme: X-Pac, Road Dogg, Mr. Ass, X-Pac, Triple H, Road Dogg, Mr. Ass; aralar 18, 15, 27, 17, 21, 29 kare | CAM (−599, 470, −160) → (0, 235, 0); MIX −1 100; POS ×2; EXTRA 4 −1; her tekme `ANIM a 6867 −1 0` + `ANIM 0 <tepki> 1 10`; tepkiler 2901, 2901, 2902, 2901, 2901, 2902, 2903; CROWD 82 (8) |
| 11 | R4'ün finali aynen: Triple H'nin tauntı, beşi geniş çekimde, uğultu tabana | `ANIM 1 18 −1 0`; CROWD 79 80 (6); MIX −1 60 |

- Kaldırılanlar: X-Pac, Road Dogg ve Mr. Ass'ın ayakta yumrukları, "hurt" (23), ilk orta çekim, Mr. Ass'ın yürüyüşü
  (artık kesmede yerinde), eşit 64 karelik aralar.
- Simülasyon (statik): yerdeki hiçbir tepki bir öncekinin ölçülen uzunluğundan önce başlamıyor; aynı saldıranın iki
  tekmesi arası ≥ 60 kare.
- Sınırlar (OYUN TESTİ GEREKİR): uzunluklar bir kayıttan ±2 kare. 6867 hâlâ bel hizasında: temas tekmenin 10.
  karesine bağlı. Triple H'nin tekmesi ayaklara, 88 birim uzaktan.

## 2.9 Şampiyonluk giriş etiketi (M4.6; eklenti 0.7.0 — OYUNDA DOĞRULANDI / ONAYLANDI)

**Sorun:** oyunun kendi girişinde (`"do": "entrance"`) alttaki isim etiketi Story Mode'da yalnız adı (ya da lakabı)
gösteriyor; maçtaki girişte adın üstünde unvan satırı ("World Heavyweight Champion" gibi) çıkıyor.

### 2.9.1 Oyunun mekanizması (KAYNAK: lifted.cpp, salt okunur)

- Etiketi `draw_entrance_caption_texts` (func_80107D84, lifted.cpp:118904) çizer; çağıran `draw_entrance_caption`
  (119350), o da `draw_scene_front_layer`'dan. Etiket, giriş sayacı (`entrant_word` 0x80106260, düşük bayt) sıfır
  değilken görünür.
- Önce ad çizilir. Sonra:
  - `title_on_the_line` (0x8055072C) ≥ 0 ise unvan satırı: `entrance_caption_belt_texts[carried_belt(güreşçi, kostüm)]`
    metni, adın 0x10 üstünde. `carried_belt` < 0 ise satır yok.
  - Aksi hâlde lakap (kadro kaydı +0x20), boş değilse adın 0x0E üstünde.
  - Konuk hakem bayrağında (0x200) "Guest Referee" (0xF0EF).
- `carried_belt` (func_80107C08, 118855): `title_on_the_line` ≥ 0 ve `menu_context` (0x800A9578) == 8 (Story) ise sahnenin
  kemer taşıyıcılarına bakar (Superstar 0x800A9984, kostüm 0x80097EB8, unvan 0x80091CB5; 4 giriş): eşleşen girişin
  unvanını döndürür. Taşıyıcı yoksa yalnız unvanın gerçek sahibi için (unvan kaydı 0x800A3EB0 + t × 0x34) döndürür.
- **Story Mode'da neden yok:** sahnelerde `title_on_the_line` = −1 (kullanıcının 0.87.0 RAM dökümleri, LOG). Bu yüzden
  `carried_belt`'e hiç gelinmez, lakap ya da yalnız ad çizilir. Kemer (BELT, `story_cast_belts` 0x800BD5A2 →
  `set_belt_carrier`) modeli ve taşıyıcıyı kurar, unvan satırını açmaz.
- Maç girişi ile farkı: maçta `title_on_the_line` maçın unvanıdır (≥ 0), hikâye sahnesinde değildir. Hikâyenin bir
  unvan maçı olması (`"title"`) bunu sahnede değiştirmez; yalnız maç kurulurken kullanılır.
- `set_belt_carrier` (8010CF04): kemer 0'ı Steve Austin (Superstar 2) için 7'ye, bir yeteneği olan güreşçide 8'e çevirir.
  Etiket tablosunun 7. girişi 0, 8. girişi 0xF5E7: bu iki değer unvan satırında yanlış metin verir (oyunun kendi
  tuhaflığı). M4.6 bunu taşıyıcının unvanını ödünç vererek aşar (aşağıda).

### 2.9.2 Unvan ↔ metin tablosu

`entrance_caption_belt_texts` 0x801254F0 (kullanıcının 0.87.0 RAM dökümü, LOG; metinler oyunun metin tablosundan,
0xF12D = "Beginner" ve 0xF0EF = "Guest Referee" ile çapraz denetlendi):

| Unvan değeri (BELT 3. değer) | Metin no | Etikette çıkan metin (LOG) | `championship` / maç `"title"` adı |
|---|---|---|---|
| 0 | 0xF11B | World Heavyweight Champion | `world` |
| 1 | 0xF11C | Tag Team Champion | `tag` |
| 2 | 0xF11D | Intercontinental Champion | `ic` |
| 3 | 0xF11E | European Champion | `european` |
| 4 | 0xF11F | Hardcore Champion | `hardcore` |
| 5 | 0xF120 | Light Heavyweight Champion | `lightheavy` |
| 6 | 0xF121 | Women's Champion | `womens` |

- Unvan sırası `mod/src/save.c` `title_name[7]` ve derleyicinin `BELTS` listesiyle aynı (KAYNAK).
- **Kemer modeli ≠ unvan varsayılmadı.** Oyunun kendi kuralı: hikâye kadrosunda unvan sahibi `title + 1` ile işaretlenir
  ve bu bayt kemer olarak okunur (`set_up_story_match`, `start_scene_entrance`; KAYNAK); yani 0–6 için kemer değeri =
  unvan değeri. Kemer 0'ın görüntüsü M4R/M4R2'de, kemer 2'ninki M4.6 kaydında görüldü; **kemer 1, 3–6'nın görüntüsü oyunda doğrulanmadı.** Bu yüzden
  BELT'te kemer ve unvan ayrı değerlerdir; biri diğerini değiştirmez.

### 2.9.3 Komut: BELT'in üçüncü değeri

```
7E000E00  güreşçi (0–3)  kemer (0–8, −1)  [unvan (0–6, −1)]
```

- **Unvan verilmezse** (2 değer): eskisi gibi, etiket oyunun kendisi (geriye uyumlu; 0.6.3 hikâyeleri aynen oynar).
- **0–6:** o güreşçinin bu sahnedeki girişinde etiketin üstünde o unvanın metni.
- **−1:** unvan satırı yok (oyunun etiketi; lakap varsa lakap).
- 0–6 dışı (ör. 7): yok sayılır, oyunun etiketi.
- Sahne başına geçerli; her sahne başında sıfırlanır. Aynı güreşçiye sahnede ikinci BELT son değeri koyar.
- Ek güreşçiler (4–7) için yok (BELT 4–7'yi zaten almaz).
- 0.6.3 ve önceki eklentiler üçüncü değeri okumaz; o adım oyunun gözünde zaten bir "seçim testi"dir, yok sayılır.

| Durum | Yazım | Sonuç (statik) |
|---|---|---|
| a) Normal giriş | BELT yok ya da 2 değer | Oyunun etiketi: ad (+ lakap) |
| b) Kemerli şampiyon | `BELT g 0 0` | Kemer 0 + "World Heavyweight Champion" |
| c) Kemersiz şampiyon | `BELT g −1 0` | Kemer yok + "World Heavyweight Champion" (taşıyıcı yalnız etiket süresince ödünç verilir) |
| d) Kemerli, unvansız | `BELT g 0` ya da `BELT g 0 −1` | Kemer 0, etiket oyunun kendisi (M4R2 davranışı) |

### 2.9.4 Uygulama ve güvenlik (KAYNAK: `src/nmu_directing.c`, "championship captions" bölümü)

- Yeni kanca ya da import yok. Etiketi çizen fonksiyonun derlenmiş kanca yeri yok; bu yüzden eklenti değeri
  **çizimin olduğu karenin içinde ödünç verir**: sahne kancasında (giriş adımı 0x2B, `run_entrance_step`'ten hemen önce),
  yalnız şu koşulların hepsi doğruysa:
  - giriş sayacı sıfır değil ve `menu_context` == 8;
  - beyaz kapanış başlamamış (`save_screen_kind` tek değil; kapanış 0xDF'ye yaklaşmamış);
  - girişteki güreşçi/kostüm, BELT'te unvan verilen sahne güreşçisi.
- Ödünç: `title_on_the_line` = unvan; taşıyıcı tablosu o güreşçi için o unvanı vermiyorsa (kemersiz şampiyon ya da
  Austin'in 0 → 7 çevrimi) taşıyıcı girişi 0 = {güreşçi, kostüm, unvan}.
- **Geri verme:** bir sonraki karenin ilk kancasında (`func_80106AB0` girişi) ve sahne kancasının başında; ayrıca sahne
  kurulumunda, kapanışta (0x2E) ve sahne dışında sıfırlanır. Böylece değer başka bir karede, başka bir güreşçide ya da
  maçta hiç görülmez (statik: "BAD title or carriers still lent at a frame's start" denetimi; bu geri verme kaldırılınca
  104 hata, mutasyon testi).
- Kayda, unvan kayıtlarına (0x800A3EB0), şampiyonlara ve `story_cast_belts`'e **yazılmaz**. `title_on_the_line`'ı okuyan
  diğer oyun kodu (maç sonu, unvan verme, menüler, `set_actor_belt`) bu pencerede çalışmaz (KAYNAK).
- Log: ilk ödünçte, sahne başına güreşçi başına bir kez kontrol noktası **45600 + güreşçi** (45600–45603).

### 2.9.5 Örnekler

Kemerli WWF şampiyonu (kemer 0, unvan 0); BELT girişten önce, arada 2 kare (R44e):

```json
{"place": "stage"},
{"raw": "5B000000"}, {"raw": "7E000E00"}, {"raw": "7C000000"}, {"raw": "7C000000"}, {"raw": "7C000000"},
{"raw": "5B020000"},
{"who": "hhh", "do": "entrance", "wait": true}
```

Kemersiz Hardcore şampiyonu (güreşçi 3, kemer −1, unvan 4):

```json
{"raw": "5B000000"}, {"raw": "7E000E00"}, {"raw": "7C000003"}, {"raw": "7D000001"}, {"raw": "7C000004"},
{"raw": "5B020000"},
{"who": "holly", "do": "entrance", "wait": true}
```

Test hikâyesi: `stories/nmu_m46_title_captions.json` (menü **NMU M46 TITLE CAPTIONS**, canon dışı): Triple H (kemer 0 +
World Heavyweight), Chris Jericho (kemer 2 + Intercontinental), Kurt Angle (BELT yok: oyunun etiketi), Hardcore Holly
(kemersiz + Hardcore); sonra §4.2'nin kapanışı (R1: Holly yolun başında, tek sabit CAM, 2 sn) ve normal tekli maç (sonuç
ayarlı değil, unvan maçı değil). R1'den beri her rol tek Superstar (R57); oyuncu bu dördünden biri olmamalı.

### 2.9.6 Sınırlar ve kalan riskler

- Etiketin ilk görünen karesi (saydamlık ≈ %3) ve beyaz kapanışın son ≈ 2 karesi oyunun kendi satırını (lakap ya da
  yok) gösterir: ödünç o karelerde güvenli değil. Pratikte görülmemesi beklenir; kayıtta bakılacak.
- Kemer 1, 3–8'in görüntüsü görülmedi; kemer 2 M4.6 kaydında Jericho'nun omzunda göründü (§2.9.7).
- Etiket süresince oyun girişteki güreşçinin modelini yeniden kurarsa kemer ödünç verilen taşıyıcıyı izleyebilir
  (`set_actor_belt`, yalnız `venue_mode` 3'te; beklenmiyor).
- Lakabı olan bir güreşçide unvan verilince lakap yerine unvan çıkar (oyunun maçtaki davranışı).
- Yönetilen girişte (`tron` balonu) ve ek güreşçilerde etiket yok (değişmedi).

### 2.9.7 M4.6 oyun testi ve R1 düzeltmeleri (2026-12-19)

**Oyun testi (kullanıcı raporu + 47 sn kayıt + log):** eklenti yüklendi, çökme yok, maç normal yüklendi. Etiketler
doğru çıktı: "World Heavyweight Champion" (ilk giriş), "Intercontinental Champion" (Jericho), Kurt Angle'da unvan yok,
"Hardcore Champion" (Holly, kemersiz). Log'da kontrol noktaları 45600, 45601, 45603 (güreşçi 2'de unvan yok: doğru).
**Unvan satırı: IN-GAME VERIFIED.** Kullanıcının bildirdiği üç sorun ve nedenleri:

| Sorun | Neden | Kanıt | Sınıf |
|---|---|---|---|
| İlk girişte Triple H yerine The Rock | Kadroda `"hhh": ["triple_h", "the_rock"]` (liste). Listeli rol, oyuncunun seçtiğini, partneri ve **oyunun seçtiği şampiyonları (rol 2/3)** atlar (`mod/src/story.c` `story_recast` / `role_taken`). Kullanıcının kaydındaki World şampiyonluğu hikâyesinde rol 2 = Triple H: liste The Rock'a geçti | KAYNAK + LOG: kullanıcının 2026-12-18 RAM dökümünde roller `0004 0000 0101 0000 …` (oyuncu Kane, rol 2 = 0x0101 Triple H); aynı dökümde T5'in `["triple_h", "shawn_michaels"]` rolü Shawn Michaels (0x0009) olmuş. Kayıtta oyuncu Kane | JSON (eklenti değil) |
| Jericho'nun kemeri görünmüyor | **Kemer vardı.** Kayıtta 0:16'da (sırtı dönük poz, yeşil/kırmızı ışık) omuz askısı, 0:18–0:21'de sol omzunda altın kemer açıkça görünüyor. Poz sırasında sırtı kameraya dönük ve renkli ışık altında olduğu için gözden kaçabiliyor | Kayıt (kare analizi). KAYNAK: girişte kemeri `set_actor_belt` taşıyıcı tablosundan takar; unvan ödüncü Jericho'da taşıyıcıya dokunmadı (taşıyıcı zaten unvan 2'yi veriyordu) | Hata yok |
| Kapanışta kamera spikerlerin arkasından uzaklaştı | Demo kadrosuz bir `{"place": "ring"}` ile bitiyordu. Kadrosuz `place` hiç kamera komutu üretmez (`storyc.py` `step`: `if acts and cam is not False`); oyun mekânın kendi varsayılan görüntüsünü, kendi kaymasıyla gösterdi | KAYNAK + LOG (son sahne kamerası göz (0, 70, −1800), zemine yakın, uzakta) + kayıt 0:40,5–0:43 | JSON |

Kemer resimleri (`belt_pictures` 0x80052CEC, kullanıcının RAM dökümü, LOG): kemer 0–8 → dosya 0x27, 0x29, 0x2B, 0x2D,
0x2F, 0x35, 0x31, 0x33, 0x37. Her kemerin kendi resmi var. Kemer 0 (Rock, gümüş/beyaz levha) ve kemer 2 (Jericho, altın)
bu kayıtta görüldü; kemer 2'nin gerçekten Intercontinental kemeri olduğunu kullanıcı gözle teyit etmeli. 1, 3–8: görülmedi.

**R1 (yalnız JSON; eklenti 0.7.0 aynen):**
- Her rol tek Superstar: `"hhh": "triple_h"`, `"y2j": "chris_jericho"`, `"kurt": "kurt_angle"`, `"holly": "hardcore_holly"`.
  Tek Superstar'lı rol şampiyon olsa da oynar (DX demosunda Triple H böyle oynadı, R5 onaylı). Oyuncu bu dördünden biri
  olmamalı.
- Girişler ve BELT değerleri aynen.
- Kapanış §4.2'deki standartla: Holly yolun başında (POS 0 0 790 180), M4R2'de onaylanmış yol çekimi tek sabit CAM
  olarak (110, 340, −60) → (0, 128, 790), 60 kare tutulur, kararma bu çekimde olur. Kadrosuz `place` yok.
- Durum: statik denetim geçti (`check.py`: kapanış standardı da). **Oyunda test edildi ve onaylandı (2026-12-19, kullanıcı:
  "testler başarılı"): Triple H ilk girişte, dört etiket doğru, kemersiz Holly, sabit kapanış çekimi, maç normal.**

## 2.10 Backstage mekânları (M5.1; JSON-only, eklenti 0.7.0 aynen — IN-GAME VERIFIED / APPROVED, 2026-12-20)

Eklenti mekâna bağlı değildir (mark tablosu, yürüyüş hedefi, menü kamerası; ring/stage denetimi yok: KAYNAK). Backstage'de
M1–M4.6 komutları çalışır; bilinmeyen, duvarlara ve dekora göre nasıl göründükleridir. Ayrıntılı tablo ve kurallar:
`NMU_BACKSTAGE_LOCATION_LIBRARY.md` (mekân başına mark, kapı, çekim gözü, güvenli konum/yol, ses, sınırlama, doğrulama
durumu) ve `M51_BACKSTAGE_COMPATIBILITY.md` (komut uyumluluğu, statik sonuç).

**Veri:** Snapshot 1 mark tablosu (EVIDENCE) → `data/backstage_geometry.json` (42 mark, 44 çekim gözü); tüm backstage zemini
y = 0. Yön 0° = +z, 90° = +x (mark uzayı; kamera x'i aynalı, §3).

**Üretim:** `tools/gen_m51.py` beş demoyu üretir (elle düzenlenmez): mark'lar ve kamera gözleri yalnız bu veriden; `look_height`
yüzlerin kadrajda ve kafaların balon çizgisinin altında kalmasını çözer. `check.py` beş demoyu iki derleyiciyle, eklenti
modeli ↔ C host testiyle (gerçek mark'lar `host_test.c` `M` satırıyla yüklenir), kapanış standardıyla ve **backstage kamera
bölgesi** denetimiyle (her sabit göz: native göz ≤ 2, ≤ 45 yakın veya native göz→mark bakış hattında) sınar.

**Backstage kuralları (B1–B11; tam metin kütüphane §1):** ring koordinatı/preset'i yok; konum = native mark, iki mark arası
hat ya da ≤ 35 birim uzantı; kamera = native göz bölgesi; `{"wait"}` yasak (79); kapanış K1–K7 ama mekâna özgü sabit CAM, 120 kare;
seyirci sesi zorunlu değil; `CROWD 0` / `{"music":"on"}` backstage'de bilinmiyor.

**Native kapı:** mark'sız `walk` yalnız hall (55→56 çekim 77, 57→58 çekim 83) ve parking lot (70→71 çekim 112, 72→73 114, 74→75
113) için; native çıkış yalnız parking kapı 3. `entrance` backstage'de yok.

**Demolar (bağımsız, canon dışı, kadro ≤ 4):** T1 Hallway (Triple H, Vince), T2 Locker Room (Triple H, X-Pac, Road Dogg, Mr. Ass),
T3 Bar (Bradshaw, Faarooq; `CROWD 0` düzey 14 ve `drink` denemesi), T4 Parking Lot (Austin, Rock; FOLLOW, native kapı 3 çıkışı),
T5 Boiler Room (Mankind, Raven; Stunner MOVE 4318/4319, 2171, alıcı bir daha adlandırılmaz). T6 (beş kişi) ve 6–8 güreşçi yok.

**Ses (R1):** uğultu döngüsü (`CROWD 0`) backstage'de çalışır; kanal sesi doğrusaldır (14 → −63 dBFS, 128 ≈ −44 dBFS tahmini); döngü tavanı 128 olduğundan mekâna özel ambiyans mevcut seslerle yapılamaz; sahnede yürüme/darbe sesi yoktur. Ölçümler, mekân kararları ve öneri: `M51_R1_AUDIO_REPORT.md`, kütüphane §12.

**Onaylandı (2026-12-20, R1):** T1–T5 görsel prodüksiyonu (konumlar, çekimler, yürüyüşler, Vince'in başlangıcı, native kapı, `drink`, FOLLOW, Stunner) ve R1 ses ayarları.
**Hâlâ doğrulanmamış / yok:** T6 ve 6–8 karakter, kullanılmayan kapılar ve ORBIT, mekâna özel ambiyans ve darbe/yürüme sesi (`SOUND` önerisi, onay bekliyor).

## 3. Koordinat sistemi

- Birimler oyunun kendi birimleridir. **y yukarı.** Ring zemini **y = 90**. İplerin içi: |x| ve |z| **205'ten küçük**.
- **Yön (derece):** 0 = +z, 90 = +x, 180 = −z, 270 = −x. Bir noktaya bakmak için
  `yön = atan2(dx, dz)` (derece; dx, dz güreşçiden hedefe).
- **Ekran yönü:** oyunun kendi geniş çekimi −z tarafından (sert kamera) +z'ye (sahne ve Titantron) bakar. Bu
  çekimde **+x ekranın sağındadır.**
- **CAM de aynı koordinatları kullanır.** Oyunun kamerası x'i ters tutar (`frame_scene_shot`, kaynak). Eklenti bunu
  kendisi çevirir. Senin yapman gereken bir şey yok, CAM'i POS ile aynı sistemde yaz.
- Kulis mekânlarının kendi koordinatları vardır; oradaki oyun işaretleri (`nmu-lab/SNAPSHOT_1_FINDINGS.md` §6)
  başlangıç noktasıdır.

### 3.1 Sahne seti (`place stage`, M3)

- Zemin **y = 0** (ringdeki 90 değil). Sahnenin önü **−z** (ringe ve kameraya doğru); 180 = öne bakış.
- Oyunun işaretleri (Snapshot 1): spot 1 = işaret 33 (0, 0, −600), spot 2 = 34 (−40, 0, −640), spot 3 = 35 (40, 0,
  −560), spot 4 = 36 (−40, 0, −640, yön 45), spot 5 = 37 (40, 0, −560, yön 225).
- Sahnenin kenarları ve arkası **bilinmiyor**: güvenli bölge, bu işaretlerin çevresi (z −500 … −660, x −60 … 60).
  Demodaki yürüyüş (0, −500) → (−20, −660); kamera (130, 165, −1100), bakış y 135 (FOLLOW kip 0). Oyunun kendi sahne
  çekimleri de 480–500 birim uzaktan bakar.
- Sahnede kafa üstü y ≈ 178, yüz ≈ 160 (ringdekinden 90 aşağı); §4–§5 kuralları bu yüksekliklerle uygulanır.

**Güreşçi ölçüleri (ölçüm, kesin değil):** boy ~180 birim. Ringde: kafa üstü y ≈ 268, yüz y ≈ 250, göğüs y ≈ 220,
bel y ≈ 195, diz y ≈ 140, ayak y = 90.

## 4. Lens ve kamera mesafesi kuralları

Sahne kamerası **33° dikey görüş açısı, 4:3** (kaynak: `apply_menu_camera`, `menu_camera_fov` = 33). Konudaki görüntü:

- **yükseklik = 0,59 × uzaklık**
- **genişlik = 0,79 × uzaklık**

| Çekim | Konuya uzaklık (yatay) | Göz y | Bakış y | Kadraj |
|---|---|---|---|---|
| Grup geniş (4 kişi, baştan ayağa) | 650–750 | 250–270 | ~215 | dört kişi, ayaklar altta, kafalar balonun altında |
| Orta ikili (two-shot) | 350–400 (ikilinin ortasına) | 260–280 | ~245 | dizlerden yukarı |
| Üst gövde yakın (promo close-up) | 210–230 | 245–255 | ~252 | belden yukarı, yüz ekranın ortasında |

- **Yatay:** grubun kenardan kenara genişliği ekran genişliğinin en fazla %80'i olsun: `uzaklık >= genişlik / 0,63`.
  Demodaki dört kişi ~380 birim → en az 600; demoda 700.
- **İpler:** kamera ring dışındaysa ve iplere 150 birimden yakınsa göz y en az 270 olsun (üst ip yaklaşık y 190–200).
  Daha uzakta (geniş çekim) ipler bacakların önünden geçer; oyunun kendi geniş çekimi de böyledir.
- **Kameranın konumu:** hiçbir güreşçiye 100 birimden yakın olmasın (demoda en yakın: 140). Konuşan kişiyi önden ya da
  önden 20–40° yandan çek, arkadan çekme. Bakış açısını bulmak için: konuşanın baktığı yön ile kameraya doğru yön
  arasındaki açı 0° (tam önden) ile 60° arasında olsun.
- **Oyunun kendi geniş çekimi** (`"camera": "wide"`, CAM'siz): göz (0, 379, −1046). Görünür kayma ~3 sn'de biter
  (M1.2 kaydı). Eski demolar ardından `{"wait": 190}` (~6,3 sn, tepki 79 ile) yazdı; sessiz istiyorsan `5BBE0000`.

## 4.1 Hareketli kameralar (M2)

**GLIDE – iki özel kamera arasında yumuşak hareket.** CAM başlangıcı, GLIDE bitişi verir; başta ve sonda yavaşlayarak
(ease-in/out) `kare sayısı` karede gider, sonra **bitiş konumunda kalır**. Push-in örneği (Rock konuşurken 300 karede
yaklaşma):

```json
{"camera": "close", "on": "rck"},
{"raw": "7E000200"}, {"raw": "7C000105"}, {"raw": "7C000270"}, {"raw": "7D000306"}, {"raw": "7D000060"}, {"raw": "7C000240"}, {"raw": "7D000020"},
{"raw": "7E000600"}, {"raw": "7C000045"}, {"raw": "7C000258"}, {"raw": "7D000202"}, {"raw": "7D000060"}, {"raw": "7C000250"}, {"raw": "7D000020"}, {"raw": "7C000300"},
{"who": "rck", "camera": false, "say": "..."}
```

Pull-out: bitişi uzağa koy. Yatay/dikey hareket: yalnızca göz x'ini ya da y'sini değiştir (bakış noktası da kayarsa
"truck/pedestal", sabit kalırsa "pan/tilt" gibi görünür).

**ORBIT – bir noktanın çevresinde yay.** Göz, merkezin çevresinde `yarıçap` uzaklıkta ve `göz y` yüksekliğinde,
`başlangıç açısı`ndan `bitiş açısı`na gider; hep merkeze bakar. Açı yön gibi ölçülür: **180 = göz sert kamera
tarafında (−z)**, 90 = +x tarafında. Örnek: ikilinin önünde 196°'den 164°'e 360 karede:

```json
{"camera": "two", "on": ["rck", "stv"]},
{"raw": "7E000700"}, {"raw": "7D000005"}, {"raw": "7C000222"}, {"raw": "7D000020"}, {"raw": "7C000580"}, {"raw": "7C000262"}, {"raw": "7C000196"}, {"raw": "7C000164"}, {"raw": "7C000360"}
```

**FOLLOW – güreşçiyi takip.** `kip 0`: kamera (göz x, y, z)'de durur, güreşçiyi kadrajda tutmak için döner (bakış
yüksekliği `bakış y`). `kip 1`: kamera onunla birlikte gider; göz = güreşçinin konumu + (göz x, göz z), yükseklik
göz y. Hafif gecikmeyle (her karede farkın %15'i) izler. Bir sonraki kamera adımına kadar sürer. Örnek (WALK'tan
hemen önce, Austin = 1 numara, kip 0):

```json
{"camera": "close", "on": "stv"},
{"raw": "7E000800"}, {"raw": "7C000001"}, {"raw": "7C000000"}, {"raw": "7D000030"}, {"raw": "7C000264"}, {"raw": "7D000400"}, {"raw": "7C000232"}
```

**Kamera kuralları:**
- **R17:** Bir hareket, bir sonraki kamera adımına kadar sürer; yeni kamera adımı onu keser. `say` adımlarına
  `"camera": false` yaz (R4), yoksa hareketi keser.
- **R18 (M4R'de düzeltildi):** Süreler sahne karesidir: **30 kare ≈ 1 sn** (M4 kaydı: `{"wait": 190}` = 6,26 sn,
  `{"wait": 180}` = 6,0 sn). M1.2'deki "60 kare ≈ 1 sn" tahmini yanlıştı: geniş çekimin görünür kaymasından
  çıkarılmıştı. Yürüyüş 4 birim/kare = 120 birim/sn; TURN 90° ≈ 21 kare ≈ 0,7 sn.
- **R19:** Hareketin **her karesi** §5'in balon kuralına ve §4'ün mesafe kurallarına uysun: başlangıç ve bitiş ayrı ayrı
  hesaplanır (yaklaşırken bakış y'yi yükselt). Kamera kimseye 100 birimden yakın geçmesin.
- **R20:** FOLLOW'da güreşçi ekranda değilse oyunun yedek çekimi oynar. Kip 0'da yolun tamamı kadrajın ortadaki %80'inde
  kalacak bir göz seç (yolun ortasından yaklaşık 400–500 birim).
- **R21:** Yedek (eklenti yoksa): hareketin önündeki kamera adımı, oyunun kendi çekimiyle.

## 4.2 Segment kapanışı — kalıcı kamera standardı (M4.6 R1; bütün NMU segmentleri)

**Neden:** M4.6 testinde demo kadrosuz bir `{"place": "ring"}` ile bitti. Kadrosuz `place` kamera komutu üretmez
(`storyc.py`, KAYNAK); oyun mekânın kendi varsayılan görüntüsünü kendi kaymasıyla gösterdi: kamera zemine yakın,
uzakta (göz (0, 70, −1800), LOG), spiker masasının arkasından geriye kaydı. Eklenti kararma adımında (0x2E) kameraya
dokunmaz; oyun son kamerayı kararma bitene kadar korur (KAYNAK: `nmu_on_scene_stage`; M4R2 ve DX R5 kapanışları oyunda
onaylandı).

**Kurallar:**
- **K1 – son kamera bizim:** sahnenin kamerayı değiştiren son adımı bir kamera adımı + hemen ardından **tek sabit CAM**
  olur. Kapanışta FOLLOW, GLIDE, ORBIT ya da oyunun kendi çekimi (`"camera": "wide"` vb., CAM'siz) kullanılmaz.
- **K2 – ardından kamera değişmez:** son CAM'den sonra `place`, `say`, `entrance`, `walk`, `tron`, `commentary`, `narrate`,
  kamera adımı ya da kamera bloğu yok. ANIM, CROWD, MIX ve `5Bnn0000` serbest.
- **K3 – tut:** son CAM'den sonra en az **60 kare** (2 sn) sessiz duraklama (`5Bnn0000`); kararma da bu çekimde olur.
- **K4 – kadrosuz `place` yok:** kapanış dahil hiçbir yerde kadrosuz `place` ardından kamera adımı olmadan bırakılmaz.
- **K5 – yalnız onaylı çekimler:** kapanış çekimi oyunda görülmüş çekimlerden seçilir ya da §4'ün kurallarına uyar
  (kimseye 100'den yakın değil, ring dışında iplere yakınsa göz y ≥ 270, arena kenarına, seyirciye ve spiker masasına
  doğru gitmeyen bir göz). Kamera kimsenin, seyircinin ya da arena geometrisinin içinden geçmez; kapanışta hareket yok.
- **K6 – maça devir:** sahnenin son adımı K3'ün duraklamasıdır; ardından oyun kendi geçişiyle (kararma, kural sayfası,
  maç girişi) devam eder. Kapanıştan sonra adım ekleme.
- **K7 – denetim:** `tools/check.py` "the camera ending standard" bu kuralları (K1–K3) M4R2, DX ve M4.6 demolarında
  denetler.

**Onaylı kapanış çekimleri (oyunda görüldü):**

| Çekim | Göz → bakış | Nerede görüldü |
|---|---|---|
| Ringde beş kişi geniş (yüksek) | (−599, 470, −160) → (0, 235, 0), DX R5'in son CAM'i | M4.5 R5, onaylı |
| Yolun başındaki güreşçi, ringin üstünden | (110, 340, −60) → (0, 128, 790); güreşçi POS 0 0 790 180 | M4R2'de FOLLOW'un ilk karesi; **M4.6 R1'de kapanış olarak onaylandı** |
| Ringde dört kişi geniş | §7.1 dizilişi + §4'ün grup geniş değerleriyle hesaplanan CAM | Hesap: M1.2'de dizilişler ve CAM ölçeği doğrulandı; kapanış olarak denenmedi |

**Kopyalanabilir kapanış (yolun başında tek güreşçi, `holly` = 3 numara):**

```json
{"place": "ring"},
{"who": "holly", "do": "stand", "at": 3},
{"raw": "7E000100"}, {"raw": "7C000000"}, {"raw": "7C000000"}, {"raw": "7C000790"}, {"raw": "7C000180"},
{"camera": "close", "on": "holly"},
{"raw": "7E000200"}, {"raw": "7C000110"}, {"raw": "7C000340"}, {"raw": "7D000060"}, {"raw": "7C000000"}, {"raw": "7C000128"}, {"raw": "7C000790"},
{"raw": "5B3C0000"}
```

## 5. Konuşma balonu kuralları

Ölçüm (M1.2 kaydı, 1280×960): balon ekranın **üstünden %10–%23** arasını kaplar, gölgesiyle **%7–%25**, kuyruğu
**%27**'ye iner. Genişliği metnin en uzun satırına bağlıdır: ~34 karakterlik satırda ekranın %23–%77'si; daha uzun
satırda neredeyse tam genişlik. **Her yüz ve kafa üstü ekranın üstünden en az %33 aşağıda olmalı.**

**Hızlı kural (kafa üstü balonun altında kalsın):**

```
bakış y  >=  268 − uzaklık / 10
```

Örnekler: uzaklık 700 → bakış y ≥ 198 (demoda 215); 330 → ≥ 235 (demoda 245); 220 → ≥ 246 (demoda 252).

**Ayaklar da görünsün istersen** (geniş çekim): `bakış y <= 90 + 0,27 × uzaklık` (700'de ≤ 279).

Bu formül yaklaşıktır (kamera neredeyse yatay bakarken). Gerekirse kamerayı biraz uzaklaştır ve bakış noktasını yükselt: güreşçiler kadrajda aşağı iner, balonun altına
kalır. Bu, televizyondaki "üst bant boş" kompozisyonudur.

## 6. Konuşmacı ve dinleyici animasyon kuralları

Derleyicinin davranışı (`mod/gen/storyc.py`, `frame()`, KAYNAK):

1. `{"who": X, "say": ...}` X'e konuşma animasyonu verir: ring ve sahne mekânlarında `mic` (3), kulis
   mekânlarında `talk` (4). `"do"` verilirse onu kullanır.
2. Konuşmacı değişince **bir önceki konuşmacı `stand`'e döner**, ama yalnızca `mic` ya da `talk` yapıyorsa.
3. Bir aktör adımı (`{"who": X, "do": ...}`) animasyonu o adıma kadar sürdürür.

**Bundan çıkan kurallar:**
- **K1:** Sahneye herkesi `"do": "stand"` ile koy. `mic` bir konuşma animasyonudur; `mic` ile konan kişi konuşmasa
  da konuşuyormuş gibi görünür (M1.2'deki Vince sorunu).
- **K2:** Konuşmacının son repliğinden sonra onu açıkça `stand`'e döndür: `{"who": "vin", "do": "stand"}`. Aksi
  hâlde bir sonraki konuşmacıya kadar (ya da sahne sonuna kadar) konuşma animasyonunda kalır.
- **K3:** Konuşmacısız balon (`{"say": "..."}`, `who` yok) kimsenin animasyonunu değiştirmez. Öncesinde son
  konuşmacıyı `stand`'e döndür.
- **K4:** `say` adımına `"do"` ile tepki/vurgu animasyonu verirsen (`point`, `shout` …) kural 2 onu sıfırlamaz;
  repliğin ardından `{"who": X, "do": "stand"}` ekle.
- **K5:** Bunların hepsi aynı işarette olduğu için POS/FACE ile verilen konum ve yön korunur (R2). Aktör adımında
  `at` verme (ya da aynı `at`'ı ver).
- **K6:** Konuşmacı değişiminde güreşçiler yerinde kalır. Dönmesi gereken varsa (dinleyici konuşana dönsün) FACE'i
  kamera kesmesinin arkasına koy (R9).
- **K7 – tepki animasyonları:** belgelenmiş adlar `shrug`, `rub face`, `turn away`, `point`, `shout`, `fist up`,
  `arms up`, `bring it`, `hurt`. Görünümleri oyunda henüz doğrulanmadı. **`laugh` kullanma:** 14 numaralı animasyon
  gülme değil, maçtaki "hamleden sonra sersemleme" animasyonudur (çöküyormuş gibi görünür; KAYNAK). Tepkiden sonra
  `stand`'e döndür.
- **K8:** Mikrofon, animasyonla birlikte gelir: `stand`'e dönen kişinin elindeki mikrofon kaybolur. Bu oyunun kendi
  hikâyelerinde de böyledir.

## 7. Çalışan JSON örnekleri

### 7.1 Konum, yön ve özel kamera (M1.2'de oyunda doğrulandı)

```json
{"place": "ring"},
{"who": "vin", "do": "stand", "at": 1},
{"raw": "7E000100"}, {"raw": "7D000150"}, {"raw": "7C000090"}, {"raw": "7D000040"}, {"raw": "7C000078"},
{"who": "stv", "do": "stand", "at": 2},
{"raw": "7E000100"}, {"raw": "7D000040"}, {"raw": "7C000090"}, {"raw": "7C000055"}, {"raw": "7C000229"},
{"camera": "wide"}, {"wait": 190},
{"who": "vin", "camera": false, "say": "Line one\nline two."}
```

Vince (−150, 90, −40) yönü 78°, Austin (−40, 90, 55) yönü 229°: birbirlerine bakarlar. M1.2'de Vince ilk anda
`mic` ile konmuştu; bu örnek K1'e göre `stand` kullanır.

### 7.2 Balon kurallarına uygun üç özel çekim (M1.2b; statik, oyunda denenmedi)

```json
{"camera": "wide"},
{"raw": "7E000200"}, {"raw": "7D000010"}, {"raw": "7C000260"}, {"raw": "7D000700"},
{"raw": "7C000010"}, {"raw": "7C000215"}, {"raw": "7D000010"},
{"who": "vin", "camera": false, "say": "Group wide: eye (-10,260,-700), look (10,215,-10)."},

{"camera": "two", "on": ["vin", "stv"]},
{"raw": "7E000200"}, {"raw": "7C000068"}, {"raw": "7C000270"}, {"raw": "7D000322"},
{"raw": "7D000100"}, {"raw": "7C000245"}, {"raw": "7D000010"},
{"who": "stv", "camera": false, "say": "Two-shot: eye (68,270,-322), look (-100,245,-10)."},

{"camera": "close", "on": "vin"},
{"raw": "7E000200"}, {"raw": "7C000049"}, {"raw": "7C000250"}, {"raw": "7D000133"},
{"raw": "7D000150"}, {"raw": "7C000252"}, {"raw": "7D000040"},
{"who": "vin", "camera": false, "say": "Close-up: eye (49,250,-133), look (-150,252,-40)."}
```

### 7.3 Konuşmacı sırası (K1–K3)

```json
{"who": "vin", "camera": false, "say": "Vince talks (mic)."},
{"who": "stv", "camera": false, "say": "Austin talks; Vince is back to stand."},
{"who": "vin", "camera": false, "say": "Vince talks; Austin is back to stand."},
{"who": "vin", "do": "stand"},
{"say": "A bubble with no speaker: everybody stands."}
```

### 7.4 Kesmede dönüş (FACE; statik, oyunda denenmedi)

```json
{"camera": "close", "on": "stv"},
{"who": "vin", "do": "stand"},
{"raw": "7E000300"}, {"raw": "7C000045"}
```

Vince kamera kesmesiyle aynı anda 45°'ye döner; konumu POS'taki gibi kalır (R3).

### 7.5 Promo ve seyirci tepkileri (M4R; M4R kaydında oynadı)

```json
{"camera": "close", "on": "rck"},
{"raw": "7E000200"}, {"raw": "7D000040"}, {"raw": "7C000262"}, {"raw": "7D000310"}, {"raw": "7D000040"}, {"raw": "7C000240"}, {"raw": "7D000010"},
{"who": "rck", "camera": false, "say": "M4R-2  Finally... The Rock has\ncome back to the People's ring!"},
{"raw": "5B000000"}, {"raw": "7E000A00"}, {"raw": "7C000087"}, {"raw": "7C000000"}, {"raw": "7C000000"},
{"who": "rck", "camera": false, "say": "M4R-3  And this belt says The\nRock is the People's Champion!"},
{"raw": "5B000000"}, {"raw": "7E000A00"}, {"raw": "7C000086"}, {"raw": "7C000000"}, {"raw": "7C000000"},
{"who": "rck", "camera": false, "say": "M4R-4  Stone Cold? The Rock says\nAustin is finished. Finished!"},
{"who": "rck", "do": "stand"},
{"raw": "5B000000"}, {"raw": "7E000A00"}, {"raw": "7C000079"}, {"raw": "7C000000"}, {"raw": "7C000000"},
{"who": "rck", "do": "stand", "wait": 75}
```

Her sözün ardından farklı bir tepki (87, 86), son sözden sonra konuşan susar ve 79 (yuhalama) çalar. Tepkiler bir
sonraki balonun altında sürer. Hiç `{"wait"}` yok.

### 7.6 Tam demolar

- **M5.1 backstage demoları (eklenti 0.7.0 aynen, canon dışı, bağımsız; IN-GAME VERIFIED / APPROVED, 2026-12-20, R1 sesiyle):** `nmu_m51_t1_hallway.json`
  ("NMU M51 T1 - HALLWAY"), `nmu_m51_t2_locker_room.json` (T2), `nmu_m51_t3_bar.json` (T3), `nmu_m51_t4_parking_lot.json` (T4),
  `nmu_m51_t5_boiler_room.json` (T5). `tools/gen_m51.py` üretir; §2.10, kütüphane §9 örnekler.
- **M4.5 R1 tanı testleri** (R1'de yazıldı, R2'de değişmeden 0.6.2 ile oynanır; diyalogsuz, sabit geniş çekim; R1
  sonucu: T1, T2 geçti, T3 çöktü; R2 sırası T0, T3, T4, T5; beklenen log: `M45R1_ROOT_CAUSE.md` §8, §13): `nmu_m45r1_t1_four_native.json` (dört yerli, EXTRA yok), `nmu_m45r1_t2_extra_check.json`
  (DIAG 1 + EXTRA: yalnız denetim), `nmu_m45r1_t3_extra_hidden.json` (DIAG 2 + EXTRA: kurulur, gösterilmez),
  `nmu_m45r1_t4_one_plus_extra.json` (Austin + Mr. Ass), `nmu_m45r1_t5_five_static.json` (Demo A'nın beş kişilik
  dizilişi, ~10 sn, hareketsiz).
- **M4.5 dinamik demo, R3** (eklenti 0.6.3, oyunda denenmedi): `nmu-lab/directing/stories/nmu_m45_dx_ambush_dynamic.json`
  ("NMU M45 DX ASSAULT"): DX'in dörde bir saldırısı, §2.8.11. İlk sürümü ("NMU M45 DX DYNAMIC", oyunda çökmeden bitti):
  git geçmişinde, commit `52546a0`.
- **M4.5 demoları — BEKLEMEDE** (`stories/on_hold/`, kurulmaz; 0.6.0 ile oyunda çöktü; yerlerini dinamik demo aldı):
  - `nmu-lab/directing/stories/on_hold/nmu_m45_a_visibility.json` ("NMU M45 A FIVE VISIBLE"): beş kişi bir çemberde (Austin
    ortada; Mr. Ass EXTRA 4), önden ve yandan geniş çekim, her birinin ayrı yönü (FACE ve EXTRA −1), sonra hepsi Austin'e.
  - `nmu_m45_b_directing.json` ("NMU M45 B FIVE DIRECTED"): bir yayda beş kişi; sırayla her biri: orta çekim, kesmede
    kameraya dönüş, 50 birim yürüyüş, kendi tauntı (ANIM 18 bitiş −1), yakın çekim ve replik, yerine dönüş. Mr. Ass aynı
    şeyi eklentinin bloklarıyla: EXTRA −1, XWALK + FOLLOW 4, ORBIT altında taunt, CAM + GLIDE altında anlatıcı balonu ve
    ANIM 4 (konuşma), XWALK 0 nokta (dönüş). Sonda beşi birden kameraya döner.
  - `nmu_m45_c_dx_ambush.json` ("NMU M45 C DX AMBUSH"): D-Generation X Austin'i çevirir; Triple H ve Austin'in
    replikleri; Triple H yumruk (5044), Road Dogg yumruk, X-Pac tekme (6867), her vuruşta Austin 5031 ile sarsılır; Mr. Ass
    (EXTRA 4) yürür ve Austin'e Stunner yapar (MOVE 4→0, 4318/4319), sonra 2171 ile kalkar; Austin yerde kalır, Triple H
    tauntı, son geniş çekim.
- `nmu-lab/directing/stories/nmu_m1_directing_demo.json` (**M4R2**, şu anki, canon dışı, menüde "NMU M4R2 DIRECTING
  DEMO"): The Rock'ın oyunun kendi girişi (kemer girişten itibaren, isim etiketi), koridordan ringe (FOLLOW, apron kesmesi,
  ANIM 2122 bitiş −1, takipli yürüyüş), promo çekimi ve seyirci tepkileri, Austin'in oyunun kendi girişiyle kesinti (alt
  isim etiketi, balon yok), tepki çekimi, koridordan ringe, yüz yüze diyalog, Stunner (MOVE), Austin 2171 zinciriyle
  kalkar, Rock yerde kalır (kapanış dahil), geniş çekim, Austin olduğu yerde bir kez taunt (ANIM 18 bitiş −1), son.
  §2.3, §2.5 ve §2.7 bu demodan. Kod adları M4R2-2 … M4R2-8 balonlarda; M4R2-1, -5, -9, -10 balonsuz bölümler.
- M4R demosu (oyunda test edildi, 2026-12-18; sorunlar M4R2'de düzeltildi): git geçmişinde, commit `b266aa3`.
- `nmu-lab/directing/stories/nmu_m4_crowd_test.json`: seyirci tepkileri 69–88, tek tek (§2.6).
- M4 demosu (oyunda test edildi; Rock ringde başlar, Stunner, Rock kalkar): git geçmişinde, commit `6cf479e`.
- M3.1 demosu (oyunda doğrulandı): git geçmişinde, commit `d41d2b2`. Ses dengesiyle M3 demosu:
  Vince'in oyunun kendi girişi, ringde müziğin kısılması ve push-in promo, Austin'in müziğiyle kesinti (MIX + CROWD +
  sessiz beklemeler), tepki çekimi + TURN, sahnede `tron` ve yürüyüş, ringde yürüyüş, ikili çekim, müziğin kısılması,
  diyalog. §2.2–§2.4 bu demodan.
- M3 demosu (sesli kayıtla oyunda olumlu test edildi): git geçmişinde, commit `8cb4016`.
- M2 demosu (iki kişilik ring; §2.1 ve §4.1 örnekleri, oyunda doğrulandı): git geçmişinde, commit `5df54e4`.
- M1.2b demosu (dört kişi, beş çekim): git geçmişinde, commit `409e7e7`.

## 8. Henüz yok (sonraki milestone'lar)

Aynı anda birden çok yürüyüş; yükseklik değişen yollar (zemin → apron, rampa ve sahne zemini: yükseklik verisi sahnede
yok, §2.3); kesintisiz sahne → rampa → ring yürüyüşü; köşeye çıkma ve köşede taunt (yatay kayma ve yükseklik, §2.5); oyunun
girişinde isim etiketini kapatma ve yönetilen girişte etiket (etiket oyunun giriş kodunda, §2.3); tema
dosyasının ses düzeyi (M4.6: giriş etiketine unvan satırı eklendi, §2.9; etiketi kapatmak hâlâ yok); seyirci tepkilerinin kesin türleri (yalnız 79 kesin, §2.6); oyunun kendi girişinde özel kamera;
4'ten fazla kişinin dinamik kullanımı ve 6–8 (M4.5: beş kişilik statik sahne R2'de oyunda doğrulandı, §2.8; ek
güreşçiye kemer, oyunun girişi ve kendi balonu yok); yeni mekânlar; yeni animasyon dosyaları. M4.1: kemeri elde tutma ve havaya kaldırma, sandalye ve diğer
objeler (güvenli bir obje kataloğu testiyle), Chokeslam gibi dosyası bilinmeyen hareketler. Duygusal tepki animasyonları
(şaşırma, öfke, alay, alkış) sonraki bir milestone'da. Yol haritası: `nmu-lab/RESEARCH_REPORT.md` §7.
