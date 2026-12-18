NMU DIRECTING - MILESTONE 4 REVISION (M4R)
==========================================

Ultimate No Mercy 0.87.0 (Windows) için bir eklenti (add-on). Story Mode'a, zaten kullandığın hikâye JSON'u içinde
yazılan yönetmen komutları ekler:

  M1:      POS (konum ve yön), FACE (anında yön), CAM (sabit özel kamera)
  M2:      WALK (yürüme/koşma yolu), TURN (yerinde dönüş), GLIDE, ORBIT, FOLLOW (hareketli kameralar)
  M3/M3.1: MUSIC (giriş müziği başlat/kısarak durdur), CROWD (seyirci tepkisi), MIX (ses düzeyleri)
  M4:      ANIM (bir güreşçiye oyunun herhangi bir animasyon dosyası), MOVE (iki kişilik hareket), BELT (kemer)

M4R YENİ KOMUT EKLEMEDİ. Eklenti M4 ile aynıdır (0.4.0). Değişenler:
  * yeni demo: gerçek girişler (sahne, koridor, ringe tırmanma), farklı seyirci tepkileri, Stunner, Austin ayağa
    kalkar, Rock yerde kalır, Austin köşenin önünde taunt yapar;
  * sessiz duraklama {"raw": "5Bnn0000"}: ses çalmayan bekleme ({"wait": n} her zaman yuhalama, tepki 79, çalar);
  * NMU_DIRECTING_REFERENCE.md: seyirci sesi kataloğu (§2.6), giriş tarifi (§2.3), hareket sonrası tarifleri (§2.5),
    süre düzeltmesi (30 kare = yaklaşık 1 saniye), yeniden kullanılabilir JSON örnekleri (§7).

Bu komutları kullanmayan hikâyeler eskisi gibi oynar. Oyunun programına ve ana moda dokunulmaz.

DURUM: GitHub'da otomatik olarak derlendi ve denetlendi (iki 0.87.0 hikâye derleyicisi, eklentinin kodu demonun
komutları üzerinde kare kare simülasyonla, mevcut 93 hikâye değişmeden, .bat dosyaları). Oyunda doğrulananlar:
M1.2, M2, M3, M3.1; M4'ün komutları M4 kaydında çalıştı. M4R'NİN YENİ TARİFLERİ (koridordan ringe giriş, ringe
tırmanma 2122, Austin'in -9 ile kalkışı, köşeye yürüyüş + taunt, sessiz duraklama, demodaki seyirci tepkileri)
OYUNDA HENÜZ DENENMEDİ.


1. KURULUM
----------

1. NMU-Directing-M4R.zip dosyasını Ultimate No Mercy klasörüne ("Ultimate No Mercy.exe" dosyasının olduğu klasör) çıkar.
2. "1 - Install NMU Directing.bat" dosyasına çift tıkla. Üç dosya kopyalanır:
     assets\mods\nmu_directing.nrm         eklenti (M4 ile aynı)
     stories\nmu_m1_directing_demo.json    demo hikâye (dosya adı aynı kaldı; içindeki demo artık M4R)
     stories\nmu_m4_crowd_test.json        seyirci tepkisi testi (M4 ile aynı; yeniden yapman gerekmiyor)
   Başka hiçbir şeye dokunulmaz: kayıt, ayar ya da senin bir hikâyen değişmez. Önceki sürümün üzerine yazar.

Kaldırmak için:
  "2 - Remove the add-on only.bat"   yalnızca eklenti silinir; hikâyeler kalır ve yedek adımlarını oynar
  "3 - Remove everything.bat"        eklenti ve iki hikâye silinir


2. OYUNDA TEST (SESLİ OBS kaydı)
--------------------------------

Story Mode -> "NMU M4R DIRECTING DEMO" (herhangi bir güreşçi; yaklaşık 4-5 dakika). Canon dışı: The Rock (kemerle) ve
Stone Cold Steve Austin. Balonlar bir kodla başlar; balonsuz bölümler aşağıda. A'ya yalnız balon açıkken bas.

  M4R-1   (balon yok) SAHNE 1, Rock'ın girişi: oyunun kendi girişi (müziği, videosu, kameraları) sahnede.
          Sonra arena: Rock koridorda ringe yürür, kamera ringin içinden onu takip eder. Kesme: Rock apronda,
          oyunun ringe tırmanma animasyonu (2122). Ring içinde ortaya yürür, müzik kısılır, seyirci (69).
          BAK: Rock koridorda zeminde mi (havada/gömülü değil)? Apron kesmesi doğal mı? Tırmanma ipler arasından
          doğru mu, sonunda ring içinde mi duruyor, ışınlanma var mı? Kemer görünüyor mu?
  M4R-2/3/4  SAHNE 2, promo (yakın çekim). Her sözden sonra farklı seyirci tepkisi: 87, 86; sondan sonra 79
          (yuhalama).
          BAK: tepkiler duruma uyuyor mu? Sürekli yuhalama yok, değil mi?
  M4R-5   SAHNE 3, Austin'in girişi: önce müziği net, ~3 sn sonra seyirci (87). Rock sahneye döner (tepki çekimi).
          Sahnede Austin'in videosu ve yürüyüşü (M3'teki gibi). Arena: Austin koridorda (seyirci 71), apron
          kesmesi, tırmanma, Rock'ın önüne yürür; Rock ona döner, müzik kısılır.
          BAK: M4R-1'dekilerin aynısı; Rock bu sırada yerinde ve sahneye dönük mü?
  M4R-6/7/8  SAHNE 4, yüz yüze diyalog (Austin, Rock, Austin; Rock'tan sonra seyirci 81).
  M4R-9   (balon yok) SAHNE 5 ve 6: Austin bir adım yaklaşır, STUNNER. Darbede seyirci 85, sonra 87. Austin
          oturuştan oyunun kendi kalkışıyla (-9) ayağa kalkar; Rock yerde, hareketsiz kalır.
          BAK: Austin çömelik kalmadan doğal kalkıyor mu? Kalkış hangi animasyon (doğal mı garip mi)? Rock hiç
          kıpırdamıyor mu?
  M4R-10  (balon yok) SAHNE 7: geniş çekim (seyirci 82). Austin ring köşesinin önüne yürür, seyirci 77, kendi
          tauntını yapar. Rock hâlâ yerde. Segment biter; ardından normal maç (sonucu ayarlı değil, istersen oyunu
          kapat).
          BAK: yürüyüş Rock'ın içinden geçmeden mi? Taunt doğal mı? Rock sonuna kadar yerde mi?

  * Balonsuz bölümlerde A'ya BASMA (A yürüyüşü yarıda keser). Sessiz duraklamalar A ile geçilmez; beklemek yeter.
  * Köşeye ÇIKMA bu sürümde yok: oyunda direğe çıkışı oyunun kodu yapıyor, sahnelerde çalışmıyor (Austin ring
    içinde, köşenin önünde taunt yapar).
  * Demodan sonraki maçın girişi ve görüntüsü temiz olmalı.

Seyirci tepkileri: hangi numaranın hangi tepki olduğu NMU_DIRECTING_REFERENCE.md §2.6'da. Yalnız 79'un türü kesin
(yuhalama). Diğerleri ses analizinden tahmin. Kayıtta bir tepkinin yanlış türde olduğunu duyarsan numarasını söylemen
yeterli. Seyirci testini (NMU M4 CROWD TEST) yeniden yapman gerekmiyor.

Sonra gönder:
  * demonun sesli kaydı (ya da her kod için birkaç söz).
  * oyunun log dosyası NoMercyRecompiled.log (%LOCALAPPDATA%\NoMercyRecompiled içinde, ya da portable.txt
    kullanıyorsan oyun klasöründe). Klasör yollarında Windows kullanıcı adın görünebilir.


3. NASIL ÇALIŞIR (kayıt için)
-----------------------------

Oyuna göre her yönetmen sözcüğü, hiçbir şeyi atlamayan bir sahne "seçim testidir" (op 0x7_); oyun onu yok sayar.
Eklenti 0.87.0'ın derlenmiş iki yerine kanca atar (M1.1'den beri aynı, oyunda çalıştığı görüldü): func_80106AB0 ve
func_8010DD38. MUSIC oyunun kendi sahne müziğini ve girişteki şarkısını kullanır; CROWD oyunun kendi tepki fonksiyonunu
(play_crowd_cue) çağırır; ANIM ve MOVE oyunun animasyon dosyalarını sahne güreşçisine oynatır ve animasyon değişirken
gövdeyi kemiklerin yerinde tutar (ışınlanma yok).
M4R: sessiz duraklama, oyunun 11 numaralı efektidir (hiçbir şey yapmaz) ve 5Bnn0000'daki nn (onaltılık) kadar kare
bekler; {"wait": n} ise oyunun 3 numaralı efektidir ve beklerken seyirci tepkisi 79'u çalar. Ringe tırmanma, oyunun
maçta apron üstünden ringe girerken oynattığı dosyadır (0x2F5A, durum 111). Austin'in kalkışı (-9), oyunun bir
animasyonun bitiş pozundan sonra seçtiği animasyondur (tablo 0x800F62C0). Rampada yürüyüş yok: 0.87.0'da rampanın
yükseklik bilgisi sahnelerde kullanılmıyor (NMU_DIRECTING_REFERENCE.md §2.3).
Kaynak: nmu-lab/directing/src/nmu_directing.c. Denetimler: nmu-lab/directing/tools/check.py.
