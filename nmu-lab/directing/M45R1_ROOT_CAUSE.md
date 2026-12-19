# M4.5 Revision 1 — Çökme incelemesi (kök neden raporu)

Ultimate No Mercy 0.87.0. NMU Directing 0.6.0 (M4.5, `fe45bf9`) → 0.6.1 (M4.5 Revision 1, tanı / diagnostic build) →
0.6.2 (M4.5 Revision 2; T3 çökmesinin nedeni ve düzeltmesi: **§13**; oyun testi: T0, T3, T4, T5 geçti, **§14**).
Dal: `claude/peaceful-einstein-p3z5tg`. Etiketler: KAYNAK (SOURCE VERIFIED), LOG (kullanıcının log/video kaydı),
STATİK (simülasyon), OYUN TESTİ GEREKİR, BİLİNMİYOR.

| Aşama | Durum |
|---|---|
| M4 Revision 2 (`ab2c9b0`, eklenti 0.5.0) | ONAYLANDI / OYUNDA DOĞRULANDI |
| M4.5 (`fe45bf9`, eklenti 0.6.0) | OYUN TESTİNDE BAŞARISIZ (üç demo: beyaz ekran, çökme) |
| M4.5 Revision 1 (eklenti 0.6.1, `6a08018`) | OYUNDA TEST EDİLDİ (2026-12-18): T0, T1, T2 GEÇTİ; **T3 BAŞARISIZ — çökme**; T4/T5 DENENMEDİ (§12) |
| M4.5 Revision 2 (eklenti 0.6.2, `4c7bc7f`) | OYUNDA TEST EDİLDİ (2026-12-19): T0, T3, T4, T5 GEÇTİ (§14) |
| Beş kişilik statik sahne (EXTRA ile yerleştirme) | OYUNDA DOĞRULANDI (R2, T5) |
| Dinamik kullanım (XWALK, EXTRA −1, ANIM / MOVE / FOLLOW 4–7) | DENEYSEL — dinamik demo hazır, oyunda denenmedi |
| 6–8 güreşçi | DENENMEDİ, hedef değil |
| M5 ve sonrası | BEKLEMEDE |

**Düzeltme:** M4.5 belgelerindeki "güvenli ayırma", "sızıntı yok", "temiz" gibi ifadeler yalnızca statik
simülasyonu anlatıyordu; oyunda doğrulanmadılar ve oyunda çöktüler. Hepsi DOĞRULANMAMIŞ sayılır.

## 1. Kanıt (LOG, video)

Kaynak: kullanıcının `NoMercyRecompiled.log` (3304 satır) ve 45A/45B/45C kayıtları.

1. Eklenti yüklendi ve çalıştı (satır 885 yükleme, 891 canlı derleme); beş hikâye derlendi.
2. Eklentinin tek log satırı: satır 3258 `second: 60014 KB in use` = M4.5 kodu 6001-4, **beşinci güreşçiyi kurmadan
   hemen önce** (slot 4). Arkasından gelmesi gereken 6002-4 (kurulduktan sonra) ve 6005-4 (ret) **hiç yazılmadı**.
   → Çökme, eklentinin bu iki satırı arasındaki çağrılardan birinin içinde.
3. Hemen sonra oyun iş parçacığı durdu: saniyede 18,2 → 0,0 oyun güncellemesi; ekran aynı resmi tekrar etti
   (bekletilen resim 286 → 997 → 1708; yaklaşık 10+ saniye).
4. Bu sürede bellek büyüdü: çalışma kümesi 486 → 501 → 517 MB (5 saniyede ~16 MB). Duran bir bekleme belleği
   büyütmez: **bir döngü belleğe yazmaya devam ediyordu**.
5. Sonra: `unhandled exception 0xC0000005` (erişim ihlali), **YAZMA**, adres `0x254D89F0000` (64 KB hizalı).
   Yığın: oyun programının 5 çerçevesi, onları çağıran eklenti kodu (`?` +0x2544900DA43, canlı derlenmiş mod).
   Sembol yok. `crash_reports\crash_20261218_222427.txt` yazıldı (elimizde değil).
6. Videolar (22–23 s): menü → beyaz "Chapter 1" kartı → ~16 s beyaz ekran → siyah → kapanış. Donma sahnenin ilk
   karesinde başlıyor.

**Yorum (kanıta dayalı, kesin değil) — R1 testiyle GERİ ÇEKİLDİ, bkz. §12.1 K4 (yazma adresi oyun belleğinde 0, NULL):** belleğin büyümesi + uzun durma + sayfa (64 KB) sınırında yazma hatası, bir
oyun fonksiyonu içinde sınırı aşan ardışık bir yazmayla (oyunun 512 MB'lık bellek alanının sonuna kadar) tutarlı.
Hatanın N64 adresi ve sembollü yığın crash raporunda; o olmadan **hangi fonksiyonun yazdığı BİLİNMİYOR**.

## 2. M4.5'in o iki satır arasında yaptığı (KAYNAK: `fe45bf9` `extra_set`)

Sahnenin **kurulum karesinde** (0x29), önyüz kendi dört güreşçisini yüklerken, tek karede:

1. Akış: 2 × `heap_alloc(0x80)`, slotun akış kaydına doğrudan yazma (eklenti kodu).
2. `build_slot_model(4, 259, 0)` (func_800140B4, lifted.cpp:32003) — **maçın** model kurucusu: 28 kemik,
   çizim nesneleri, mesh havuzu, görünüş, `build_model_from_looks`, iki doku adımı, gölge modeli; hepsi bir çağrıda.
3. `show_model_whole`, kayıt kurulumu, `load_actor_moveset`, `actor_animation_file`.

Yığındaki 5 oyun çerçevesi hatanın bir oyun çağrısının derinlerinde olduğunu gösterir; eklentinin kendi yazmaları
(madde 1) `?` çerçevesinde olurdu, `heap_alloc` sığdır. En derin zincir `build_slot_model`'dedir: **en olası yer**,
ama kanıtlanmadı.

## 3. Elenenler (KAYNAK)

- **`$gp` sayılı ilk kurulum döngüsü** (build_slot_model, `slot_models_first_build`): bayrak önyüze girişte
  `set_up_front_end_models`'in ilk çağrısında sıfırlanır (lifted.cpp:58301 → 32044). Bu döngü çalışmadı.
- **Eklentinin yığın taraması** (`heap_walk`): 4000 adım sınırlı ve tamamlandı (6001 satırı yazıldı).
- **ANIM 1–60 düzeltmesi:** Demo A'da hiç ANIM yok ve çökme ilk karede, herhangi bir ANIM'den önce. Çökmenin
  nedeni değil. Yine de onaylı M4R2 davranışı sessizce değiştirildiği için **geri alındı** (0.5.0 ile aynı).

## 4. Hipotezler (sıralı; hepsi OYUN TESTİ GEREKİR)

| # | Hipotez | Lehine | R1'in yanıtı |
|---|---|---|---|
| H1 | Maç kurucusu, önyüz kendi güreşçilerini yüklerken aynı karede çalıştı | İlk kare; önyüz bir karede **tek** güreşçi yükler (`step_actor_model_load`, kilit 0x800F6364); dosya numarası kiralama sistemi de "sahneler karede bir" diye kurulu (arcade_wrestlers.cpp, "Lease") | Kurulum yalnızca dört güreşçi yüklendikten sonra (geri sayım 0, yüklenen = istenen, kilit boş) ve **karede tek oyun çağrısı** |
| H2 | Maç yoluna özgü bir ön koşul önyüzde yok | `build_slot_model` maçta tek seferde kurar; önyüz bunu yalnız Superstar 0 yer tutucusu için yapar, gerçek modeli sahne yükleyicisi kare kare kurar | Önyüzün kendi sırası: `build_slot_model(4, 0, 0)` (önyüzün 0–3 için yaptığı), sonra sahne yükleyicisinin çağrıları (`build_model_from_looks`, `load_actor_moveset`, `run_slot_load_step` 0 ve 1) |
| H3 | Slot 4'ün dizileri önyüzde kurulmamış / eski değerde | İlk kurulum döngüsü yalnız 0..$gp−1'i sıfırlar | Mesh havuzu boş değilse ret; yer tutucu kurulum slotu önyüzün yaptığı gibi hazırlar |
| H4 | Akış kaydının elle kurulması (mesaj kuyrukları) | — (hata derin bir oyun çağrısında) | Akış ayrı adımda, önce/sonra satırıyla |

## 5. R1'de ne değişti (M4.5 → M4.5 R1)

| Alan | M4.5 (0.6.0) | R1 (0.6.1) |
|---|---|---|
| Kurulum zamanı | EXTRA'nın geldiği kare (sahne kurulumu dahil) | Kuyruğa alınır; sahnenin dört güreşçisi yüklendikten ve sahne en az 2 kare çalıştıktan sonra |
| Kurulum biçimi | Tek karede maç kurucusu | 7 adım, **karede tek oyun çağrısı**, önyüzün kendi sırası |
| Görünüş | `build_slot_model` içinden (maç yolu) | `superstar_packed_looks` → `unpack_costume_looks` → `copy_actor_looks` → `build_model_from_looks` (sahne yükleyicisinin yolu; `set_actor_belt` ve `set_match_object_model` 4 girişlik dizi oldukları için yok) |
| Log | 2 satır (önce/sonra) | Her adımdan önce ve sonra birer satır (45ccs kodları, §7); hemen yazılır (flush) |
| Ön kontroller | yığın, kayıt havuzu, çizim listesi | + slot boş (mesh havuzu yok), + adım sonrası sonuç (mesh havuzu ve kemik çizim nesnesi var mı) |
| Tanı anahtarı | yok | DIAG 7E001100: 1 yalnız denetim, 2 kur ama gösterme |
| İptal | — | Sahne biterken kurulmamış olan iptal; kurulmuş parçalar gizlenip 2 kare sonra bırakılır |
| ANIM 1–60 | sahne tablosundan çevirme | 0.5.0'daki gibi (M4R2 onaylı davranış) |
| Demolar | A, B, C | Beklemede (kurulmaz). Yerine T1–T5 (§8) |
| Geri dönüş | — | `4 - Roll back to M4R2.bat`: onaylı 0.5.0 dosyası (M4R2 sürümünden, sha256 ile denetlenmiş) |

Değişmeyenler: iki kanca yeri, 4 güreşçili tüm komutlar (POS, CAM, FACE, WALK, TURN, GLIDE, ORBIT, FOLLOW, MUSIC,
CROWD, MIX, ANIM, MOVE, BELT), ham opcode biçimi, iki derleyici, 93 hikâye, maç motoru, ana mod.

## 6. Güvenli geri çekilme (fail-safe): ne yapılabilir, ne yapılamaz

- **Yapılır:** her adımdan önce gereken koşul denetlenir; tutmazsa o güreşçi kurulmaz, varsa yarım kalan parçaları
  (akış tamponları, model) bırakılır, log'a ret kodu yazılır, sahne dört güreşçiyle sürer. Dört güreşçi hiç beklemez
  ve hiç değiştirilmez.
- **Yapılamaz:** bir oyun fonksiyonunun **içindeki** hata (sonsuz döngü, sınır dışı yazma) eklentiden yakalanamaz.
  İstisna yakalama ile gizlemek bellek bozulmasını saklar; yapılmadı. Böyle bir durumda tek koruma, o çağrıyı hiç
  yapmamak: log'daki son satır hangi çağrının içinde kalındığını gösterir, sonraki sürüm o çağrıyı değiştirir.

## 7. Log kontrol noktaları

Satır biçimi: `[heap] first region: F KB free (largest L KB); second: 45ccs KB in use`. `45ccs` bellek değil,
eklentinin kontrol noktası: `cc` adım, `s` güreşçi (4–7; sahne için 0). F / L: o anda oyun yığınındaki boş bellek
ve en büyük blok (04'te: F = kullanılan sahne kaydı, L = kullanılan çizim nesnesi). Tam tablo:
`NMU_DIRECTING_REFERENCE.md` §2.8.10. Kısaca: 01 eklenti etkin, 02 ek güreşçili sahne, 03 dört güreşçi yüklendi,
05 DIAG, 10 EXTRA alındı, 11 kuyrukta, 12 yalnız denetlendi, 13–17 ret, 18 iptal, 19 adım sonucu hatalı,
20/21 akış, 22/23 slot kurulumu, 24/25 görünüş + model, 26/27 hareketler, 28/29 doku 0, 30/31 doku 1,
32 DIAG 2: kuruldu (gösterilmedi), 33/34 ilk poz, 35 ilk çizilen kare, 50 gizlendi, 52/53 bırakma, 54 slot oyunca
yeniden kurulmuş.

**Bir "önce" satırı (çift sayı) var ama "sonra" satırı (tek sayı) yoksa: çökme o çağrının içindedir.**

## 8. Kademeli testler (sıra önemli; ilk başarısızda dur)

| Test | Menü | Amaç | Beklenen log |
|---|---|---|---|
| T0 | NMU M4R2 DIRECTING DEMO | R1 eklentisiyle M4R2 gerilemesi | 45010 (oturumun ilk sahnesinde, bir kez) |
| T1 | NMU M45R1 T1 FOUR NATIVE | Dört yerli güreşçi, EXTRA yok | yeni satır yok (oturumun ilk sahnesiyse 45010) |
| T2 | NMU M45R1 T2 EXTRA CHECK | EXTRA alınır, denetlenir, hiçbir şey kurulmaz | 45020, 45051, 45104, 45124 |
| T3 | NMU M45R1 T3 HIDDEN | Ek güreşçi kurulur, hiç gösterilmez, kapanışta bırakılır | … 45204–45314, 45324, 45524, 45534 |
| T4 | NMU M45R1 T4 TWO MEN | Austin + Mr. Ass (ek), sabit | … 45334, 45344, 45354 … 45504, 45524, 45534 |
| T5 | NMU M45R1 T5 FIVE STATIC | Austin, Triple H, X-Pac, Road Dogg + Mr. Ass, ~10 s, sabit geniş açı | T4 gibi |

T5 başarılı olmadan Demo B / C'ye (Five Directed, DX Ambush) dönülmez. 6–8 güreşçi bu revizyonun hedefi değil.

## 9. Alternatif mimariler

| Seçenek | Artı | Risk / etki | Değerlendirme |
|---|---|---|---|
| Sahneye özgü aktör ayırma (eklentinin kendi kaydı, slot 4–7, önyüz sırası) — **R1** | Oyunun kendi fonksiyonları; motor değişmez | Slot 4'ün önyüzde güvenli olduğu kanıtlanmadı | T3–T5 ile sınanıyor |
| Bağımsız model kopyası (ana modun spiker yöntemi: slot ödünç al, kemik/parçaları yığına kopyala, slotu geri koy — mod/src/announce.c) | Ana modda maç içinde çalışan kanıtlı yöntem; slot 4'e hiç dokunmaz | Poz oyunun fonksiyonuyla değil kendi matris hesabıyla (spikerler sabit poz); animasyon için uyarlama gerekir; daha çok kod | T3/T4 slot 4'te başarısız olursa **ilk yedek yol** |
| Ayrı çizim bağlamı (ek güreşçiye ayrı display list) | Çizim çakışması olmaz | Exe / ana mod değişikliği gerekir | Kapsam dışı |
| Yerel kapasite genişletme (sahne dizileri 4 → 8) | Oyunun kendi sahne komutları 5+ güreşçiyle | Dizilerin arkasındaki değişkenler ezilir; derleyiciler ve 93 hikâye değişir | Reddedildi (M4.5 raporu §4) |
| Ayrı animasyon durumu | Zaten var (kendi kaydı, kendi akışı) | — | R1'de korunuyor |
| Sahneye özel bellek havuzu | Oyun yığınından bağımsız | Modeli oyunun fonksiyonları kurar ve oyun yığınını kullanır; ayrı havuz motor değişikliği ister | Uygulanamaz (motor değişmeden) |

Dekoratif / sabit bir model gerçek beşinci güreşçi olarak sunulmayacak.

## 10. Statik gerileme sonuçları (`tools/check.py`, 126 denetim, hepsi geçti — oyun doğrulaması DEĞİL)

- M4R2 demosu: M4R2 ile aynı denetimler geçer; ANIM 1–60 beklentisi yine 0.5.0'ın değeri.
- 93 mevcut hikâye: eklenti hiçbir şey değiştirmez (yalnız oturumda bir kez 45010 satırı).
- T1–T5: iki derleyici aynı bayt; kontrol noktaları beklenen sırada ve birer kez; kurulum çağrıları karede tek ve
  dört güreşçi yüklenmeden hiç; T3'te hiç poz yok; T4/T5'te ilk pozdan gizlenene dek her kare poz; T5'te beş kişi.
- Geçersiz girdiler, iki kez oynatılan sahne, "yığın dolu" reddi: hiçbir şey kalmaz.
- Windows .bat testleri (CI): kur, eklentiyi kaldır, hepsini kaldır, M4R2'ye geri dön, beklemedeki A/B/C'nin silinmesi.

Simülasyon oyunun model kurucusunu çalıştırmaz (yerine sahte fonksiyon). M4.5'in statik olarak geçip oyunda
çökmesinin nedeni bu; R1'in de oyunda çalışacağını bu denetimler göstermez.

## 11. Gönderilecek dosyalar (ilk başarısız testte)

1. `NoMercyRecompiled.log` (oyun klasöründe).
2. `crash_reports\crash_*.txt` (oyun klasöründe; varsa en yenisi) — hatanın N64 adresi ve sembollü yığını burada.
3. İsteğe bağlı: aynı adlı `_rdram.bin` (8 MB) ve kısa bir video.

Log, Windows kullanıcı adını (C:\Users\…) içerebilir; paylaşmadan önce isterseniz silebilirsiniz.

## 12. R1 oyun testi (2026-12-18) ve T3 çökmesinin analizi

Kaynak: kullanıcının `NoMercyRecompiled.log` (4132 satır), `crash_20261218_233249.txt`, T0–T3 kayıtları.

| Test | Sonuç (kullanıcı) | Log (45ccs) |
|---|---|---|
| T0 NMU M4R2 DIRECTING DEMO | GEÇTİ | 45010 (oturum başı) |
| T1 FOUR NATIVE | GEÇTİ | — |
| T2 EXTRA CHECK | GEÇTİ | 45020, 45051, 45104, 45124 |
| T3 HIDDEN | **BAŞARISIZ — çökme** | 45020, 45052, 45104, 45114, 45030, 45044, 45204, 45214, **45224** (son satır) |
| T4, T5 | DENENMEDİ (ilk başarısızda durdu) | — |

### 12.1 Kanıtlanmış (LOG + KAYNAK)

- **K1.** Eklenti, kontrol noktaları, EXTRA'nın denetimi ve kuyruğa alınması, DIAG ve "dört güreşçi yüklendi"
  algılaması oyunda çalışıyor. T0 geçti: 0.6.1 onaylı M4R2 davranışını bozmuyor.
- **K2.** T3'te dört güreşçi yüklendi (45030). Kaynak denetimi geçti (45044: kullanılan sahne kaydı 513 / 3372,
  çizim listesi 367 / 4800). Animasyon akışının iki tamponu yığından alındı (45204 → 45214). Yığında 7777 KB boş
  (en büyük blok 7104 KB).
- **K3.** Son satır 45224: `build_slot_model(4, 0, 0)` çağrısından hemen önce. 45234 ("sonra") yok → **çökme bu oyun
  fonksiyonunun içinde, 7 adımın 2. adımında.** 3.–7. adımlara (görünüş, hareket seti, dokular, poz) hiç gelinmedi.
- **K4.** Çağrıdan sonra oyun iş parçacığı durdu (saniyede 5,8 → 0 güncelleme, ~10 s). Ardından erişim ihlali:
  **oyun belleğinde 0x00000000 adresine yazma (NULL işaretçi).** Hesap: hata adresi 0x213FE4D0000 = oyun
  belleğinin başı (crash raporu: `rdram at 2137E4D0000`) + 0x80000000. Oyunun bellek eşlemesinde (ev sahibi adres =
  rdram + (adres − 0x80000000): `exe/.../src/game/lift_mem.h`, `crash_report.cpp:244`) bu adres 0'dır. §1'deki
  "belleğin sonuna kadar ardışık yazma" yorumu geri çekildi.
- **K5.** Hata komutu ve üstündeki çağrı zinciri M4.5'tekiyle **aynı** (exe+0x155955 ← +0x106DD6 ← +0xB0D786 ←
  +0xB99336 ← +0xFF6E9 ← mod kodu). İki çökmenin yolu aynı. **Elenenler:** zamanlama (M4.5 sahnenin kurulum
  karesinde çağırıyordu; R1 dört güreşçi yüklendikten sonra, karede tek çağrıyla), Superstar numarası (259 ve 0),
  görünüş, animasyon, çizim, kemer ve objeler, ANIM değişikliği (T0 geçti), yığın / kayıt / çizim listesi azlığı (K2).
- **K6. (§13'te geri çekildi: ana modun fonksiyonları exe'nin içinde derlenmiş, `mod_native.cpp`.)** Yığın taramasında eklentinin çerçevesi dışında canlı derlenmiş mod kodu yok. Ana mod, `build_slot_model`'in
  bazı alt fonksiyonlarını kendi koduyla değiştiriyor: `func_80016464` (dokular), `func_80015D8C` (iskelet),
  `func_80003C94` (dosya okuma), `func_8001AC44` (görünüş) (`mod/recomp/hooks_recomp.c`). Çöken zincirde bunlar yok →
  çökme oyunun kendi kodunda, bu değiştirilmiş fonksiyonların dışında.

### 12.2 Güçlü olasılıklar (KAYNAK; oyunda doğrulanmadı)

- **O1. Dört sınırı motorun model katmanında değil.** Ana modun altı kişilik / 32 slotluk motoru bütün slot
  dizilerini 32'ye genişletmiş (`mod/src/six_addrs.h`: `NM_SLOTS_CAP 32`; dizilerin adresleri ardışık 32 slotluk).
  Maçta 4'ten fazla güreşçiyi aynı `build_slot_model` ile kuruyor (`mod/src/slots.c`). Sınır Story Mode'un sahne
  katmanında (4 kayıt, 4 girişlik diziler, derleyiciler) ve **slot 4'ün önyüzde kurulabilmesinin ön koşullarında**.
- **O2. Slot 4 için maç ile önyüz arasındaki farklar (kaynakta görülen):**
  - (a) `build_slot_model`'in tek seferlik ilk kurulum döngüsü slot durumlarını (mesh havuzu, resim blokları,
    yükleme durumu, kimlik, kostüm) yalnız `$gp` kadar slot için hazırlıyor (lifted.cpp:32044–32075; bayrak
    0x800484F0 oturumda bir kez). Slot 4'ün durumu, altı kişilik motorun onu bıraktığı gibi.
  - (b) Altı kişilik motorun sayacı (rw_match_count / rw_cur_count) önyüzde 4 ya da daha az.
  - (c) Önyüzün kendi slot yükleyicisi (update_slot_loading) model kurmadan önce grafik iş parçacığını bekliyor;
    eklenti beklemiyor.
- **O3.** NULL yazması ~10 s süren bir işlemin sonunda geliyor. Çöken fonksiyon, hazırlanmamış bir değerle uzun bir
  döngüye girip sonunda geçersiz (0) bir işaretçiye yazıyor olabilir.

### 12.3 Doğrulanmamış teoriler

H5: slot 4'ün hazırlanmamış durumundaki eski bir işaretçi (mesh havuzu +8, resim blokları) bırakılıyor ya da
kullanılıyor · H6: kemiklerin çizim nesneleri (`give_bone_draw_object` → `new_scene_record` →
`centre_bone_draw_objects`) · H7: `build_model_from_looks` içinde slot 4'e özgü bir tablo · H8: grafik iş
parçacığıyla yarış (O2c). Hangisi olduğu çökme anının bellek dökümünden ya da alt çağrılara bölünmüş bir testten
okunabilir. Tahminle düzeltme yapılmayacak.

### 12.4 Sonraki adım (önerilen sıra)

1. **Çökme anının bellek dökümü** `crash_reports\crash_20261218_233249_rdram.bin` (oyun her çökmede yazar; ~56 MB,
   ZIP'lenince küçülür). Yeni oyun testi gerekmez. İçinde: slot 4'ün dizileri (28 kemik, sahne kaydı sayacı, mesh
   havuzu, model kaydı: hangi alt adım bitti), oyunun N64 yığını (çağrı zincirinin N64 adresleri: hangi fonksiyon),
   yığının (heap) durumu ve ana modun uçuş kaydı.
2. Döküm yoksa: R2 tanı paketi. `build_slot_model`'in alt çağrıları (28 kemik, mesh havuzu, görünüş, model, resim
   blokları, dokular, ek parçalar) karede bir çağrılır; her birinin önü ve arkası, slot 4'ün başlangıç değerleriyle
   birlikte log'a yazılır. Testler yalnız T0 ve T3 (geçen T1/T2 tekrarlanmaz).
3. Neden bulununca: düzeltme ve T3 → T4 → T5.

### 12.5 Alternatifler (onaysız büyük mimari değişiklik yok)

| Seçenek | Değerlendirme |
|---|---|
| Ana modun spiker yöntemi (`mod/src/announce.c`: slot ödünç al, kur, kemik ve parçaları yığına kopyala, slotu geri koy) | Maçta çalıştığı kanıtlı; slot 4'e dokunmaz. Önyüzde ödünç alınacak slot bir sahne güreşçisinin: bütün dizilerini saklayıp geri koymak gerekir (`mod/gen/mkannsave.py` listesi). Poz için uyarlama. Orta risk, daha çok kod. Slot 4 yolu düzeltilemezse ilk yedek |
| Önyüzde altı kişilik motorun sayacını geçici olarak 5+ yapmak | Çizim listeleri ve sayacı okuyan her yer etkilenir. Yüksek risk; kanıt olmadan önerilmez |
| Sahne katmanını 8'e genişletmek | Reddedildi (dizilerin arkasındaki değişkenler, iki derleyici, 93 hikâye) |

## 13. Revision 2: T3 çökmesinin nedeni (çökme anının bellek dökümü)

Kaynak: kullanıcının gönderdiği iki döküm, `crash_20261218_233249_rdram.bin` (R1 T3) ve `crash_20261218_222427_rdram.bin`
(M4.5), 58.720.256 bayt: ilk 8 MB oyun belleği 0x80000000–0x807FFFFF, sonra 0x81000000–0x84000000
(`crash_report.cpp` dump_memory). Okuma: sözcükler ev sahibi sırasında, bayt a^3, yarım sözcük a^2 (`lift_mem.h`).
Dökümler depoya konmadı.

### 13.1 Dökümde görülen (KANIT)

| Bakılan | R1 T3 (slot 4: Superstar 0) | M4.5 (slot 4: Superstar 259) | Anlamı |
|---|---|---|---|
| Slot 4'ün 28 kemiği | hepsinin çizim nesnesi var (0x80429988 …) | aynı | kemikler kuruldu |
| Mesh havuzu 4 (0x804B1B20) | ayrıldı, kullanılan 709 / 1057 | 698 / 1057 | `build_model_from_looks` meshleri doldurdu |
| Model kaydı 4 (0x8054C280), 24 parça (0x8053D3E0) | dolu; parça 1–24'ün resim ve paletleri var | aynı | model kuruldu, dokular 0. aşama tamam |
| Ana modun palet halkası (0x807F2C80, son 40 çağrı) | en yeni kayıtlar slot 4'ün parça 1, 22, 5, 20'si | slot 4'ün 18 kaydı | yüz/ten boyası (dokuların 1. aşaması) slot 4 için çalıştı |
| Ek parçalar (0x804BE5A0, 20 kemik) | hepsi 0 | hepsi 0 | `set_up_slot_extra_parts` hiç çalışmadı |
| Slot 4 yüklendi bayrağı | 0 | 0 | `build_slot_model` bitmedi |
| **El girişleri, slot 0–3 (0x804DD860 + slot × 0x50)** | dolu: +4 = 0x208, +8/+0xC/+0x10 tampon adresleri | dolu | |
| **El girişleri, slot 4–5** | **hepsi 0** | **hepsi 0** | |
| El üçlü havuzları (0x804DC660 + slot × 0x90) | 0–3 kullanımda, 4–5 boş | aynı | |
| `hand_meshes_loaded` (0x800484EC) | 1 | 1 | el kopyası çalışır |
| Sahne kaydı sayacı (0x800619B0) | 561 (önce 513 + 48) | 561 | |
| 0x81000000 üstü | 0x81400000'den sonrası boş; ardışık doldurma izi yok | aynı | uzun bir yazma döngüsü yok |

### 13.2 Çöken yer

1. `build_slot_model` (lifted.cpp:32003) sırasıyla: 28 kemik → mesh havuzu → görünüş → `build_model_from_looks` →
   resim blokları → `set_up_model_textures(kayıt, slot, 0)`, `(…, 1)` → `set_up_slot_extra_parts` → yüklendi = 1.
   Döküme göre `build_model_from_looks` bitti, ek parçalara gelinmedi: **çökme `set_up_model_textures` içinde.**
2. `set_up_model_textures` (func_80016464) ana modun `skel_textures`'ı (`mod/src/skel.c:327`,
   `mod/recomp/hooks_recomp.c:697`). 1. aşaması: eklentiler (slot 4'te yok), yüz ve ten (`func_80019D88`; halkada
   görüldü), sonra **`func_80017190` = `keep_hand_pictures(slot)`**.
3. `keep_hand_pictures` (lifted.cpp:33232), el meshleri yüklüyse dört el parçası için:
   `copy_memory(parça resmi, giriş +0xC, giriş +4)` ve `copy_memory(parça paleti, giriş +0x10, 0x200)`. Slot 4'ün
   girişi 0: ilk kopya uzunluk 0 (bir şey yapmaz), **ikincisi 0x200 baytı 0 adresine kopyalar.**
4. `copy_memory` (lifted.cpp:51293) hedef kaynağın altında olduğu için baştan kopyalar; ilk yazma tam 0 adresine:
   ev sahibi adresi rdram + 0x80000000 = **0x213FE4D0000, crash raporundaki hata adresinin tam kendisi** (KANIT,
   hesap).
5. Exe çağrı zinciri buna uyuyor (GÜÇLÜ OLASILIK, exe'nin simge haritası olmadan): +0xFF6E9 `build_slot_model` ←
   +0xB99336 / +0xB0D786 lifted.cpp'nin dışında, ana modun exe'ye derlenmiş kodu (`func_80016464` yaması,
   `skel_textures`) ← +0x106DD6 `keep_hand_pictures` (kaynakta `build_slot_model`'den 1229 satır sonra) ← +0x155955
   `copy_memory` (lifted.cpp:51293).

**Neden yalnız slot 4:** `load_hand_meshes` (lifted.cpp:32948) el girişlerini (`set_entry_picture`) ve üçlü havuzları
(`allocate_triple_pool`) `$gp` kadar slot için hazırlar; `free_hand_meshes` aynı sayıyla bırakır. `$gp` maçtaki
güreşçi sayısı: dört kişilik hikâyede 4. Altı kişilik maçta 6 olduğu için orada çalışıyor. Slot 4'ün diğer dizileri
32 slotluk (altı kişilik motor); eksik olan yalnız bu maç başı hazırlık.

**M4.5 ile aynı neden:** M4.5 dökümünde de slot 4 aynı yerde kaldı (kemikler, mesh, dokular var; ek parçalar ve el
girişleri 0; aynı hata adresi ve aynı exe zinciri).

### 13.3 Düzeltilen eski yorumlar

- **K4'teki "~10 s duraklama sonra yazma":** döküm uzun bir döngü göstermiyor (ardışık yazma izi yok, kopya ilk
  yazmada çöküyor). Duraklama büyük olasılıkla çökme işleyicisinin raporu ve 56 MB dökümü yazdığı süre; çizim iş
  parçacığı bu arada log yazmaya devam etti (OLASILIK). M4.5'teki bellek büyümesi de bununla uyumlu.
- **K6 geri çekildi:** ana modun 437 fonksiyonu exe'nin içine derlenmiş (`exe/.../src/game/mod_native.cpp`), canlı
  kod olarak görünmez. "Zincirde canlı mod kodu yok, öyleyse ana modun fonksiyonları değil" çıkarımı yanlıştı; çökme
  zinciri ana modun `skel_textures`'ından geçiyor. Ana modda hata yok: o, oyunun kendi `keep_hand_pictures`'ını
  çağırıyor.
- **O2a, O2b, O2c, O3 ve H5–H8:** bu çökmenin nedeni değil (ilk kurulum döngüsü ve mesh havuzu doğru, sayaç ve grafik
  iş parçacığı ilgisiz, uzun döngü yok).

### 13.4 Dört aktör sınırı hakkında sonuç

Story Mode'un sahne katmanı 4 aktörlü (§12.2 O1, değişmedi). Model katmanı 32 slotlu ve slot 4'ü kurabiliyor. Bu çökme,
motorun temel bir sınırından değil, **maç başında yalnız maçın güreşçi sayısı kadar slot için yapılan bir hazırlığın
(el resimleri) slot 4'te eksik olmasından** geliyor. Kalan adımlarda (hareket seti, doku adımları, poz) başka bir
"yalnız ilk N slot" hazırlığı olup olmadığı kaynakta tamamıyla taranmadı; `$gp` kadar dönen başka döngüler var
(ör. `load_morph_shapes`, yalnız mekân kipi 3'te; `init_animation_streams`, R1'in 1. adımı karşılıyor). T3–T5 bunu
gösterecek.

### 13.5 Revision 2 düzeltmesi (eklenti 0.6.2)

- **Adım 1b** (akıştan sonra, `build_slot_model`'den önce, kendi karesinde): el meshleri yüklüyse, slotun boş olan
  her el girişi için `set_entry_picture(giriş, dosya + 1, dosya)` (dosyalar 0x80048468'den, `load_hand_meshes`'in
  okuduğu yer) ve boş her havuz için `allocate_triple_pool(havuz)`. Oyunun slot 0–3 için yaptığının aynısı, aynı
  fonksiyonlarla.
- **Ön koşul denetimi:** `build_slot_model`'den ve `run_slot_load_step(slot, 1)`'den (ikisi de `keep_hand_pictures`'ı
  çalıştırır) önce dört girişin +4, +0xC, +0x10'u ve dört havuz denetlenir. Eksikse oyun çağrılmaz; cc 39 yazılır,
  kurulum iptal edilir. Geçersiz bellek erişimi gizlenmiyor: oyun fonksiyonu, ihtiyaç duyduğu tamponlar yokken hiç
  çağrılmıyor.
- **Bırakma:** model bırakılırken (cc 52–53 arası, cc 56 / 57) yalnız adım 1b'nin kurduğu girişler
  (`free_three_buffers`) ve havuzlar (`free_triple_pool`), yalnız giriş 0 hâlâ onunsa.
- **Log:** 36 / 37 adım 1b önce / sonra; 38 giriş 0'ın tamponu ve havuz 0'ın noktaları (değer × 1024 = adres).
- **Değişmeyenler:** M1–M4R2 komutları, ANIM / MOVE / BELT / MUSIC / CROWD / MIX / kamera, iki kanca, iki içe aktarma,
  93 hikâye, test hikâyeleri. Yeni kullanılan oyun fonksiyonları: `func_8000D688`, `func_8000DDA4`, `func_8000DD30`,
  `func_8000DE40` (simge dosyasında var).
- **Statik doğrulama:** `check.py` geçti (iki derleyici, 93 hikâye, kanca tablosu, T1–T5 simülasyonda beklenen
  kontrol noktası dizisi, sahne sonunda yığında açık blok yok). Host testine slot 4'ün el girişleri boşken
  `build_slot_model`'i "0 adresine yazma" diye işaretleyen bir kural eklendi; düzeltmesiz kodla denendiğinde bu
  kuralı tetikledi, düzeltmeyle tetiklemiyor. **Bu bir simülasyon: oyunda çökmeyeceğini göstermez.**

### 13.6 Kanıt düzeyleri

| Bulgu | Düzey |
|---|---|
| Çökme `build_slot_model(4, …)` içinde, `build_model_from_looks`'tan sonra, `set_up_slot_extra_parts`'tan önce | KANIT (döküm) |
| Slot 4'ün el girişleri ve havuzları boş; 0–3'ünkü dolu | KANIT (döküm) |
| `keep_hand_pictures` boş girişle 0 adresine yazar; hata adresi bununla birebir | KANIT (kaynak + hesap) |
| Exe zincirinin `skel_textures → keep_hand_pictures → copy_memory` olması | GÜÇLÜ OLASILIK (adres aralıkları; exe simge haritası yok) |
| M4.5 aynı neden | KANIT (aynı döküm durumu, aynı hata adresi ve zincir) |
| Duraklamanın çökme işleyicisinden gelmesi | OLASILIK |
| Düzeltmeden sonra T3'ün geçmesi; T4/T5'te başka bir eksik hazırlık olmaması | KANIT (R2 oyun testi, §14) |

### 13.7 Test sırası (R2)

T0 (M4R2 demosu, gerilemeye karşı) → T3 → T4 → T5. T1 ve T2 R1'de geçti ve R2 onların kullandığı hiçbir şeyi
değiştirmedi: tekrar gerekmez. İlk başarısız testte dur; `NoMercyRecompiled.log`, en yeni `crash_reports\crash_*.txt`
ve mümkünse aynı adlı `_rdram.bin` gönderilir.

## 14. R2 oyun testi (2026-12-19)

**Kullanıcı raporu:** T0 GEÇTİ, T3 GEÇTİ, T4 GEÇTİ, T5 GEÇTİ. Kurulum çökmesi tekrarlanmadı; beş güreşçi aynı sahnede
göründü (T4/T5 kayıtları gönderildi).

**Log (LOG, `NoMercyRecompiled.log`):** eklenti yüklendi (canlı derleme); üç ek güreşçili sahnenin kontrol noktaları
§2.8.10'daki beklenen sırayla, her biri bir kez:
- T3: 45020, 45104, 45114, 45030, 45044, 45204, 45214, **45364, 45374, 45384** (adım 1b), 45224 … 45314, **45324**
  (DIAG 2: kuruldu, gösterilmedi), kapanışta 45524, **45564, 45574**, 45534.
- T4 ve T5: aynı kurulum, sonra 45334, 45344, 45354 (ilk poz, ilk çizilen kare), kapanışta 45504, 45524, 45564, 45574,
  45534.
- Ret ya da iptal satırı (4513x–4519x, 45394) yok; çökme raporu gönderilmedi.

**Sonuç:** §13'teki neden (slot 4'ün boş el tamponları) doğrulandı: yalnız o hazırlık eklendi ve T3 artık çökmüyor;
T4/T5'te başka bir eksik hazırlık görülmedi. **Beş kişilik statik sahne: OYUNDA DOĞRULANDI.** Dört aktör sınırı motorun
temel bir sınırı değil, önyüzün slot hazırlığıydı (§13.4). Henüz doğrulanmayan: ek güreşçinin yürüyüşü, animasyonu, ikili
hareketi, kamera takibi ve dinamik bir sahneden sonra maçın başlaması (dinamik demo, referans §2.8.11); 6–8 güreşçi.

