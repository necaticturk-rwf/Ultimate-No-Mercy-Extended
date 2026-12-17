NMU DIRECTING - MILESTONE 2
===========================

Ultimate No Mercy 0.87.0 (Windows) için bir eklenti (add-on). Story Mode'a, zaten kullandığın hikâye JSON'u içinde
yazılan yönetmen komutları ekler:

  M1'den (değişmedi):  POS (konum ve yön), FACE (anında yön), CAM (sabit özel kamera)
  M2'de yeni:          WALK (yürüme/koşma yolu), TURN (yerinde doğal dönüş),
                       GLIDE (iki kamera arasında yumuşak hareket), ORBIT (bir noktanın çevresinde kamera yayı),
                       FOLLOW (yürüyen güreşçiyi takip eden kamera)

Bu komutları kullanmayan hikâyeler eskisi gibi oynar. Oyunun programına ve ana moda dokunulmaz: eklenti, oyunun mods
klasöründen yüklediği tek bir dosyadır. Komutların tam biçimi, sınırları ve örnekleri: NMU_DIRECTING_REFERENCE.md
(bu paketin içinde).

DURUM: GitHub'da otomatik olarak derlendi ve denetlendi (iki 0.87.0 hikâye derleyicisi, eklentinin kodu demonun
derlenmiş komutları üzerinde kare kare simülasyonla, mevcut 93 hikâye değişmeden, iki kanca 0.87.0'ın derlenmiş
yerlerinde, .bat dosyaları). M2'NİN YENİ KOMUTLARI OYUNDA HENÜZ HİÇ GÖRÜLMEDİ. Oyunda doğrulanmış olanlar yalnızca
M1.2'den: eklentinin yüklenmesi, POS ile konum/yön ve CAM'in yönü/ölçeği.


1. KURULUM
----------

1. NMU-Directing-M2.zip dosyasını Ultimate No Mercy klasörüne ("Ultimate No Mercy.exe" dosyasının olduğu klasör) çıkar.
2. "1 - Install NMU Directing.bat" dosyasına çift tıkla. İki dosya kopyalanır:
     assets\mods\nmu_directing.nrm         eklenti (oyun açılırken kendi mods klasörüne kopyalar)
     stories\nmu_m1_directing_demo.json    demo hikâye (dosya adı aynı kaldı; içindeki demo artık M2)
   Başka hiçbir şeye dokunulmaz: kayıt, ayar ya da senin bir hikâyen değişmez. M1.x kurulumunun üzerine yazar.

Kaldırmak için:
  "2 - Remove the add-on only.bat"   yalnızca eklenti silinir; demo kalır ve yedek adımlarını oynar
  "3 - Remove everything.bat"        eklenti ve demo hikâye silinir


2. OYUNDA TEST (yaklaşık 3 dakika; istersen OBS ile kaydet)
------------------------------------------------------------

Story Mode -> "NMU M2 DIRECTING DEMO" (herhangi bir güreşçi). Her balon bir kodla başlar.
Kurulum: The Rock solda, yüzü yarı yarıya sert kameraya dönük; Austin sağ arka köşeye yakın, Rock'a bakıyor.

  M2-1   M1 özellikleri (POS) + OYUNUN KENDİ geniş çekimi. Konumlar ve yönler burada.
  M2-2   YENİ: CAM + GLIDE. Rock konuşurken kamera 5 saniyede yavaşça ona yaklaşır (push-in), sonra durur.
         A'ya kamera durduktan sonra bas.
  M2-3   (balon yok) YENİ: WALK + FOLLOW. Austin üç noktalı kıvrımlı bir yoldan Rock'ın önüne yürür; kamera
         yerinde kalıp onu takip eder. Austin Rock'a yaklaşık 110 birim kala durur ve ona döner.
  M2-4   YENİ: TURN + GLIDE. Rock yerinde Austin'e döner; kamera ikiliden 4 saniyede uzaklaşır (pull-out).
  M2-5   YENİ: ORBIT. Kamera ikilinin önünde 6 saniyede yavaş bir yay çizer.
  M2-END Oyunun kendi geniş çekimi; ardından normal maç (sonucu ayarlı değil, istersen oyunu kapat).

Dikkat edilecekler:
  * Yürüyüş: ışınlanma, kayma, geri geri yürüme ya da iç içe geçme olmamalı. Austin durduktan sonra M2-4 ve M2-5
    boyunca aynı yerde kalmalı.
  * Kamera: sıçramadan yumuşak hareket; hiçbir kafa balonun altında kalmamalı; kimse kadrajdan çıkmamalı.
  * Yalnızca konuşan mikrofonla konuşur; diğeri sadece durur.
  * Kimse yürürken ya da dönerken A'ya BASMA: A bu beklemeyi bitirir ve güreşçi olduğu yerde durur.
  * Demodan sonraki maçın girişi temiz olmalı (M1.1'deki yeşil/mavi bozulma tekrar ediyor mu?).

Sonra gönder:
  * kayıt, ya da her kod için birkaç söz (M2-1 ... M2-5): doğru mu, doğal mı?
  * oyunun log dosyası NoMercyRecompiled.log (%LOCALAPPDATA%\NoMercyRecompiled içinde, ya da portable.txt
    kullanıyorsan oyun klasöründe). Eklentinin yüklendiğini gösterir. Klasör yollarında Windows kullanıcı adın
    görünebilir.


3. NASIL ÇALIŞIR (kayıt için)
-----------------------------

Oyuna göre her yönetmen sözcüğü, hiçbir şeyi atlamayan bir sahne "seçim testidir" (op 0x7_); oyun onu yok sayar.
Eklenti 0.87.0'ın derlenmiş iki yerine kanca atar (M1.1'den beri aynı, oyunda çalıştığı görüldü):
  func_80106AB0 girişi (sahne katmanının karesi): eklentinin değiştirdiği işaretler oyunun değerlerine döner.
  func_8010DD38 girişi (build_pending_scene_stage; update_scene_view her karede, çekim alınmadan ve karenin sahne
    komutları çalışmadan önce çağırır): eklenti çalışacak komutları okur, yönlendirilen yerleri sahne işaretlerine
    yazar, yürüyen güreşçinin hedefini her karede günceller (oyunun kendi yürüme animasyonu ve hızıyla) ve özel
    kamerayı, ana modun kendi özel çekim yazımlarıyla (story_cam_cut) her karede yeniden yazar.
Kaynak: nmu-lab/directing/src/nmu_directing.c. Denetimler: nmu-lab/directing/tools/check.py.
