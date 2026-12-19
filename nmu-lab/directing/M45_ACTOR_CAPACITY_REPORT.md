# M4.5 — Dört güreşçi sınırı ve beşinci güreşçi: teknik araştırma raporu

> **DÜZELTME (M4.5 Revision 1, 2026-12-18):** M4.5 oyun testinde başarısız oldu: üç demo da beyaz ekranda kaldı ve oyun çöktü (erişim ihlali, ek güreşçinin tek karelik kurulumunun içinde). Bu rapordaki "temiz", "güvenli", "sızıntı yok", "çökmez", "reddeder" gibi ifadeler yalnız statik simülasyona dayanıyordu ve **doğrulanmamıştır**. §1'deki sınır kaynakları (KAYNAK) geçerli; uygulama yöntemi R1'de değişti. İnceleme ve yeni yöntem: `M45R1_ROOT_CAUSE.md`. **R1 testi (2026-12-18):** T0–T2 geçti, T3 aynı yerde çöktü
> (`build_slot_model(4, 0, 0)` içinde); motorun model katmanı 32 slotlu, sorun slot 4'ün önyüzde kurulma koşullarında
> (`M45R1_ROOT_CAUSE.md` §12). **R2 (2026-12-19):** çökme dökümüne göre neden, slot 4'ün maç başında hazırlanmayan el
> tamponları (`keep_hand_pictures` 0 adresine yazdı); motorun temel bir sınırı değil. Düzeltme 0.6.2'de; **oyunda T0, T3, T4, T5 geçti
> (2026-12-19): beş kişilik statik sahne doğrulandı** (`M45R1_ROOT_CAUSE.md` §13, §14). Dinamik kullanım ve 6–8 doğrulanmadı.

Ultimate No Mercy 0.87.0, NMU Directing 0.6.0. Temel: M4R2 (`ab2c9b0`, eklenti 0.5.0, kullanıcı tarafından oyunda
onaylandı). Dal: `claude/peaceful-einstein-p3z5tg`. Durum etiketleri: KAYNAK (SOURCE VERIFIED), STATİK (kare kare
simülasyon), OYUN TESTİ GEREKİR (REQUIRES IN-GAME TEST), DESTEKLENMİYOR (NOT SUPPORTED).

**Sonuç:** Dört sınırı tek bir yerde değil, üç katmanda: derleyiciler, önyüzün (menü/sahne) sahne katmanı ve
önyüzün model yükleme döngüleri. Altındaki model katmanı ise maç motorunundur ve 32 slotludur. Beşinci–sekizinci
güreşçi, sahnenin 4 girişlik dizilerine dokunmadan, **eklentinin kendi güreşçisi** olarak model slotları 4–7'de
oyunun kendi fonksiyonlarıyla kurulabilir. Bu yapıldı (EXTRA, XWALK). Statik simülasyonda temiz; **oyunda denenmedi**.

## 1. Sınırın kaynakları

| Katman | Kanıt | Sınır | Durum |
|---|---|---|---|
| Hikâye derleyicileri | `mod/gen/storyc.py:255`, `exe/WWFNoMercyRecomp/src/main/arcade_stories.cpp:766`: "a scene shows 4 Superstars at most"; aktör adımı (op 0x20) aktörü düşük 4 bitte, kamera hedefi 4 bitlik maskede tutar | 4 | KAYNAK |
| Sahne kayıtları | `allocate_scene_actors` (func_800E5C30, lifted.cpp:73711): 4 × 0x318 bayt (`SceneActor`, lifted.cpp:7782) | 4 | KAYNAK |
| Sahnenin aktör dizileri | scene_cast_values 0x80104CD8, scene_men_costumes 0x80133C96, story_cast_belts 0x800BD5A2, işaretler, ekran maskesi (0x0F): 4 girişlik; arkalarında başka değişkenler var | 4 | KAYNAK |
| Önyüz döngüleri | `update_front_end_actors` (lifted.cpp:76216), `draw_front_end_frame` (59397), `set_up_front_end_models` (59157), `free_models_after_front_end` (59289): 0..3 | 4 | KAYNAK |
| Animasyon akışları | `init_animation_streams` (func_80011D64, lifted.cpp:31291): slot 0..$gp−1; önyüzde $gp = 4 → slot 4+ akışı yok | 4 | KAYNAK |
| Sahne modeli yükleme | `step_actor_model_load` (lifted.cpp:76042): kostüm görünümü yoluyla, 4 girişlik dizilerden | 4 | KAYNAK |
| Model katmanı | slot dizileri 0x805254A0 + slot × 0xB24 vb.: 32 slot (altı kişilik motorun dizileri) | 32 | KAYNAK |
| Çizim | büyük görüntü listeleri (`rw_dltab`, 0x15000 bayt; mod/src/draw.c), çizim listesi 4800 nesne, kayıt havuzu 3372 (start_graphics, lifted.cpp:19427) | yeterli | KAYNAK |
| Bellek | yığın (heap_alloc); doku belleği | bilinmiyor | OYUN TESTİ GEREKİR |

Maç motorunun dört (ya da altı) kişilik kapasitesine dokunulmadı; sahne sınırı maç sınırından bağımsız değil, ama
ek güreşçi yalnız önyüzde ve maç kurulmadan önce bırakılıyor.

## 2. Çözüm: eklentinin ek güreşçisi (0.6.0)

- **Kayıt:** eklentinin belleğinde kendi 0x318 baytlık kaydı (allocate_scene_actors'ın kurduğu gibi). Mod belleği
  RDRAM'dadır (librecomp `mods.cpp`), oyun onu okuyabilir.
- **Akış:** init_animation_streams'in kurduğu gibi, yığından 2 × 0x80 bayt.
- **Model:** oyunun `build_slot_model` (func_800140B4, lifted.cpp:32003), maçtaki gibi; hareketler
  `load_actor_moveset` (func_800E7C18, lifted.cpp:77713) — bu yüzden ANIM 1–60 onun kendi dosyaları.
- **Çizim:** her kare oyunun `pose_and_light_scene_actor` (func_800E6274, lifted.cpp:74443), kayıt tabanı tek çağrı
  için onun kaydına çevrilerek. Görünürlük: `show_model_whole` (func_80014E44).
- **Bırakma:** model gizlenir, 2 kare sonra `free_model_slot` (func_80014678, lifted.cpp:32143) ve tamponlar
  (heap_free). Tetikleyiciler: EXTRA 0, `place`, kapanış (play_scene_script 0x2C–0x2E, lifted.cpp:138397; ekran
  0xB0'ı geçince), sahneden çıkış, yeni sahne. Slot oyun tarafından yeniden kurulduysa yalnız tamponlar.
- **Ret:** yığında < 384 KB, kayıt havuzunda < 520, çizim listesinde < 320 boş yer → kurulmaz.
- **Kancalar:** değişmedi (func_80106AB0, func_8010DD38). Yeni içe aktarma: `recomp_arcade_heap_note` (programın
  mevcut dışa aktarımı, arcade_host.cpp:70) — log'a yığın satırı.
- **Düzeltme:** ANIM 1–60 artık sahne tablosundan (0x8012588C) çevriliyor; 0.5.0 sayıyı doğrudan güreşçinin tablosuna
  gönderiyordu (M4R2 demosundaki taunt etkilenebilir; OYUN TESTİ GEREKİR).

## 3. Beşinci güreşçinin komutları

| Komut | Durum |
|---|---|
| Görünme, yer, yön (EXTRA; EXTRA −1 = POS/FACE) | STATİK |
| Yürüme, koşma, yerinde dönüş (XWALK) | STATİK |
| ANIM, MOVE (saldıran ya da alan), FOLLOW, MUSIC, yön 1004–1007 | STATİK |
| CAM, GLIDE, ORBIT (koordinatla) | STATİK |
| Replik (anlatıcı balonu + ANIM 4) | STATİK |
| BELT, oyunun aktör/kamera/`say who`/`entrance` adımları | DESTEKLENMİYOR (4 girişlik diziler, derleyici) |

## 4. Başarısız ya da reddedilen yollar

1. Derleyicileri ve 4 girişlik dizileri 8'e genişletmek: dizilerin arkasındaki değişkenlerin üzerine yazar
   (bellek bozulması), oyunun motorunu değiştirir, 93 hikâyeyi etkiler. Reddedildi.
2. `free_models_after_front_end` (func_800DA388) üzerine kanca: 0.87.0'ın 48 derlenmiş kanca yerinden biri değil
   (lifted_changed.inc:24166 `lift_hook_places[48]`). Yapılamaz → temizlik kararma sırasında.
3. Sahnenin kendi yükleme yolu (kostüm görünümü): 4 girişlik dizilere bağlı. Maç yolu seçildi; şapka/maske farkı
   olabilir (OYUN TESTİ GEREKİR).
4. Dekoratif kopya / sahte aktör: kullanılmadı.

## 5. Statik denetim ve gerileme sonuçları (`tools/check.py`, 86 denetim, hepsi geçti)

- Üç demo da iki 0.87.0 derleyicisinde aynı bayt; bloklar iyi biçimli; sahne beklemesi yok.
- Kare kare simülasyon (iki güncelleme sırasıyla): ek güreşçi adımından bir kare sonra bir kez kurulur, her kare
  çizilir, beş kişi aynı anda ekranda (A, B, C), XWALK noktasında ve istenen yönde biter, kapanışta bırakılır; model,
  akış ve yığın blokları sahne bitmeden geri verilir; 4 girişlik dizilerin arkasındaki bekçi değerleri bozulmaz.
- Geçersiz girdiler (güreşçi 8/3, Superstar 5000, kostüm 4, olmayana −1/XWALK/ANIM/MOVE, BELT 4, MUSIC 6): hiçbir şey
  kurulmaz. Yeniden getirme (iki kez oynatılan sahne) ve "yığın dolu" reddi: sızıntı yok.
- Gerileme: mevcut **93 hikâyede eklenti hiçbir şeyi değiştirmez**; M4R2 demosu ve seyirci testi denetimleri geçer;
  hook tablosu iki derlenmiş yer, hiçbir şey değiştirilmedi.
- Kamera: en yüksek baş 0,36 (sınır), kameranın güreşçiye en yakın uzaklığı 141 birim; en yakın iki güreşçi 105
  (C) / 114 (B) birim (MOVE ve vuruş çiftleri hariç).

**Statik denetim görüntüyü ve sesi doğrulamaz. M4.5, kullanıcı oyunda beş güreşçiyi aynı anda görüp onaylayana kadar
tamamlanmış değildir.**

## 6. Altı–sekiz güreşçi

Kod 4–7'yi destekler ve simülasyonda dört ek güreşçi birlikte kurulup bırakılabilir. Belirleyici olan oyunda doku ve
yığın belleği: her ek güreşçi bir maç modeli kadar yer alır. Öneri: M4.5 onaylandıktan sonra tek bir 6 kişilik
görünürlük sahnesi; log'daki 6005x (ret) satırına bak. 6–8'i üretimde onaydan önce kullanma.
