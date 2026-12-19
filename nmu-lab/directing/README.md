NMU DIRECTING - M4.5 REVISION 2 - TANI PAKETİ (DIAGNOSTIC BUILD)
================================================================

Ultimate No Mercy 0.87.0 (Windows) için eklenti (add-on), sürüm 0.6.2. Story Mode'a, kullandığın hikâye JSON'u
içinde yazılan yönetmen komutlarını ekler:

  M1:      POS (konum ve yön), FACE (anında yön), CAM (sabit özel kamera)
  M2:      WALK (yürüme/koşma yolu), TURN (yerinde dönüş), GLIDE, ORBIT, FOLLOW (hareketli kameralar)
  M3/M3.1: MUSIC (giriş müziği başlat/kısarak durdur), CROWD (seyirci tepkisi), MIX (ses düzeyleri)
  M4/M4R2: ANIM (animasyon dosyası, taunt), MOVE (iki kişilik hareket), BELT (kemer)
  M4.5:    EXTRA, XWALK (beşinci güreşçi) - DENEYSEL, M4.5'te oyunda çöktü
  R1:      DIAG (yalnız tanı testleri için)

DURUM
  M4 Revision 2 ............ ONAYLANDI / OYUNDA DOĞRULANDI (son onaylı sürüm, eklenti 0.5.0)
  M4.5 (0.6.0) ............. OYUN TESTİNDE BAŞARISIZ (üç demo: beyaz ekran, çökme)
  M4.5 Revision 1 (0.6.1) .. T0, T1, T2 GEÇTİ; T3 ÇÖKTÜ; T4/T5 DENENMEDİ
  M4.5 Revision 2 (0.6.2) .. GELİŞTİRMEDE - bu paket. OYUNDA DENENMEDİ.
  Ek güreşçi kapasitesi .... DENEYSEL. Üretim hikâyelerinde kullanma.
  M5 ve sonrası ............ BEKLEMEDE

Bu paketin tek amacı beşinci güreşçinin oyunu neden çökerttiğini adım adım bulmak ve onu dört güreşçinin yanında
güvenle göstermek. GitHub'daki derleme ve statik denetimlerin geçmesi oyunda çalıştığı anlamına GELMEZ (M4.5 de
geçmişti). Neden ve değişiklikler: M45R1_ROOT_CAUSE.md (R2: bölüm 13).

R2'de değişen (yalnız bu):
  * T3 çökmesinin nedeni çökme anının bellek dökümünden bulundu: oyun, 4. slotun modelini kurarken ellerin resmini
    slotun el tamponlarına kopyalıyor. Oyun bu tamponları yalnız maçın kendi dört slotu için hazırlıyor; 4. slotta
    boştular ve kopya bellek adresi 0'a yazıldı (çökme).
  * Eklenti artık modeli kurmadan önce 4. slotun el tamponlarını oyunun kendi fonksiyonlarıyla hazırlar (oyunun 0-3
    için yaptığının aynısı), modeli kuran her oyun çağrısından önce tamponları denetler (eksikse oyunu çağırmaz, log'a
    yazar ve beşinci güreşçiyi iptal eder) ve sahne sonunda onları modelle birlikte bırakır.
  * Başka hiçbir şey değişmedi: M1-M4R2 komutları, ANIM/MOVE/BELT/MUSIC/CROWD/kamera ve test hikâyeleri aynı.

R1'de değişenler (kısaca, hâlâ geçerli):
  * Beşinci güreşçi artık tek seferde değil, oyunun menü sahnelerinin kendi güreşçilerini kurduğu sırayla, her karede
    tek bir oyun çağrısıyla ve ancak sahnenin dört güreşçisi tamamen yüklendikten sonra kurulur.
  * Her adımdan önce ve sonra log'a bir satır yazılır (oyun çökse de log'da kalır).
  * ANIM 1-60 tam olarak onaylı M4R2 (0.5.0) davranışına döndü. M4R2 demosu eskisi gibi oynamalı.
  * M4.5 demoları (A, B, C) beklemede: kurulmaz, kurulum eski kopyalarını siler.
  * Kolay geri dönüş: "4 - Roll back to M4R2.bat".


1. KURULUM
----------

1. NMU-Directing-M4.5R2-Diagnostic.zip dosyasını Ultimate No Mercy klasörüne ("Ultimate No Mercy.exe" dosyasının
   olduğu klasör) çıkar.
2. "1 - Install NMU Directing.bat" dosyasına çift tıkla. Sekiz dosya kopyalanır:
     assets\mods\nmu_directing.nrm              eklenti (0.6.2)
     stories\nmu_m1_directing_demo.json         T0  NMU M4R2 DIRECTING DEMO (değişmedi)
     stories\nmu_m45r1_t1_four_native.json      T1  NMU M45R1 T1 FOUR NATIVE   (R1'de geçti; tekrar gerekmez)
     stories\nmu_m45r1_t2_extra_check.json      T2  NMU M45R1 T2 EXTRA CHECK   (R1'de geçti; tekrar gerekmez)
     stories\nmu_m45r1_t3_extra_hidden.json     T3  NMU M45R1 T3 HIDDEN
     stories\nmu_m45r1_t4_one_plus_extra.json   T4  NMU M45R1 T4 TWO MEN
     stories\nmu_m45r1_t5_five_static.json      T5  NMU M45R1 T5 FIVE STATIC
     stories\nmu_m4_crowd_test.json             seyirci testi (değişmedi)
   M4.5 demoları (nmu_m45_a/b/c) varsa silinir. Kayıt, ayar ya da senin bir hikâyen değişmez.

Kaldırmak / geri dönmek için:
  "2 - Remove the add-on only.bat"   yalnız eklenti silinir; hikâyeler kalır ve yedek adımlarını oynar
  "3 - Remove everything.bat"        eklenti ve bu paketin bütün hikâyeleri silinir
  "4 - Roll back to M4R2.bat"        onaylı M4R2 eklentisi (0.5.0, M4R2 sürümünün kendi dosyası) geri konur;
                                     T1-T5 silinir; M4R2 demosu ve seyirci testi kalır


2. OYUNDA TEST - SIRAYLA T0, T3, T4, T5
----------------------------------------

Test hikâyeleri R1'dekilerle aynı (adları "M45R1" kalıyor); onları yeni eklenti oynatır. T1 ve T2 R1'de geçti ve
R2 onların kullandığı hiçbir şeyi değiştirmedi: tekrar oynaman gerekmez.

KURAL: İLK BAŞARISIZ TESTTE DUR. Sonrakileri oynama. Oyunu kapat ve 3. bölümdeki dosyaları gönder.

Başarısız sayılır: beyaz/siyah ekranda kalma, donma, oyunun kapanması, sahnenin bitmemesi, görüntü bozulması ya da
sonraki maçın yüklenmemesi.

Her testi Story Mode menüsünden herhangi bir güreşçiyle seç. Her test sonunda normal bir maç gelir (sonucu ayarlı
değil): girişleri görünce oyundan çıkabilir ya da sonraki teste geçmek için menüye dönebilirsin. Test hikâyelerinde
diyalog yok; hepsi ringde, sabit geniş kamera açısında, hareketsiz. OBS kaydı isteğe bağlı (ses gerekmiyor).

T0 - "NMU M4R2 DIRECTING DEMO"  (yaklaşık 2 dakika)
  Onaylı M4R2 demosu, yeni eklentiyle. Eskisiyle aynı görünmeli: girişler, kemer, Stunner, Austin'in tek tauntı.
  Geçti: demo eskisi gibi bitti, maç yüklendi.

(T1 ve T2 R1'de geçti: atla.)

T3 - "NMU M45R1 T3 HIDDEN"  (yaklaşık 10 saniye)  R1'DE ÇÖKEN TEST
  Austin, Triple H, X-Pac ve Road Dogg ringde, geniş çekim. Beşinci güreşçi (Mr. Ass) bellekte kurulur ama hiç
  gösterilmez; sahne sonunda bırakılır.
  Geçti: dört güreşçi görünür (Mr. Ass GÖRÜNMEMELİ), sahne biter, maç normal yüklenir.
  Çökerse: dur ve 3. bölümdeki dosyaları gönder. Log'daki son kontrol noktası çökmenin yeni yerini gösterir.

T4 - "NMU M45R1 T4 TWO MEN"  (yaklaşık 10 saniye)
  Austin solda, Mr. Ass sağda; birbirlerine bakarlar. Mr. Ass sahne açıldıktan kısa süre sonra (yaklaşık 1 saniye)
  belirir: bu R1'de beklenen davranış.
  BAK: Mr. Ass görünüyor mu? Modeli, dokusu, kostümü ve başı (şapka/maske) normal mi? Austin'e dönük mü?

T5 - "NMU M45R1 T5 FIVE STATIC"  (yaklaşık 11 saniye)  ASIL HEDEF
  Austin ortada; çevresinde Triple H, X-Pac, Road Dogg ve Mr. Ass. Sabit geniş açı, hareket yok.
  BAK: BEŞİ DE aynı anda görünüyor mu? Kimse birbirinin içinde değil mi? Sahne temiz bitiyor mu? Sonraki maç normal
       yükleniyor mu (girişler, modeller, görüntü bozulması yok)?
  Ekran beyaza kapanırken Mr. Ass son birkaç karede kaybolabilir (bilinen sınır).
  Geçtiyse T5'i ikinci kez arka arkaya oynat: yine beş kişi görünmeli, oyun yavaşlamamalı.

T5 geçmeden beş kişilik yönetim (eski Demo B) ve DX pususu (eski Demo C) testlerine dönülmeyecek.


3. GÖNDERİLECEK DOSYALAR
------------------------

Bir test başarısız olursa (ya da hepsi geçerse) şunları gönder:

  1. NoMercyRecompiled.log - oyun klasöründe ya da %LOCALAPPDATA%\NoMercyRecompiled içinde (hangisinde
     oluşuyorsa). Oyunu yeniden açmadan önce al: yeni açılış eski log'un üzerine yazabilir.
  2. crash_reports\crash_*.txt - log'un bulunduğu klasördeki crash_reports klasöründe, en yeni dosya (oyun
     çöktüyse). Hatanın oyundaki tam yeri bu dosyada.
  3. Hangi testte ne gördüğün (bir cümle yeter). Kayıt varsa video.
  İsteğe bağlı: aynı adlı _rdram.bin dosyası.

Log satırlarını sen okumak zorunda değilsin. Merak edersen: "second: 45... KB in use" satırları eklentinin kontrol
noktalarıdır (bellek değil). Çift sayıyla biten adım "önce", bir sonraki tek sayı "sonra" demektir; son satırda
"önce" olup "sonra" yoksa çökme o adımın içindedir. R2'nin yeni noktaları: 45364/45374 el tamponları önce/sonra,
45384 tamponların adresleri, 45394 tamponlar eksik (kurulum iptal, çökme yok), 45564/45574 tamponlar bırakıldı.
Tablo: NMU_DIRECTING_REFERENCE.md §2.8.10.
Klasör yollarında Windows kullanıcı adın görünebilir; istersen paylaşmadan önce silebilirsin.


4. NASIL ÇALIŞIR (kayıt için)
-----------------------------

Oyuna göre her yönetmen sözcüğü, hiçbir şeyi atlamayan bir sahne "seçim testidir" (op 0x7_); oyun onu yok sayar.
Eklenti 0.87.0'ın derlenmiş iki yerine kanca atar (M1.1'den beri aynı): func_80106AB0 ve func_8010DD38. Oyunun
programına, ana moda ve 93 mevcut hikâyeye dokunulmaz (statik denetim). Beşinci güreşçi model slotu 4'te, oyunun
kendi fonksiyonlarıyla, menü sahnesinin kendi yükleyicisinin sırasıyla kurulur; R2'de önce slotun el tamponları,
oyunun maç slotları için kullandığı fonksiyonlarla hazırlanır (M45R1_ROOT_CAUSE.md, bölüm 13).
Kaynak: nmu-lab/directing/src/nmu_directing.c. Denetimler: nmu-lab/directing/tools/check.py.
