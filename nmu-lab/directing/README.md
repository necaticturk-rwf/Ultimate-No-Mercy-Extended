NMU DIRECTING - MILESTONE 3.1
=============================

Ultimate No Mercy 0.87.0 (Windows) için bir eklenti (add-on). Story Mode'a, zaten kullandığın hikâye JSON'u içinde
yazılan yönetmen komutları ekler:

  M1 (değişmedi):  POS (konum ve yön), FACE (anında yön), CAM (sabit özel kamera)
  M2 (değişmedi):  WALK (yürüme/koşma yolu), TURN (yerinde dönüş), GLIDE, ORBIT, FOLLOW (hareketli kameralar)
  M3 (değişmedi):  MUSIC (bir güreşçinin kendi giriş müziğini istenen adımda başlatma; müziği hemen ya da
                   istenen sürede kısarak durdurma)
  M3.1'de yeni:    CROWD (istenen anda, istenen düzeyde bir seyirci tepkisi), MIX (müziğin ve sürekli seyirci
                   uğultusunun düzeyi)

Bu komutları kullanmayan hikâyeler eskisi gibi oynar. Oyunun programına ve ana moda dokunulmaz: eklenti, oyunun mods
klasöründen yüklediği tek bir dosyadır. Komutların tam biçimi, sınırları ve örnekleri: NMU_DIRECTING_REFERENCE.md
(bu paketin içinde).

DURUM: GitHub'da otomatik olarak derlendi ve denetlendi (iki 0.87.0 hikâye derleyicisi, eklentinin kodu demonun
derlenmiş komutları üzerinde kare kare simülasyonla, mevcut 93 hikâye değişmeden, iki kanca 0.87.0'ın derlenmiş
yerlerinde, .bat dosyaları). Oyunda doğrulananlar: M1.2 (POS, CAM), M2 (WALK, TURN, GLIDE, ORBIT, FOLLOW) ve
M3 (MUSIC, giriş, promo kesintisi; olumlu test). M3.1'İN SES DENGESİ (CROWD, MIX, SESSİZ BEKLEMELER) OYUNDA HENÜZ
DENENMEDİ.


1. KURULUM
----------

1. NMU-Directing-M3.1.zip dosyasını Ultimate No Mercy klasörüne ("Ultimate No Mercy.exe" dosyasının olduğu klasör) çıkar.
2. "1 - Install NMU Directing.bat" dosyasına çift tıkla. İki dosya kopyalanır:
     assets\mods\nmu_directing.nrm         eklenti (oyun açılırken kendi mods klasörüne kopyalar)
     stories\nmu_m1_directing_demo.json    demo hikâye (dosya adı aynı kaldı; içindeki demo artık M3.1)
   Başka hiçbir şeye dokunulmaz: kayıt, ayar ya da senin bir hikâyen değişmez. Önceki sürümün üzerine yazar.

Kaldırmak için:
  "2 - Remove the add-on only.bat"   yalnızca eklenti silinir; demo kalır ve yedek adımlarını oynar
  "3 - Remove everything.bat"        eklenti ve demo hikâye silinir


2. OYUNDA TEST (yaklaşık 3-4 dakika; SESLİ OBS kaydı gerekli)
---------------------------------------------------------------

Story Mode -> "NMU M3.1 DIRECTING DEMO" (herhangi bir güreşçi). M3 ile aynı demo; görüntü değişmedi, yalnızca ses
dengesi değişti. Canon dışı bir segment: Vince McMahon ve Stone Cold Steve Austin. Balonlar bir kodla başlar.

M3.1'DE DİNLENECEKLER (asıl test bu):
  * M3-4: Austin'in müziği başlayınca ilk ~1,5 saniye seyirci tepkisi OLMAMALI, müzik net ve M3'tekinden biraz
    yüksek duyulmalı (MIX: müzik 160), sürekli seyirci uğultusu daha alçak olmalı (MIX: 48).
  * Ardından tek bir seyirci tepkisi gelmeli (CROWD: tepki 79, düzey 80), M3'tekinden daha alçak.
  * Austin'in girişi boyunca (sahne, sahnenin önü, ring) müziği bastıran yeni bir seyirci sesi gelmemeli: bu
    bölümdeki beklemeler artık sessiz.
  * M3-8: müzik kısılırken seyirci uğultusu eski düzeyine döner ve oyunun kendi tepkisi duyulur (değişmedi).
  * Müzikte cızırtı ya da bozulma var mı? (128'in üstü ilk kez kullanılıyor.)
  * Tepki 79'un sesi sence alkış mı, yuhalama mı, başka bir şey mi? (Oyunun tablosunda yazmıyor.)

M3'ten bilinen sıra (değişmedi):

  M3-1   (balon yok) Vince'in OYUNUN KENDİ girişi: sahne, müziği, Titantron, oyunun kendi kameraları.
  M3-2   Ring: önce oyunun geniş çekimi. 2 saniye sonra MUSIC, Vince'in müziği 1,5 saniyede kısılarak
         biter. Vince konuşurken kamera yavaşça ona yaklaşır (M2'deki push-in).
  M3-3   Vince'in ikinci cümlesi.
  M3-4   (balon yok) Vince susar. MUSIC, Austin'in giriş müziği başlar (M3.1: MIX ve gecikmeli CROWD).
         Kamera Vince'e yandan-önden bakar; Vince yerinde sahneye doğru döner (TURN).
  M3-5   Sahne: Austin, sahnenin ekranında kendi videosuyla (oyunun mevcut "tron" adımı). Müzik kesmeye rağmen
         sürmeli. Sonra (balon yok) Austin sahnenin önüne yürür, kamera onu takip eder.
  (balon yok) Ring: Austin köşeden Vince'in önüne yürür, kamera onu takip eder.
  M3-8   Yüz yüze: Vince Austin'e döner, kamera ikiliden uzaklaşır; MUSIC, Austin'in müziği 2 saniyede
         kısılarak biter. Sonra Austin konuşur.
  M3-9   Vince cevap verir.
  M3-END Oyunun kendi geniş çekimi; ardından normal maç (sonucu ayarlı değil, istersen oyunu kapat).

Ayrıca:
  * Austin'in klasöründe kendi tema dosyası (theme.mp3 vb.) varsa o çalar; o zaman MIX'in müzik değeri etkisizdir
    (programın oynatıcısının ses düzeyi ayarı yok), seyirci değerleri yine çalışır.
  * Kimse yürürken ya da dönerken A'ya BASMA: A bu beklemeyi bitirir ve güreşçi olduğu yerde durur.
  * Demodan sonraki maçın girişi ve müziği temiz olmalı (demonun müziği maça taşmamalı).

Sonra gönder:
  * sesli kayıt, ya da her kod için birkaç söz.
  * oyunun log dosyası NoMercyRecompiled.log (%LOCALAPPDATA%\NoMercyRecompiled içinde, ya da portable.txt
    kullanıyorsan oyun klasöründe). Müziğin hangi yoldan çaldığını ("[media] song of 0x...") gösterir. Klasör
    yollarında Windows kullanıcı adın görünebilir.


3. NASIL ÇALIŞIR (kayıt için)
-----------------------------

Oyuna göre her yönetmen sözcüğü, hiçbir şeyi atlamayan bir sahne "seçim testidir" (op 0x7_); oyun onu yok sayar.
Eklenti 0.87.0'ın derlenmiş iki yerine kanca atar (M1.1'den beri aynı, oyunda çalıştığı görüldü):
  func_80106AB0 girişi (sahne katmanının karesi): eklentinin değiştirdiği işaretler oyunun değerlerine döner;
    sahne kararırken eklentinin başlattığı tema dosyası durur.
  func_8010DD38 girişi (update_scene_view her karede, çekim alınmadan ve karenin sahne komutları çalışmadan önce
    çağırır): yönlendirilen yerler, yürüyüşler, özel kamera, (M3) MUSIC ve (M3.1) CROWD, MIX.
MUSIC oyunun kendi sahne müziğini kullanır (scene_song; play_scene_music her karede çalar). Şarkı, oyunun girişte
çaldığı şarkıdır: func_8000AAF4, ana modun kendi müzik yuvaları ve klasör temalarıyla. Klasöründe tema dosyası olan
güreşçinin teması programın kendi oynatıcısıyla çalar (recomp_arcade_entrance_media, ana modun ringde kullandığı
yol). Kısarak durdurma oyunun kendi müzik kısmasıdır (func_80017C64).
M3.1: her {"wait": n} adımı beklerken oyunun seyirci tepkisini (79) çalar; M3'te Austin'in müziğini bastıran ses
buydu. CROWD oyunun kendi tepki fonksiyonunu (play_crowd_cue) istenen karede çağırır, MIX ve CROWD düzeyleri oyunun
kendi ses fonksiyonuyla (set_sound_volume) kurar. Sessiz bekleme: {"who": X, "do": "stand", "wait": n}.
Kaynak: nmu-lab/directing/src/nmu_directing.c. Denetimler: nmu-lab/directing/tools/check.py.
