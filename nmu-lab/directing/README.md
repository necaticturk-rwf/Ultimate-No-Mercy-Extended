NMU DIRECTING - MILESTONE 4
===========================

Ultimate No Mercy 0.87.0 (Windows) için bir eklenti (add-on). Story Mode'a, zaten kullandığın hikâye JSON'u içinde
yazılan yönetmen komutları ekler:

  M1 (değişmedi):    POS (konum ve yön), FACE (anında yön), CAM (sabit özel kamera)
  M2 (değişmedi):    WALK (yürüme/koşma yolu), TURN (yerinde dönüş), GLIDE, ORBIT, FOLLOW (hareketli kameralar)
  M3/M3.1 (değişmedi): MUSIC (giriş müziği başlat/kısarak durdur), CROWD (seyirci tepkisi), MIX (ses düzeyleri)
  M4'te yeni:        ANIM (bir güreşçiye oyunun herhangi bir animasyon dosyası: hareket, düşme, yerde kalma, kalkış),
                     MOVE (iki kişilik hareket: Stunner, Rock Bottom, Clothesline, Suplex), BELT (oyunun kemeri vücutta)

Bu komutları kullanmayan hikâyeler eskisi gibi oynar. Oyunun programına ve ana moda dokunulmaz: eklenti, oyunun mods
klasöründen yüklediği tek bir dosyadır. Komutların tam biçimi, dosya numaraları, kuralları ve örnekleri:
NMU_DIRECTING_REFERENCE.md (bu paketin içinde, §2.5).

DURUM: GitHub'da otomatik olarak derlendi ve denetlendi (iki 0.87.0 hikâye derleyicisi, eklentinin kodu demonun
derlenmiş komutları üzerinde kare kare simülasyonla, mevcut 93 hikâye değişmeden, iki kanca 0.87.0'ın derlenmiş
yerlerinde, .bat dosyaları). Oyunda doğrulananlar: M1.2 (POS, CAM), M2 (WALK, TURN, GLIDE, ORBIT, FOLLOW), M3 (MUSIC,
giriş, promo kesintisi) ve M3.1 (ses dengesi). M4'ÜN KOMUTLARI (ANIM, MOVE, BELT) OYUNDA HENÜZ DENENMEDİ.


1. KURULUM
----------

1. NMU-Directing-M4.zip dosyasını Ultimate No Mercy klasörüne ("Ultimate No Mercy.exe" dosyasının olduğu klasör) çıkar.
2. "1 - Install NMU Directing.bat" dosyasına çift tıkla. Üç dosya kopyalanır:
     assets\mods\nmu_directing.nrm         eklenti (oyun açılırken kendi mods klasörüne kopyalar)
     stories\nmu_m1_directing_demo.json    demo hikâye (dosya adı aynı kaldı; içindeki demo artık M4)
     stories\nmu_m4_crowd_test.json        seyirci tepkisi testi (69-88)
   Başka hiçbir şeye dokunulmaz: kayıt, ayar ya da senin bir hikâyen değişmez. Önceki sürümün üzerine yazar.

Kaldırmak için:
  "2 - Remove the add-on only.bat"   yalnızca eklenti silinir; hikâyeler kalır ve yedek adımlarını oynar
  "3 - Remove everything.bat"        eklenti ve iki hikâye silinir


2. OYUNDA TEST (SESLİ OBS kaydı)
--------------------------------

A) Story Mode -> "NMU M4 DIRECTING DEMO" (herhangi bir güreşçi; yaklaşık 3 dakika). Canon dışı: The Rock ve Stone
   Cold Steve Austin. Balonlar bir kodla başlar; balonsuz bölümler aşağıda.

  M4-1   (balon yok) Ring, oyunun kendi geniş çekimi: Rock tek başına, vücudunda kemer (BELT).
         BAK: kemer görünüyor mu, belde mi omuzda mı?
  M4-2/3 Rock'ın promosu, özel kamera.
  M4-4   (balon yok) Austin'in müziği (M3.1'deki gibi: önce net müzik, sonra seyirci). Rock sahneye döner; Austin
         ring köşesinde belirir ve kıvrımlı yoldan Rock'ın önüne yürür, kamera onu takip eder. Rock ona döner,
         müzik kısılarak biter. (Sahne girişi M3'te doğrulandığı için bu demoda kısaltıldı.)
  M4-5/6 Yüz yüze diyalog (Austin, sonra Rock).
  M4-7   (balon yok) İkili çekim. Austin Rock'a STUNNER yapar (MOVE). ASIL TEST BU:
         BAK: iki güreşçinin hizası ve mesafesi doğru mu? Birbirlerinin içine giriyorlar mı? Rock arkaya düşüp
         yerde kalıyor mu? Hareketin başında ya da sonunda ışınlanma/kayma var mı?
  M4-8   (balon yok) Alçak çekim: Rock yerde kalır, Austin ayağa kalkıp durur (sahneye geri verilir); seyirci
         tepkisi (oyunun kendi bekleme tepkisi).
         BAK: Austin oturuştan ayağa geçerken sıçrama var mı? Rock kıpırdamadan yerde mi?
  M4-9   (balon yok) Rock yerden kalkar (kalkış animasyonu 2153), sonra iki güreşçi yerinde birbirine döner.
         BAK: kalkış doğal mı, kalkınca yer değiştiriyor mu?
  M4-END Oyunun kendi geniş çekimi; ardından normal maç (sonucu ayarlı değil, istersen oyunu kapat).

  * Kimse yürürken ya da dönerken A'ya BASMA: A bu beklemeyi bitirir ve güreşçi olduğu yerde durur.
  * M4-7..M4-9 balonsuz beklemelerdir; A'ya basmadan izle.
  * Demodan sonraki maçın girişi ve görüntüsü temiz olmalı.

B) Story Mode -> "NMU M4 CROWD TEST" (yaklaşık 2 dakika). Seyirci uğultusu kısılır; her balon bir tepki çalar
   (CUE 69 ... CUE 88, balon açıldıktan ~1/3 saniye sonra). Her tepkiyi dinledikten sonra A'ya bas. Sesli kayıt
   yeterli; istersen her numara için tek kelime (alkış / yuhalama / "oooh" / tezahürat / sessiz).

Sonra gönder:
  * iki sesli kayıt (ya da her kod için birkaç söz).
  * oyunun log dosyası NoMercyRecompiled.log (%LOCALAPPDATA%\NoMercyRecompiled içinde, ya da portable.txt
    kullanıyorsan oyun klasöründe). Klasör yollarında Windows kullanıcı adın görünebilir.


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
M4: sahne güreşçisinin animasyonu her karede yeniden seçilir (scene_cast_values, start_actor_animation). ANIM ve MOVE
bu değeri her karede kendi değeriyle değiştirir; 0x2DD9-0x4C02 arasındaki bir numarayı oyun doğrudan o dosya olarak
oynatır (actor_animation_file), yani oyunun maç hareketlerinin dosyaları. Animasyon değişirken eklenti yeni dosyanın
ilk karesini oyunun kendi sürücüsüyle önceden hesaplar ve güreşçinin yerini kemikleri yerinde kalacak biçimde kaydırır:
ışınlanma olmaz. BELT oyunun girişlerde kullandığı taşınan kemeri (set_belt_model) vücuda bağlar. Kanca sayısı aynı (2).
Kaynak: nmu-lab/directing/src/nmu_directing.c. Denetimler: nmu-lab/directing/tools/check.py.
