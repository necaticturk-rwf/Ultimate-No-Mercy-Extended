NMU DIRECTING - MILESTONE 4 REVISION 2 (M4R2)
=============================================

Ultimate No Mercy 0.87.0 (Windows) için bir eklenti (add-on). Story Mode'a, zaten kullandığın hikâye JSON'u içinde
yazılan yönetmen komutları ekler:

  M1:      POS (konum ve yön), FACE (anında yön), CAM (sabit özel kamera)
  M2:      WALK (yürüme/koşma yolu), TURN (yerinde dönüş), GLIDE, ORBIT, FOLLOW (hareketli kameralar)
  M3/M3.1: MUSIC (giriş müziği başlat/kısarak durdur), CROWD (seyirci tepkisi), MIX (ses düzeyleri)
  M4:      ANIM (bir güreşçiye oyunun herhangi bir animasyon dosyası), MOVE (iki kişilik hareket), BELT (kemer)

M4R2 YENİ KOMUT EKLEMEDİ. Eklenti 0.5.0, mevcut komutları genişletir:
  * BELT artık oyunun kendi girişinde de görünür (BELT girişten önce yazılınca kemer girişin ilk anından itibaren);
  * ANIM: sahnenin kendi animasyonları (1-60, ör. 18 = güreşçinin kendi tauntı), tekrar sayısı (1-9 kez), oynadıktan
    sonra kendiliğinden geri verme ve zincirleme (önceki animasyon bitince başla);
  * sahnenin beyaz kapanışında da son poz korunur (Rock artık kapanışta kalkmaz);
  * yeni demo: iki gerçek giriş (isim etiketiyle), beklemesiz ringe tırmanma, takip eden kamera, Stunner, Austin'in
    oyunun kendi toparlanmasıyla kalkışı, bir kez taunt, Rock sonuna kadar yerde;
  * NMU_DIRECTING_REFERENCE.md: §2.7 hazır tarifler (kemer, isim etiketi, girişten ringe, takip, kalkış, yerde tutma,
    taunt, tekrar ve zamanlama, geçişler, segment sonu pozu), §2.3 ve §2.5 güncellendi.

Bu komutları kullanmayan hikâyeler eskisi gibi oynar. Oyunun programına ve ana moda dokunulmaz. M4R demosu ve eski
hikâyeler 0.5.0 ile aynı biçimde oynar (statik denetimle karşılaştırıldı).

DURUM: GitHub'da otomatik olarak derlendi ve denetlendi (iki 0.87.0 hikâye derleyicisi, eklentinin kodu demonun
komutları üzerinde kare kare simülasyonla, mevcut 93 hikâye değişmeden, .bat dosyaları). Oyunda doğrulananlar:
M1.2, M2, M3, M3.1; M4 ve M4R kayıtlarında ANIM, MOVE, BELT, girişten ringe tırmanma ve sessiz duraklama çalıştı.
M4R2'NİN DEĞİŞİKLİKLERİ (girişte kemer, Austin'in isim etiketi, beklemesiz tırmanma, takip, 2171 ile kalkış, bir kez
taunt, kapanışta yerde kalma) OYUNDA HENÜZ DENENMEDİ.


1. KURULUM
----------

1. NMU-Directing-M4R2.zip dosyasını Ultimate No Mercy klasörüne ("Ultimate No Mercy.exe" dosyasının olduğu klasör)
   çıkar.
2. "1 - Install NMU Directing.bat" dosyasına çift tıkla. Üç dosya kopyalanır:
     assets\mods\nmu_directing.nrm         eklenti (0.5.0)
     stories\nmu_m1_directing_demo.json    demo hikâye (dosya adı aynı kaldı; içindeki demo artık M4R2)
     stories\nmu_m4_crowd_test.json        seyirci tepkisi testi (M4 ile aynı; yeniden yapman gerekmiyor)
   Başka hiçbir şeye dokunulmaz: kayıt, ayar ya da senin bir hikâyen değişmez. Önceki sürümün üzerine yazar.

Kaldırmak için:
  "2 - Remove the add-on only.bat"   yalnızca eklenti silinir; hikâyeler kalır ve yedek adımlarını oynar
  "3 - Remove everything.bat"        eklenti ve iki hikâye silinir


2. OYUNDA TEST (SESLİ OBS kaydı)
--------------------------------

Story Mode -> "NMU M4R2 DIRECTING DEMO" (herhangi bir güreşçi; yaklaşık 4-5 dakika). Canon dışı: The Rock (kemerle)
ve Stone Cold Steve Austin. Balonlar bir kodla başlar; balonsuz bölümler aşağıda. A'ya yalnız balon açıkken bas.

  M4R2-1  (balon yok) Rock'ın girişi: oyunun kendi girişi (müziği, videosu, kameraları, alttaki isim etiketi).
          Arena: koridor (kamera ringin içinden takip eder), apron kesmesi, ringe tırmanma, durmadan ortaya yürür;
          kamera apron tarafından onu takip eder; varınca promo çekimi, müzik kısılır, seyirci (69).
          BAK: KEMER girişin ilk anından itibaren omzunda mı, sonuna kadar kalıyor mu? Tırmanıştan sonra DONMA var
          mı? Yürürken kadrajda kalıyor mu? Promo çekimine geçiş doğal mı?
  M4R2-2/3/4  Promo; sözlerden sonra seyirci 87 ve 86. Son söz yarıda kesilir ("Fin...").
  M4R2-5  (balon yok) Austin'in girişi: oyunun kendi girişi (müziği o an başlar, videosu, ALTTA İSİM ETİKETİ;
          balon yok). Arena: Rock'ın tepki çekimi (koridora bakar, kemerli), seyirci 71; Austin koridorda,
          apron, tırmanma, durmadan Rock'ın önüne yürür; Rock ona döner, ikili çekim, müzik kısılır.
          BAK: Austin'in adı ekranın altında mı (balonda değil)? Rock'ın tepki çekiminde modeli normal mi (bir an
          kaybolup gelme ya da kemersiz görünme var mı)? Austin'in tırmanışında donma var mı?
  M4R2-6/7/8  Yüz yüze diyalog (Austin, Rock, Austin; Rock'tan sonra seyirci 81).
  M4R2-9  (balon yok) Austin bir adım yaklaşır, STUNNER (seyirci 85, sonra 87). Hemen ardından Austin oyunun
          "hareketinden sonra toparlanma" animasyonuyla (2171) kalkar ve ayakta durur. Rock yerde, hareketsiz.
          BAK: Austin çömelik beklemeden doğal kalkıyor mu? Kalkış garip görünüyorsa saniyesini söyle.
  M4R2-10 (balon yok) Geniş çekim (seyirci 82). Austin olduğu yerde TEK BİR kez tauntını yapar (seyirci 77), sonra
          ayakta durur. Rock hâlâ yerde. Ekran beyaza kapanır; ardından normal maç (sonucu ayarlı değil, istersen
          oyunu kapat).
          BAK: taunt bir kez mi? Rock beyaz kapanış BİTENE kadar yerde mi? Sonraki maçın girişi ve görüntüsü temiz mi?

  * Balonsuz bölümlerde A'ya BASMA (A yürüyüşü yarıda keser). Sessiz duraklamalar A ile geçilmez; beklemek yeter.
  * Köşeye ÇIKMA bu sürümde yok: direğe çıkışı oyunun kodu yapıyor, sahnelerde çalışmıyor; tek bir animasyon dosyası
    yetmiyor (NMU_DIRECTING_REFERENCE.md §2.5). Austin tauntı olduğu yerde yapar.
  * Rampada yürüyüş yok (rampanın yükseklik bilgisi sahnelerde yok); koridor ve apron kesmesi kullanılır (§2.3).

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
M4R2: oyunun girişi kemeri hikâyenin kemer baytından okur (start_scene_entrance); BELT artık o baytı da yazar ve sahne
bitince eski hâline getirir (maç kurulurken oyun zaten siler). Sahnenin kapanış adımı (0x2E) her karede sahneyi
yeniden çizer; eklenti artık o adımda da son pozu tutar. İsim etiketi oyunun kendi girişinin parçasıdır
(show_entrance_caption); bu yüzden Austin de oyunun girişiyle gelir. Austin'in kalkışı oyunun, hareketini bitiren
saldıranın oynattığı dosyadır (0x2F8B, durum 78). Rampada yürüyüş yok: 0.87.0'da rampanın yükseklik bilgisi sahnelerde
kullanılmıyor (NMU_DIRECTING_REFERENCE.md §2.3).
Kaynak: nmu-lab/directing/src/nmu_directing.c. Denetimler: nmu-lab/directing/tools/check.py.
