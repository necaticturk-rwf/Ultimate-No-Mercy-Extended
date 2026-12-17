NMU DIRECTING - MILESTONE 3
===========================

Ultimate No Mercy 0.87.0 (Windows) için bir eklenti (add-on). Story Mode'a, zaten kullandığın hikâye JSON'u içinde
yazılan yönetmen komutları ekler:

  M1 (değişmedi):  POS (konum ve yön), FACE (anında yön), CAM (sabit özel kamera)
  M2 (değişmedi):  WALK (yürüme/koşma yolu), TURN (yerinde dönüş), GLIDE, ORBIT, FOLLOW (hareketli kameralar)
  M3'te yeni:      MUSIC (bir güreşçinin kendi giriş müziğini istenen adımda başlatma; müziği hemen ya da
                   istenen sürede kısarak durdurma)

Bu komutları kullanmayan hikâyeler eskisi gibi oynar. Oyunun programına ve ana moda dokunulmaz: eklenti, oyunun mods
klasöründen yüklediği tek bir dosyadır. Komutların tam biçimi, sınırları ve örnekleri: NMU_DIRECTING_REFERENCE.md
(bu paketin içinde).

DURUM: GitHub'da otomatik olarak derlendi ve denetlendi (iki 0.87.0 hikâye derleyicisi, eklentinin kodu demonun
derlenmiş komutları üzerinde kare kare simülasyonla, mevcut 93 hikâye değişmeden, iki kanca 0.87.0'ın derlenmiş
yerlerinde, .bat dosyaları). Oyunda doğrulananlar: M1.2 (POS, CAM) ve M2 (WALK, TURN, GLIDE, ORBIT, FOLLOW).
M3'ÜN MUSIC KOMUTU VE GİRİŞ DEMOSU OYUNDA HENÜZ HİÇ GÖRÜLMEDİ.


1. KURULUM
----------

1. NMU-Directing-M3.zip dosyasını Ultimate No Mercy klasörüne ("Ultimate No Mercy.exe" dosyasının olduğu klasör) çıkar.
2. "1 - Install NMU Directing.bat" dosyasına çift tıkla. İki dosya kopyalanır:
     assets\mods\nmu_directing.nrm         eklenti (oyun açılırken kendi mods klasörüne kopyalar)
     stories\nmu_m1_directing_demo.json    demo hikâye (dosya adı aynı kaldı; içindeki demo artık M3)
   Başka hiçbir şeye dokunulmaz: kayıt, ayar ya da senin bir hikâyen değişmez. Önceki sürümün üzerine yazar.

Kaldırmak için:
  "2 - Remove the add-on only.bat"   yalnızca eklenti silinir; demo kalır ve yedek adımlarını oynar
  "3 - Remove everything.bat"        eklenti ve demo hikâye silinir


2. OYUNDA TEST (yaklaşık 3-4 dakika; sesli OBS kaydı önerilir)
---------------------------------------------------------------

Story Mode -> "NMU M3 DIRECTING DEMO" (herhangi bir güreşçi). Canon dışı bir segment: Vince McMahon ve
Stone Cold Steve Austin. Balonlar bir kodla başlar; balonsuz bölümler aşağıda yazıyor.

  M3-1   (balon yok) Vince'in OYUNUN KENDİ girişi: sahne, müziği, Titantron, oyunun kendi kameraları.
  M3-2   Ring: önce oyunun geniş çekimi. 2 saniye sonra YENİ: MUSIC, Vince'in müziği 1,5 saniyede kısılarak
         biter. Vince konuşurken kamera yavaşça ona yaklaşır (M2'deki push-in).
  M3-3   Vince'in ikinci cümlesi.
  M3-4   (balon yok) Vince susar. YENİ: MUSIC, Austin'in giriş müziği başlar. Kamera Vince'e yandan-önden bakar;
         Vince yerinde sahneye doğru döner (TURN).
  M3-5   Sahne: Austin, sahnenin ekranında kendi videosuyla (oyunun mevcut "tron" adımı). Müzik kesmeye rağmen
         sürmeli. Sonra (balon yok) Austin sahnenin önüne yürür, kamera onu takip eder.
  (balon yok) Ring: Austin köşeden Vince'in önüne yürür, kamera onu takip eder.
  M3-8   Yüz yüze: Vince Austin'e döner, kamera ikiliden uzaklaşır; YENİ: MUSIC, Austin'in müziği 2 saniyede
         kısılarak biter. Sonra Austin konuşur.
  M3-9   Vince cevap verir.
  M3-END Oyunun kendi geniş çekimi; ardından normal maç (sonucu ayarlı değil, istersen oyunu kapat).

Dikkat edilecekler:
  * Müzik: Vince'in müziği M3-2'de yumuşakça bitiyor mu? Austin'in müziği M3-4'te doğru şarkı mı, sahne kesmesinde
    (M3-5) ve ringe dönüşte kesilmeden sürüyor mu? M3-8'de yumuşakça bitiyor mu? İki müzik üst üste çalıyor mu?
  * Austin'in klasöründe kendi tema dosyası (theme.mp3 vb.) varsa o çalmalı; yoksa oyunun kendi şarkısı.
  * Sahne: Austin sahnede havada ya da bir duvarın içinde mi duruyor? Sahnenin önüne yürüyüşü doğal mı?
  * Yalnızca konuşan mikrofonla konuşur; diğeri sadece durur. Hiçbir kafa balonun altında kalmamalı.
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
    çağırır): yönlendirilen yerler, yürüyüşler, özel kamera ve (M3) MUSIC.
MUSIC oyunun kendi sahne müziğini kullanır (scene_song; play_scene_music her karede çalar). Şarkı, oyunun girişte
çaldığı şarkıdır: func_8000AAF4, ana modun kendi müzik yuvaları ve klasör temalarıyla. Klasöründe tema dosyası olan
güreşçinin teması programın kendi oynatıcısıyla çalar (recomp_arcade_entrance_media, ana modun ringde kullandığı
yol). Kısarak durdurma oyunun kendi müzik kısmasıdır (func_80017C64).
Kaynak: nmu-lab/directing/src/nmu_directing.c. Denetimler: nmu-lab/directing/tools/check.py.
