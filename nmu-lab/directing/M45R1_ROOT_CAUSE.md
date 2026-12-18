# M4.5 Revision 1 — Çökme incelemesi (kök neden raporu)

Ultimate No Mercy 0.87.0. NMU Directing 0.6.0 (M4.5, `fe45bf9`) → 0.6.1 (M4.5 Revision 1, tanı / diagnostic build).
Dal: `claude/peaceful-einstein-p3z5tg`. Etiketler: KAYNAK (SOURCE VERIFIED), LOG (kullanıcının log/video kaydı),
STATİK (simülasyon), OYUN TESTİ GEREKİR, BİLİNMİYOR.

| Aşama | Durum |
|---|---|
| M4 Revision 2 (`ab2c9b0`, eklenti 0.5.0) | ONAYLANDI / OYUNDA DOĞRULANDI |
| M4.5 (`fe45bf9`, eklenti 0.6.0) | OYUN TESTİNDE BAŞARISIZ (üç demo: beyaz ekran, çökme) |
| M4.5 Revision 1 (eklenti 0.6.1, `6a08018`) | OYUNDA TEST EDİLDİ (2026-12-18): T0, T1, T2 GEÇTİ; **T3 BAŞARISIZ — çökme**; T4/T5 DENENMEDİ (§12) |
| M4.5 Revision 2 | GELİŞTİRMEDE |
| Genişletilmiş aktör kapasitesi (EXTRA, XWALK, 4–7) | DENEYSEL |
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
- **K6.** Yığın taramasında eklentinin çerçevesi dışında canlı derlenmiş mod kodu yok. Ana mod, `build_slot_model`'in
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

