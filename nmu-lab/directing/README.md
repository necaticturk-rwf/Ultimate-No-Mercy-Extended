NMU DIRECTING - MILESTONE 4.5 (M4.5): BEŞ GÜREŞÇİ
=================================================

Ultimate No Mercy 0.87.0 (Windows) için bir eklenti (add-on). Story Mode'a, zaten kullandığın hikâye JSON'u içinde
yazılan yönetmen komutları ekler:

  M1:      POS (konum ve yön), FACE (anında yön), CAM (sabit özel kamera)
  M2:      WALK (yürüme/koşma yolu), TURN (yerinde dönüş), GLIDE, ORBIT, FOLLOW (hareketli kameralar)
  M3/M3.1: MUSIC (giriş müziği başlat/kısarak durdur), CROWD (seyirci tepkisi), MIX (ses düzeyleri)
  M4/M4R2: ANIM (animasyon dosyası, taunt), MOVE (iki kişilik hareket), BELT (kemer)
  M4.5:    EXTRA (beşinci-sekizinci güreşçi: getir, yerleştir, döndür, gönder), XWALK (onun yürüyüşü ve dönüşü)

M4.5 (eklenti 0.6.0):
  * Sahnenin dört güreşçisinin (0-3) yanına eklentinin dört güreşçisi (4-7). ANIM, MOVE, FOLLOW ve MUSIC 4-7'yi de
    alır. Ek güreşçiye kemer, oyunun girişi ve kendi balonu yok (anlatıcı balonu kullanılır).
  * Düzeltme: ANIM 1-60 artık gerçekten sahnenin kendi animasyonunu (ör. 18 = güreşçinin tauntı) oynatır. 0.5.0 bu
    sayıyı yanlış tablodan okuyordu; M4R2 demosundaki son taunt bu yüzden farklı görünebilir.
  * Üç demo: A (beş kişi görünür), B (beş kişi tek tek yönetilir), C (D-Generation X pususu, canon dışı).
  * Ayrıntılar: NMU_DIRECTING_REFERENCE.md §2.8 ve M45_ACTOR_CAPACITY_REPORT.md.

Bu komutları kullanmayan hikâyeler eskisi gibi oynar. Oyunun programına ve ana moda dokunulmaz. 93 mevcut hikâye
değişmeden oynar (statik denetim).

DURUM: GitHub'da otomatik derlendi ve denetlendi (iki 0.87.0 derleyicisi, eklentinin kodu demoların komutları ve
oyunun belleğinin bir simülasyonu üzerinde kare kare, mevcut 93 hikâye, .bat dosyaları). Oyunda doğrulananlar: M1.2,
M2, M3, M3.1 ve M4 Revision 2 (senin onayınla). M4.5 (EK GÜREŞÇİLER, EXTRA, XWALK, ANIM 1-60 DÜZELTMESİ) OYUNDA
HENÜZ DENENMEDİ.


1. KURULUM
----------

1. NMU-Directing-M4.5.zip dosyasını Ultimate No Mercy klasörüne ("Ultimate No Mercy.exe" dosyasının olduğu klasör)
   çıkar.
2. "1 - Install NMU Directing.bat" dosyasına çift tıkla. Altı dosya kopyalanır:
     assets\mods\nmu_directing.nrm         eklenti (0.6.0)
     stories\nmu_m45_a_visibility.json     Demo A  (menüde NMU M45 A FIVE VISIBLE)
     stories\nmu_m45_b_directing.json      Demo B  (menüde NMU M45 B FIVE DIRECTED)
     stories\nmu_m45_c_dx_ambush.json      Demo C  (menüde NMU M45 C DX AMBUSH)
     stories\nmu_m1_directing_demo.json    M4R2 demosu (değişmedi; karşılaştırma için)
     stories\nmu_m4_crowd_test.json        seyirci testi (değişmedi)
   Başka hiçbir şeye dokunulmaz: kayıt, ayar ya da senin bir hikâyen değişmez. Önceki sürümün üzerine yazar.

Kaldırmak için:
  "2 - Remove the add-on only.bat"   yalnızca eklenti silinir; hikâyeler kalır ve yedek adımlarını oynar
  "3 - Remove everything.bat"        eklenti ve beş hikâye silinir


2. OYUNDA TEST (SESLİ OBS kaydı; sırayla A, B, C)
-------------------------------------------------

Her demo ringde başlar (giriş yok), herhangi bir güreşçiyle seçilir; sonunda normal bir maç gelir (sonucu ayarlı
değil). Mr. Ass eklentinin ek güreşçisidir (güreşçi 4); diğer dördü sahnenin kendi güreşçileri.

DEMO A - "NMU M45 A FIVE VISIBLE" (yaklaşık 1 dakika)
  M45A-1  Önden geniş çekim: Austin ortada, çevresinde Triple H, X-Pac, Road Dogg, Mr. Ass.
  M45A-2  Yandan geniş çekim.
  M45A-3  Her biri ayrı yöne bakar (Austin arkasını döner; Triple H ve Mr. Ass kameraya).
  M45A-4  Hepsi Austin'e, Austin Mr. Ass'e döner.
  BAK: BEŞİ DE aynı anda görünüyor mu? Mr. Ass'in modeli, dokusu, kostümü ve başı (şapka/maske) normal mi?
       Kimse birbirinin içinde değil mi? Mr. Ass dönüyor mu?

DEMO B - "NMU M45 B FIVE DIRECTED" (yaklaşık 2 dakika)
  M45B-0  Beş kişi bir yayda, geniş çekim.
  M45B-1..4  Sırayla Austin, Triple H, X-Pac, Road Dogg: orta çekim, kameraya döner, birkaç adım yürür, kendi
          tauntını BİR KEZ yapar (seyirci alkışı), yakın çekimde repliği, geniş çekimde yerinde geri döner.
  M45B-5  Mr. Ass aynısını eklentinin komutlarıyla yapar: kameraya döner, yürürken kamera onu takip eder, tauntı
          sırasında kamera etrafında döner, repliğinde kamera yavaşça yaklaşır ve konuşma hareketi yapar, sonra
          yerinde döner.
  M45B-6  Beşi birden kameraya döner. Son.
  BAK: Mr. Ass yürürken kayıyor mu, ışınlanıyor mu? Kendi tauntı mı oynuyor? Takip eden ve dönen kamera onu
       kadrajda tutuyor mu? Konuşma hareketi yalnız repliğinde mi? Diğer dördünün tauntları doğru mu?

DEMO C - "NMU M45 C DX AMBUSH" (canon dışı, yaklaşık 1 dakika)
  Beş kişi geniş çekimde; Triple H: "You're surrounded, Austin..."; Austin: "Then I guess I'll have to go through
  all four of you." Sonra sırayla: Triple H yumruk, Road Dogg yumruk, X-Pac tekme (her birinde Austin sarsılır);
  Mr. Ass yürüyüp Austin'e STUNNER yapar ve kalkar; Austin yerde kalır; Triple H taunt; son geniş çekim.
  BAK: Vuruşlarda mesafe doğru mu (boşluğa vurma ya da içine girme)? Mr. Ass'in Stunner'ında iki gövde hizalı mı?
       Austin sonuna kadar yerde mi? Vurmayanlar görünür kalıyor mu? Seyirci sürekli yuhalamıyor mu?

HEPSİNDE:
  * Ekran beyaza kapanırken Mr. Ass son anda kaybolur (beklenen, bilinen sınır: kapanışın son ~4 karesi).
  * Demodan sonraki MAÇ normal yükleniyor mu (girişler, modeller, görüntü bozulması yok)? Maçı oynamana gerek yok:
    girişleri görünce oyundan çıkabilirsin.
  * Bir demoyu iki kez arka arkaya oynat (ör. A'yı): ikinci seferde de beşi görünüyor mu, oyun yavaşlıyor ya da
    çöküyor mu?
  * İsteğe bağlı: M4R2 demosunun son bölümü (Austin'in tek tauntı) önceki gibi mi? (ANIM 1-60 düzeltmesi.)

Sonra gönder:
  * sesli kayıt (ya da her demo için birkaç söz).
  * NoMercyRecompiled.log (%LOCALAPPDATA%\NoMercyRecompiled içinde, ya da portable.txt kullanıyorsan oyun
    klasöründe). İçindeki "second: 600.. KB in use" satırları ek güreşçinin kurulup bırakıldığını gösterir (600 ile
    başlayan sayı eklentinin kodudur, bellek değil). Klasör yollarında Windows kullanıcı adın görünebilir.


3. NASIL ÇALIŞIR (kayıt için)
-----------------------------

Oyuna göre her yönetmen sözcüğü, hiçbir şeyi atlamayan bir sahne "seçim testidir" (op 0x7_); oyun onu yok sayar.
Eklenti 0.87.0'ın derlenmiş iki yerine kanca atar (M1.1'den beri aynı): func_80106AB0 ve func_8010DD38.
M4.5: oyunun sahne katmanı dört güreşçilik (derleyiciler, 4 kayıt, 4 girişlik diziler, önyüzün döngüleri); altındaki
model katmanı 32 slotlu. Eklenti ek güreşçiyi model slotu 4-7'de oyunun kendi fonksiyonlarıyla kurar
(build_slot_model, load_actor_moveset), her kare oyunun pose_and_light_scene_actor'ı ile çizer ve sahne bitmeden
bırakır (free_model_slot). Sahnenin dört girişlik dizilerine hiç yazmaz; yer yoksa güreşçiyi getirmez.
Kaynak: nmu-lab/directing/src/nmu_directing.c. Denetimler: nmu-lab/directing/tools/check.py.
