# NMU Directing — Story Mode sahne yönetimi teknik referansı

Ultimate No Mercy 0.87.0 + `nmu_directing.nrm` eklentisi (0.4.0; M4 Revision yeni komut eklemedi) için: komutlar (M1: POS,
FACE, CAM; M2: WALK, TURN, GLIDE, ORBIT, FOLLOW; M3: MUSIC; M3.1: CROWD, MIX; M4: ANIM, MOVE, BELT), M4R tarifleri (sessiz
duraklama, koridordan ringe giriş, hareket sonrası, köşe), seyirci sesi kataloğu (§2.6), giriş ve yayın kuralları,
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
| M4R: sessiz duraklama `5Bnn0000` (R43) | KAYNAK + statik. **Oyunda denenmedi** |
| M4R: koridordan ringe giriş (§2.3: oyunun girişi, düz koridor, apron kesmesi, ANIM 2122 ile tırmanma) | KAYNAK + statik simülasyon (2122 için temsilî süre). **Oyunda denenmedi** |
| M4R: hareket sonrası (ANIM −9 ile kalkış, alanı yerde tutma, köşeye yürüyüş + taunt, §2.5) | KAYNAK + statik. **Oyunda denenmedi**; −9'un hangi dosyayı seçeceği bilinmiyor |
| Seyirci tepkileri 69–88 (§2.6) | M4 seyirci testi kaydında ölçüldü (2026-12-18): 16 tepki ses verdi; 75, 83, 84 ve 88 sessiz. **Tür yalnız 79 için kesin** (kullanıcı: sürekli yuhalama); diğerleri ses analizinden tahmin |

## 1. Kurulum

`NMU-Directing-M4R.zip` içindeki `1 - Install NMU Directing.bat` üç dosya kopyalar: eklenti
(`assets\mods\nmu_directing.nrm`, 0.4.0, M4 ile aynı), demo hikâye (`stories\nmu_m1_directing_demo.json`; ad aynı kaldı,
içerik M4R, menüde **NMU M4R DIRECTING DEMO**) ve seyirci tepkisi testi (`stories\nmu_m4_crowd_test.json`, M4 ile aynı).
Eklenti yoksa ya da bir komut hatalı yazılmışsa her komutun önündeki sıradan adım (yedek) aynen oynar; hikâye bozulmaz.
`2 - Remove the add-on only.bat` yalnız eklentiyi, `3 - Remove everything.bat` bu üç dosyayı kaldırır.

**Yeni bir segment yazma süreci:**
1. Hikâyeyi `mod/stories/README.md`'deki biçimde yaz (`cast`, `nodes`, `scene`, `match`). Komutları bu dosyanın
   tablolarından ve §7'nin örneklerinden kopyala; değerleri §3–§5'in kurallarıyla hesapla.
2. Maça `"script"` ile sonuç yazma (R10).
3. JSON'u oyun klasöründeki `stories\` klasörüne koy. Oyun hikâyeleri açılışta kendi derleyicisiyle derler:
   `NoMercyRecompiled.log`'da kabul edilen hikâye `[stories] ad.json -> N bytes (başlık)`, reddedilen
   `[stories] ad.json: hata` satırıyla görünür.
4. Oyunda dene ve OBS ile sesli kaydet.
5. İstersen JSON'u repoya koyup statik denetim isteyebilirsin. `tools/check.py` hikâyeyi iki 0.87.0 derleyicisiyle derler
   ve eklentinin kodunu kare kare çalıştırır (konum, kamera, balon, gövde sıçraması). Şu an yalnız demoyu ve seyirci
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
| FOLLOW (M2) | `7E000800` | güreşçi (0–3), kip (0/1), göz x, y, z, bakış y (6 değer) | bir kamera adımının hemen arkasına (CAM yerine) |
| MUSIC (M3) | `7E000900` | güreşçi (0–3: onun giriş müziği başlar; −1: müzik durur), kısma süresi (kare, 0–600; yalnızca durdururken) (2 değer) | beklemeyen sıradan bir adımın hemen arkasına; önerilen `{"raw": "5B000000"}` (§2.2) |
| CROWD (M3.1) | `7E000A00` | tepki (69–88), düzey (0–128; 0: oyunun düzeyi), gecikme (kare, 0–600) (3 değer) | MUSIC gibi: `{"raw": "5B000000"}` arkasına (§2.4) |
| MIX (M3.1) | `7E000B00` | müzik düzeyi (−1: dokunma, 0: oyunun düzeyi, 1–256), seyirci döngüsü düzeyi (−1, 0, 1–128) (2 değer) | MUSIC gibi: `{"raw": "5B000000"}` arkasına (§2.4) |
| ANIM (M4) | `7E000C00` | güreşçi (0–3), animasyon (1737–9458: dosya 10000 + değer; −9: oyunun "bir sonraki" animasyonu; 0: sahnenin kendi animasyonuna dönüş), bitiş (1: son karede kal, 0: döngü), gecikme (kare, 0–600) (4 değer) | MUSIC gibi: `{"raw": "5B000000"}` arkasına (§2.5) |
| MOVE (M4) | `7E000D00` | saldıran (0–3), alan (0–3), saldıranın animasyonu, alanın animasyonu (1737–9458), bitiş (0/1) (5 değer) | MUSIC gibi: `{"raw": "5B000000"}` arkasına (§2.5) |
| BELT (M4) | `7E000E00` | güreşçi (0–3), kemer (0–8: oyunun taşınan kemeri; −1: kemer yok) (2 değer) | MUSIC gibi: `{"raw": "5B000000"}` arkasına (§2.5) |
| PAUSE (M4R; komut değil) | `{"raw": "5Bnn0000"}` | nn = beklenecek kare, **onaltılık** `01`–`FE` (1–254) | tek başına bir adım (R43) |

**Yön değerleri (POS, FACE, WALK, TURN):** derece (0–359). **1000–1003** = sahnedeki 0–3 numaralı güreşçiye doğru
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
  - (e) Bir girişten (`entrance`) hemen önce BELT: girişten sonra uygulanır. Arasına `5B020000`.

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

## 2.3 Girişler ve yayın akışı (M3, M4R)

| Yol | Ne yapar | Sınır |
|---|---|---|
| `{"who": X, "do": "entrance", "wait": true}` (mevcut) | Oyunun kendi tam girişi: müziği, Titantron videosu, kendi kameraları | Yalnızca `place stage`; süresi oyunun; giriş boyunca özel kamera yok. Müzik sonra `place ring`'de sürer (M3'te doğrulandı) |
| `{"who": X, "do": "tag entrance", "with": Y, "wait": true}` (mevcut) | İki kişilik takım girişi | Aynı; Y sahnenin cast sırasında X'ten hemen sonra gelmeli. Oyunda denenmedi |
| **Yönetilen giriş** (M3: MUSIC + `tron` + WALK/FOLLOW) | Müzik istediğin anda; sahnede ekranda video ve balon; kendi kameranla sahnenin önüne yürüyüş | M3'te doğrulandı |
| **Koridordan ringe** (M4R: POS + FOLLOW + WALK + CAM + ANIM 2122) | Sahneden sonra arenada: düz koridorda yürüyüş, apron kesmesi, oyunun ringe tırmanma animasyonu, ring içinde yürüyüş | Rampada yürüyüş yok; zeminden aprona çıkış kesmeyle gizlenir. **Oyunda denenmedi** |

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
  kenarın ortasından en fazla 180 birim içinde durur. Dosyanın süresi ve sonunda tam nerede durduğu **oyunda görülecek**.

**Koridordan ringe tarifi** (M4R demosu; her güreşçi ve her kenar için aynı):

1. Sahnede: oyunun girişi (`entrance`) ya da yönetilen giriş (MUSIC + `tron` + FOLLOW + WALK).
2. `{"place": "ring"}`.
3. Koridor: güreşçi (0, 0, 790) yön 180 (ringe doğru); kamera ringin içinden takip eder (FOLLOW kip 0, göz
   (110, 340, −60), bakış y 128); `5B0A0000` (R44a); WALK (0, 0, 420).
4. Apron kesmesi: önce kamera (CAM göz (520, 255, 130), bakış (−20, 220, 130)), `5B010000` (R44d), sonra güreşçi apronda
   (0, 90, 275) yön 180 + ANIM 2122 bitiş 1, `5B5A0000` (90 kare), ANIM 0 (geri ver), `5B060000` (R44c).
5. Ring içinde WALK promo yerine; sonra müzik `−1, 120` ve seyirci tepkisi.

```json
{"place": "ring"},
{"who": "rck", "do": "stand", "at": 3},
{"raw": "7E000100"}, {"raw": "7C000000"}, {"raw": "7C000000"}, {"raw": "7C000790"}, {"raw": "7C000180"},
{"camera": "close", "on": "rck"},
{"raw": "7E000800"}, {"raw": "7C000000"}, {"raw": "7C000000"}, {"raw": "7C000110"}, {"raw": "7C000340"}, {"raw": "7D000060"}, {"raw": "7C000128"},
{"raw": "5B000000"}, {"raw": "7E000E00"}, {"raw": "7C000000"}, {"raw": "7C000000"},
{"raw": "5B000000"}, {"raw": "7E000A00"}, {"raw": "7C000087"}, {"raw": "7C000000"}, {"raw": "7C000010"},
{"raw": "5B0A0000"},
{"who": "rck", "do": "walk", "mark": 9, "wait": true},
{"raw": "7E000401"}, {"raw": "7C000000"}, {"raw": "7C000000"}, {"raw": "7C000420"}, {"raw": "7C000180"},
{"camera": "close", "on": "rck"},
{"raw": "7E000200"}, {"raw": "7C000520"}, {"raw": "7C000255"}, {"raw": "7C000130"}, {"raw": "7D000020"}, {"raw": "7C000220"}, {"raw": "7C000130"},
{"raw": "5B010000"},
{"who": "rck", "do": "stand", "at": 3},
{"raw": "7E000100"}, {"raw": "7C000000"}, {"raw": "7C000090"}, {"raw": "7C000275"}, {"raw": "7C000180"},
{"raw": "5B000000"}, {"raw": "7E000C00"}, {"raw": "7C000000"}, {"raw": "7C002122"}, {"raw": "7C000001"}, {"raw": "7C000000"},
{"raw": "5B5A0000"},
{"raw": "5B000000"}, {"raw": "7E000C00"}, {"raw": "7C000000"}, {"raw": "7C000000"}, {"raw": "7C000000"}, {"raw": "7C000000"},
{"raw": "5B060000"},
{"who": "rck", "do": "walk", "mark": 9, "wait": true},
{"raw": "7E000401"}, {"raw": "7D000040"}, {"raw": "7C000090"}, {"raw": "7D000010"}, {"raw": "7C000180"},
{"who": "rck", "do": "stand", "wait": 20}
```

Bu, Rock'ın (0 numara, yedek işaret `at` 3 = işaret 9, yürüyüş `mark` 9) bloğudur. Austin için (1 numara) `at` 1 ve
`mark` 96 (demoda). Koridordaki BELT güvenlik içindir: kemerin bitleri sahne boyunca kalır, eklentinin model çağrısı
güreşçi ekrandayken yapılır. **Sınırlar:** zemin → apron adımı görünmez (kesme); 2122'nin süresi bilinmediği için bekleme 90 kare
(tahmin, oyunda ayarlanacak); ANIM altındayken güreşçiyi adlandırma (R34).

- **`tron` adımı** (mevcut): sahnede (`place stage`) setin kendi ekranında videosunu oynatır; müziğe dokunmaz. Ringde,
  kendi ekranı olmayan arenada oyunun tam ekran Titantron kesmesine düşer; o kesme oyunun 0x37 şarkısını çalar ve
  MUSIC'i bozar. **Müzikli bir girişte `tron`'u sahnede kullan.** `tron` her zaman bir `say` ister; video balon
  kapanınca durur.
- **Ring giriş animasyonu (sahne animasyonu 1, "ring entrance"):** oyunda bir yolu var (`start_scene_entrance`, KAYNAK)
  ama denenmedi: **REQUIRES IN-GAME TEST.**
- **Giriş süresi:** oyunun kendi girişinde değiştirilemez. Yönetilen girişte ve koridorda süreyi sen belirlersin (yürüyüş
  uzunluğu: 120 birim ≈ 1 sn).

**Promo kesintisi tarifi** (M3 + M4R demoları): konuşan susar (`{"who": X, "do": "stand"}`) → MUSIC başlat → MIX + CROWD
(gecikme 90–120) → sessiz bekleme (`{"who": X, "do": "stand", "wait": 40}`, R28) → tepki çekimi (CAM, yüzü görecek
yandan-önden) + TURN sahneye (ringde sahne +z yönünde: yön ≈ 0) → `place stage` + gelen güreşçi POS + `{"camera": "wide"}`
+ `tron` → FOLLOW + WALK sahnenin önüne → `place ring` + ringdekini yeniden POS (sahneye dönük) → koridordan ringe tarifi →
WALK karşısındakine (son yön 1000–1003) → ikili çekim + TURN → MUSIC `−1, 120` + `5B780000` → diyalog. Gelen güreşçinin
müziği sürerken bütün beklemeleri sessiz yap (R28, R43).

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

## 2.5 Animasyonlar, ikili hareketler ve kemer (M4)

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
  - `−9`: oyunun, güreşçinin son animasyonunun bitiş pozundan sonra oynattığı animasyon (tablo 0x800F62C0; ör. yerden
    kalkış). KAYNAK, **oyunda denenmedi**; tablo ROM verisinde, hangi dosyayı seçeceği bilinmiyor.
  - `0`: güreşçiyi sahneye geri verir; sahnenin kendi animasyonu (son aktör adımındaki, ör. `stand`) kaldığı yerden döner.
  - Gecikme: komutun adımı çalıştıktan sonra beklenecek kare (aynı anda en fazla 4 gecikmeli ANIM).
- **MOVE** – iki kişilik hareket: iki dosya aynı karede başlar. Alanın yeri: eklenti 0. karede iki olasılığı da oyunun
  sürücüsüyle dener ve gövdeler ayrık kalanı seçer:
  - ortak başlangıç noktası: alan, saldıranın yerinde ve yönünde (repo'daki `native_test` böyle oynatır);
  - kendi başlangıç noktası: alan, saldıranın 73,5 birim önünde, ona dönük (önden kilitlenme mesafesi).
- **BELT** – güreşçinin vücuduna oyunun girişlerde taşınan kemerini bağlar (`set_belt_model`, gövde düğümü 3; kostüm
  bitleri `scene_men_costumes`). Modeli henüz yüklenmemişse oyun, modeli kurarken takar. `−1` kemeri kaldırır.
  - Kemer `0` büyük olasılıkla WWF şampiyonluk kemeri (`set_belt_carrier` 0'ı bazı güreşçiler için 7 ve 8'e çevirir, KAYNAK).
  - 1–8'in hangi kemer olduğu **bilinmiyor**.
  - Kemerin belde mi omuzda mı göründüğü **oyunda görülecek**.

**Bilinen animasyon dosyaları** (değer = dosya − 10000):

| Hareket | Saldıran | Alan | Kaynak |
|---|---|---|---|
| Stone Cold Stunner | `4318` (0x37EE) | `4319` (0x37EF) | DOCUMENTED (`native_test/tools/export.py:20`, oyunun hareket kayıtlarından) + Snapshot 1 (sahne ID 32/33). **M4 kaydında oynadı**: hizalı, iç içe geçmeden |
| Rock Bottom | `4330` (0x37FA) | `4331` (0x37FB) | DOCUMENTED (export.py) |
| Clothesline | `3381` (0x3445) | `3383` (0x3447) | DOCUMENTED (export.py) |
| Suplex | `3235` (0x33B3) | `3237` (0x33B5) | DOCUMENTED (export.py; alanın dosyası +2) |
| Yumruk / darbe alma | `5044` (0x3AC4) | `5031` (0x3AB7) | DOCUMENTED (export.py); ikili dosya değil: iki ayrı ANIM |
| Tekme | `6867` (0x41E3) | – | DOCUMENTED (export.py) |
| Yerden kalkış | `2153` (0x2F79), `2158` (0x2F7E) | – | DOCUMENTED (export.py; `native_test` ikili hareketten sonra 2153'ü oynatır). 2153 **M4 kaydında oynadı** (Rock'ın kalkışı) |
| Ringe tırmanma (apron → ring, M4R) | `2122` (0x2F5A); yetenek bitlerine göre `2123`–`2127` | – | KAYNAK (durum 111, `lifted_changed.inc:18528`). Oyunda denenmedi |
| Köşeye çıkma (ring içinden) | `2084`–`2087` (0x2F34–0x2F37) | – | KAYNAK (durum 10, lifted.cpp:238392). Yatay kayma oyunun kodunda: sahnede direğe çıkmaz. Kullanma (aşağıda) |
| Köşe tepesinde bekleme / apron tarafından çıkma / iniş | `2092` / `2093`–`2096` / `2089`, `2090`, `2097`, `2098` | – | KAYNAK (aynı durum). Denenmedi |
| Düşme / yerde | sahne ID 29 (0x3121) / 30 (0x3127) | – | Snapshot 1 (oyunun sahne animasyonları: `do` ile) |
| Duruş / yürüyüş / koşu | `1737` / `1752` / `7523` | – | DOCUMENTED (export.py) |
| Chokeslam | **bilinmiyor** | **bilinmiyor** | Hareket numarası belli (Huge Chokeslam 1520, `mod/NOTES.md`), dosyaları ROM'daki hareket kayıtlarında |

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
   çömelik kaldı → M4R'de −9 ile erken kaldırılır (aşağıda).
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
- **R37:** Yere düşüren hareketlerde alana `bitiş 1` ver: hareket bitince yerde kalır. Kaldırmak için kalkış dosyası
  (2153) ya da `−9`, sonra `ANIM güreşçi 0`.
- **R38 (M4R'de düzeltildi):** Süreler sahne karesidir: **30 kare ≈ 1 sn** (M4 kaydı). Eklenti bir dosyanın kaç kare
  sürdüğünü önceden bilmez. Hareketin bitmesini sessiz duraklamayla bekle (R43). M4 kaydı: Stunner'ın saldıran yarısı
  MOVE'dan ≈ 67–75 kare sonra oturuşta biter.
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

### Hareket sonrası ve animasyon geçişleri (M4R)

Bütün bunlar **mevcut komutlarla** yapılır; M4R yeni komut eklemedi.

| İstenen | Nasıl | Durum |
|---|---|---|
| İki kişilik hareket | MOVE saldıran, alan, iki dosya, bitiş 1 (R36 mesafesiyle, yüz yüze) | M4 kaydında oynadı |
| Hareketi uygulayanı ayağa kaldırmak | ANIM saldıran `−9` bitiş 1, gecikme ≈ saldıran yarısının süresi (Stunner: 85); sonra sessiz duraklama ve ANIM saldıran 0 | **Oyunda denenmedi** (−9) |
| Hareketi alanı son karede tutmak | MOVE bitiş 1 ve alanı segment sonuna kadar **hiçbir adımda adlandırmamak** (R45) | M4 kaydında oynadı (Rock 2153 verilene kadar yerde kaldı) |
| Belirli süre yerde bırakmak | Alanı tutarken sessiz duraklama ya da öbürünün adımları; kaldırmak için 2153 (ya da −9) bitiş 1, bekleme, ANIM 0 | M4 kaydında oynadı |
| Animasyondan animasyona geçiş | Yeni ANIM doğrudan: eklenti gövdeyi kemiklerin olduğu yerde tutar (ışınlanma yok), oyunun sürücüsü ilk 5 karede yumuşatır | KAYNAK + M4 kaydı |
| Hareketten sonra yürüyüş | ANIM 0 (geri ver) → `5B060000` (R44c) → WALK (durduğu yerden başlar, R39) | **Oyunda denenmedi** |
| Hareketten sonra taunt | Geri verdikten sonra `{"who": X, "do": "taunt"}`: güreşçinin kendi duruş tauntı (sahne animasyonu 18 = hareket listesinin 227. kaydı; `taunt 2`–`4` = 19–21, `win taunt` = 24). Derleyici varsayılan olarak 120 kare bekler | Taunt oyunun kendi adımı; bu projede **oyunda denenmedi** |
| Ring köşesine yürüme | WALK köşenin önüne (ör. (180, 90, −180), iplerin içi < 205) | **Oyunda denenmedi** |
| Köşeye çıkıp taunt | Desteklenmiyor (aşağıda) → ring içinde köşenin önünde ayakta taunt | NOT SUPPORTED (şimdilik) |
| Bu sırada öbürünün animasyonuna dokunmamak | ANIM/MOVE yalnız adı verilen güreşçiye uygulanır; öbürünün aktör adımları onu bozmaz. Tek tehlike, herkese aktör komutu yazan adımlar (R35) | KAYNAK + `check.py` |

**Stunner ve sonrası** (M4R demosu, M4R-9 ve M4R-10):

```json
{"who": "stv", "do": "walk", "mark": 96, "wait": true},
{"raw": "7E000401"}, {"raw": "7C000034"}, {"raw": "7C000090"}, {"raw": "7D000010"}, {"raw": "7C001000"},
{"who": "stv", "do": "stand"},
{"camera": "two", "on": ["rck", "stv"]},
{"raw": "7E000200"}, {"raw": "7D000050"}, {"raw": "7C000235"}, {"raw": "7D000450"}, {"raw": "7D000050"}, {"raw": "7C000180"}, {"raw": "7D000010"},
{"raw": "5B000000"}, {"raw": "7E000D00"}, {"raw": "7C000001"}, {"raw": "7C000000"}, {"raw": "7C004318"}, {"raw": "7C004319"}, {"raw": "7C000001"},
{"raw": "5B000000"}, {"raw": "7E000A00"}, {"raw": "7C000085"}, {"raw": "7C000000"}, {"raw": "7C000050"},
{"raw": "5B000000"}, {"raw": "7E000A00"}, {"raw": "7C000087"}, {"raw": "7C000000"}, {"raw": "7C000080"},
{"raw": "5B000000"}, {"raw": "7E000C00"}, {"raw": "7C000001"}, {"raw": "7D000009"}, {"raw": "7C000001"}, {"raw": "7C000085"},
{"raw": "5B8C0000"},
{"raw": "5B000000"}, {"raw": "7E000C00"}, {"raw": "7C000001"}, {"raw": "7C000000"}, {"raw": "7C000000"}, {"raw": "7C000000"},
{"camera": "two", "on": ["rck", "stv"]},
{"raw": "7E000200"}, {"raw": "7C000020"}, {"raw": "7C000270"}, {"raw": "7D000760"}, {"raw": "7C000020"}, {"raw": "7C000210"}, {"raw": "7D000060"},
{"raw": "5B000000"}, {"raw": "7E000A00"}, {"raw": "7C000082"}, {"raw": "7C000000"}, {"raw": "7C000000"},
{"raw": "5B2D0000"},
{"who": "stv", "do": "walk", "mark": 96, "wait": true},
{"raw": "7E000401"}, {"raw": "7C000180"}, {"raw": "7C000090"}, {"raw": "7D000180"}, {"raw": "7C000165"},
{"who": "stv", "do": "stand", "wait": 10},
{"raw": "5B000000"}, {"raw": "7E000A00"}, {"raw": "7C000077"}, {"raw": "7C000000"}, {"raw": "7C000015"},
{"who": "stv", "do": "taunt"},
{"who": "stv", "do": "stand", "wait": 60}
```

Sırasıyla:
1. Austin (1) Rock'ın (0) 74 birim önüne yürür, ona döner (R36).
2. Kesme: ikili çekim. MOVE: Stunner; ikisi de son karede kalır. Darbe anında tepki 85 (gecikme 50), sonra 87 (80).
3. 85 kare sonra (saldıran yarısı oturuşta bittiğinde) Austin'e `−9`: oyunun bu bitiş pozundan sonra oynattığı kalkış
   (tablo 0x800F62C0); son karede kalır.
4. `5B8C0000` (140 kare) sonra Austin sahneye geri verilir: ayakta durur. **Rock hiç adlandırılmaz:** Stunner'ın son
   karesinde yerde kalır.
5. Kesme: geniş çekim; tepki 82; `5B2D0000` (45 kare); Austin köşenin önüne yürür, tepki 77, kendi tauntı. Rock segment
   sonuna kadar yerde.

**−9 oyunda doğal görünmezse** (Austin'in kalkışı yanlış ya da hiç oynamazsa) iki yedek yol: (a) `{"raw": "7D000009"}`
yerine kalkış dosyası `{"raw": "7C002153"}` (sırt üstünden kalkış; oturuştan uygun olmayabilir), (b) −9 bloğunu sil:
Austin 140 karede geri verilir ve oyunun sürücüsü pozu 5 karede ayakta duruşa yumuşatır (hızlı bir geçiş).

**Köşeye çıkma (M4R araştırması, KAYNAK):** oyunun köşeye çıkışı (durum 10, lifted.cpp:238392) dosyaları oynatır (ring
içinden `2084`–`2087`; tür = hareket bayrağı ve yetenek biti; tepede bekleme `2092`; apron tarafından `2093`–`2096`; iniş
`2089`, `2090`, `2097`, `2098`). Ama direğe yatay kaymayı ve yükselmeyi dosya değil oyunun kodu yapar
(`start_placement_slide`); sahnede bu kod çalışmaz, güreşçi zeminde "tırmanır". Köşe tauntı oyunda hareket 11240
("Taunt 008"); dosyası bilinmiyor ve oyunun güreşçilerinin taunt yuvalarında köşe tauntı yok. → **Şimdilik desteklenmiyor.**
Yapılabilmesi için eklentiye kayma ve yükseklik eklenmeli (ölçüm ister, sonraki bir milestone).

**Geçiş kuralları:**
- **R45 – alanı yerde tutmak:** MOVE'a bitiş 1 ver ve segment sonuna kadar alanı adlandırma: ne aktör adımı, ne `say`,
  ne `ANIM 0`, ne `place`, `if` ya da anlatıcı balonu (R34, R35). Eklenti onu yalnız sahne sürerken tutar; sahne bitince
  (maç başlarken) hiçbir etkisi kalmaz (KAYNAK: tutma yalnız sahne adımı 0x2A'da çalışır, bir sonraki sahnenin kurulumu
  temizler).
- **R46 – saldıranı kaldırmak:** Saldıranın son karesi (Stunner: oturuş) uzun tutulursa doğal görünmez (M4 kaydı). Ona
  saldıran yarısı biter bitmez `−9` ver; sonra en az 30–60 kare bekleyip geri ver.
- **R47 – geçiş sırası:** geri ver → `5B060000` → WALK/TURN → `{"who": X, "do": "stand"}` → taunt ya da konuşma. Bir
  güreşçiyi geri vermeden onu adlandıran adım yazma (R34).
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
| `taunt`, `taunt 2`–`4`, `win taunt` (18–21, 24) | Güreşçinin kendi tauntları | Bu projede denenmedi (M4R demosunda `taunt`) |
| `shout` 5, `point` 6, `interview` 7, `shrug` 8, `rub face` 9, `turn away` 11, `drink` 13, `punch` 15, `fist up` 16, `arms up` 17, `hurt` 23, `hold out mic` 27, `swing` 28, `fall` 29, `down` 30, `get up` 33, `bring it` 41 | Derleyicinin adları | Denenmedi; duygusal tepkiler sonraki bir milestone'da |
| `laugh` (14) | **Gülme değil**: maçtaki sersemleme (çöküyormuş gibi) | KAYNAK + kullanıcının M1 öncesi testi. **Kullanma** |
| ANIM `4318` / `4319` | Stunner saldıran / alan | M4 kaydında oynadı |
| ANIM `2153` | Yerden kalkış | M4 kaydında oynadı |
| ANIM `2122` | Apron → ring tırmanma | Denenmedi (M4R demosu) |
| ANIM `−9` | Oyunun bitiş pozuna göre sonraki animasyonu | Denenmedi (M4R demosu) |
| ANIM `4330`/`4331`, `3381`/`3383`, `3235`/`3237`, `5044`, `5031`, `6867` | Rock Bottom, clothesline, suplex, yumruk, darbe alma, tekme | DOCUMENTED; denenmedi |

**Seyirci tepkisi testi:** `stories/nmu_m4_crowd_test.json` ("NMU M4 CROWD TEST"). Seyirci döngüsünü kısar (MIX 24), sonra
her balonda tek bir tepki çalar: balon açıldıktan 20 kare sonra, oyunun düzeyinde, 69'dan 88'e. Sonuçlar §2.6'da.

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
| 85 | Kısa patlama ("ooh"?) | Çok kısa, hızlı başlar (0,3 sn), düşük frekans payı yüksek | Orta (−20,5) | 1,60 sn | Darbe, büyük hareketin anı | Unverified |
| 86 | Kısa patlama? | 85'e çok benzer | Orta (−19,6) | 1,60 sn | Darbe, kısa tepki, kemerin gösterilmesi | Unverified |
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
| Seyirci döngüsü (ses 0x57) | MIX ikinci değer (§2.4) | Sürekli kalabalık uğultusu | **In-Game Verified** (M3.1) |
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
| Saldırı, darbe | 85 / 86 | Darbe anında, gecikme 0–10 |
| Büyük hareket | 85 (an) + 87 (30–60 kare sonra) | M4R demosu |
| Kemerin gösterilmesi | 86 ya da 72 | |
| Seyirciye taunt | 77 | |
| Yüz yüze | 81 ya da 71 | |
| Konuşmalar arası | 70, 72, 74, 76, 80, 86 dönüşümlü; düzey 60–90 | Aynı tepkiyi art arda kullanma |

CROWD örneği (bir sözün ardından tepki 86, oyunun düzeyinde, hemen):
`{"raw": "5B000000"}, {"raw": "7E000A00"}, {"raw": "7C000086"}, {"raw": "7C000000"}, {"raw": "7C000000"}`.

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

### 7.5 Promo ve seyirci tepkileri (M4R; statik, oyunda denenmedi)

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

- `nmu-lab/directing/stories/nmu_m1_directing_demo.json` (**M4R**, şu anki, canon dışı, menüde "NMU M4R DIRECTING DEMO"):
  The Rock'ın oyunun kendi girişi (kemerle), koridordan ringe (FOLLOW, apron kesmesi, ANIM 2122), promo ve farklı seyirci
  tepkileri, Austin'in müziğiyle kesinti, sahnede `tron` ve yürüyüş, koridordan ringe, yüz yüze diyalog, Stunner (MOVE),
  Austin −9 ile kalkar, Rock yerde kalır, geniş çekim, Austin köşenin önünde taunt, son. §2.3, §2.5 ve §7.5 bu demodan.
  Kod adları M4R-1 … M4R-10.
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
yok, §2.3); kesintisiz sahne → rampa → ring yürüyüşü; köşeye çıkma ve köşede taunt (yatay kayma ve yükseklik, §2.5); tema
dosyasının ses düzeyi; seyirci tepkilerinin kesin türleri (yalnız 79 kesin, §2.6); oyunun kendi girişinde özel kamera;
4'ten fazla kişi; yeni mekânlar; yeni animasyon dosyaları. M4.1: kemeri elde tutma ve havaya kaldırma, sandalye ve diğer
objeler (güvenli bir obje kataloğu testiyle), Chokeslam gibi dosyası bilinmeyen hareketler. Duygusal tepki animasyonları
(şaşırma, öfke, alay, alkış) sonraki bir milestone'da. Yol haritası: `nmu-lab/RESEARCH_REPORT.md` §7.
