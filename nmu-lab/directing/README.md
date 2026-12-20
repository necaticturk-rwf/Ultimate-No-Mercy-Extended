NMU DIRECTING - M4.6 (ŞAMPİYONLUK GİRİŞ ETİKETİ)
================================================

Ultimate No Mercy 0.87.0 (Windows) için eklenti (add-on), sürüm 0.7.0. Story Mode'a, kullandığın hikâye JSON'u
içinde yazılan yönetmen komutlarını ekler:

  M1:      POS (konum ve yön), FACE (anında yön), CAM (sabit özel kamera)
  M2:      WALK (yürüme/koşma yolu), TURN (yerinde dönüş), GLIDE, ORBIT, FOLLOW (hareketli kameralar)
  M3/M3.1: MUSIC (giriş müziği başlat/kısarak durdur), CROWD (seyirci tepkisi), MIX (ses düzeyleri)
  M4/M4R2: ANIM (animasyon dosyası, taunt), MOVE (iki kişilik hareket), BELT (kemer)
  M4.5:    EXTRA, XWALK (beşinci güreşçi); CROWD 0 (arenanın seyirci uğultusu)
  M4.6:    BELT'in üçüncü değeri = oyunun giriş etiketinde unvan satırı

DURUM
  M4 Revision 2 ............ ONAYLANDI / OYUNDA DOĞRULANDI (eklenti 0.5.0)
  M4.5 ..................... ONAYLANDI / OYUNDA DOĞRULANDI (2026-12-19): beş kişilik statik sahne (R2) ve
                             dinamik DX demosu (R5, eklenti 0.6.3). Demo değiştirilmeyecek.
  M4.6 (0.7.0) + R1 ........ ONAYLANDI / OYUNDA DOĞRULANDI (2026-12-19): unvan satırı, R1 demosu ve kapanış
                             kamerası standardı.
  M5.1 backstage (JSON) .... ONAYLANDI / OYUNDA DOĞRULANDI (2026-12-20, R1 paketi: görsel + ses). Eklenti 0.7.0 aynen.
  6-8 güreşçi, M4.7 ........ BEKLEMEDE

GitHub'daki derleme ve statik denetimlerin geçmesi, etiketin oyunda doğru göründüğü anlamına GELMEZ.

M5.1 - BACKSTAGE TESTLERİ (yalnız JSON; yeni eklenti veya ZIP YOK) — ONAYLANDI 2026-12-20; aşağıdaki R1 sürümü onaylı sürümdür
------------------------------------------------------------------
Eklenti 0.7.0 kurulu kalır, hiçbir şey kaldırılmaz. Yalnız beş hikâye dosyasını GitHub'daki
nmu-lab/directing/stories/ klasöründen oyunun `stories\` klasörüne kopyala:
  nmu_m51_t1_hallway.json      menüde "NMU M51 T1 - HALLWAY"       Triple H, Vince McMahon
  nmu_m51_t2_locker_room.json  menüde "NMU M51 T2 - LOCKER ROOM"   Triple H, X-Pac, Road Dogg, Mr. Ass
  nmu_m51_t3_bar.json          menüde "NMU M51 T3 - BAR"           Bradshaw, Faarooq
  nmu_m51_t4_parking_lot.json  menüde "NMU M51 T4 - PARKING LOT"   Steve Austin, The Rock
  nmu_m51_t5_boiler_room.json  menüde "NMU M51 T5 - BOILER ROOM"   Mankind, Raven
Her biri bağımsızdır; sırayla ya da sadece istediğini oynat. Bir test bozulursa diğerlerini tekrarlamak gerekmez.
Story Mode > ilgili hikâyeyi seç > Süperstar olarak kadroda OLMAYAN biri (ör. Kane). Sahne sırasında hiçbir tuşa
basma (A ile ilerletme yok). Her sahne ~40-60 sn.

Her testte şunlara bak ve not et (kayıt alırsan en iyisi):
  * Karakterler zeminde mi (havada/duvarın içinde değil), yönleri doğal mı, birbirinin içinden geçiyor mu?
  * Kamera duvarın/dekorun arkasına geçiyor mu, karakteri kesiyor mu, konuşan kişiyi doğru gösteriyor mu?
  * Konuşmayan karakter gereksiz kıpırdıyor mu; teleport ya da donma var mı?
  * Son çekim sabit mi (en az 2 sn), sonrasında kamera değişiyor mu? Sonra normal bir maç/sahne sorunsuz açılıyor mu?
  T1: kapıdan girişte kapı kamerası Triple H'yi nasıl gösteriyor? Vince'in başlangıç yeri (zeminde mi)? Koridorda ses/müzik?
  T2: dört kişi bank/dolapla çakışıyor mu? Mr. Ass kesmede belirince görünüyor mu? Konuşana özel çekimler?
  T3: bar masa/taburelerle çakışma? Kısık "uğultu" (CROWD) çalıyor mu, sahne bitince sürüyor mu? İçecek animasyonu görünüyor mu?
  T4: FOLLOW kamerası Austin'i araca/duvara girmeden izliyor mu? Çıkış yürüyüşü (kapı 3) çalışıyor mu?
  T5: Stunner'da düşüş dekorun içine giriyor mu? Raven yerde kalıyor mu ve son çekimde görünüyor mu?

Bu demolardaki mark, kamera ve yürüyüş değerleri oyunun belleğinden okunan verilerden hesaplandı (Snapshot 1) ve R1 paketiyle oyunda onaylandı; eski R0 notu:
görülmedi. Sorun bildirirken hangi test ve yaklaşık hangi saniye olduğunu yaz; sayıları ben düzeltirim. Ayrıntı:
NMU_BACKSTAGE_LOCATION_LIBRARY.md ve M51_BACKSTAGE_COMPATIBILITY.md.

M5.1 R1 - BACKSTAGE SESİ (yalnız JSON; yeni eklenti veya ZIP YOK)
-----------------------------------------------------------------
Önceki beş dosyanın yerine GitHub'daki yeni sürümleri kopyala (aynı adlar, `stories\` klasörüne üzerine yaz). Görüntü aynı;
yalnız ses değişti. Mümkünse kulaklıkla, oyun sesi normal düzeydeyken, her demoyu ayrı ayrı kaydet.
  T1: uğultu + hafif mırıltı (iki kez) + kısık backstage şarkısı (eskisinden çok daha alçak)
  T2: uğultu + çok kısık backstage şarkısı (eskiden tamamen sessizdi)
  T3: uğultu (eskisinin ~8 katı düzey) + bir hafif mırıltı
  T4: uğultu     T5: uğultu (tavan düzey); Stunner'ın kendisi sessiz kalır (mevcut komutlarla darbe sesi yok)
Sor / not et:
  * Uğultu duyuluyor mu, kaçıncı saniyede başlıyor, düzeyi (çok kısık / uygun / yüksek)?
  * Hafif mırıltı (T1, T3) gerçekten alçak uğultu mu, yoksa "ooh" ya da tezahürat gibi mi?
  * T1/T2'de şarkı uğultuyu bastırıyor mu, çok mu kısık?
  * Sahne sonunda ses ani mi kesiliyor? Sahneden sonra menüde/maçta uğultu sürüyor mu? Sonraki maç normal mi?
  * Rahatsız edici sessiz bölüm kaldı mı? Boiler'da (T5) mekâna uygun hissediyor mu?
Düzeyleri beğenmezsen "T3 biraz yüksek/kısık" demen yeterli; kayıttan dBFS'yi ölçüp sayıları ayarlarım.
Ayrıntı: M51_R1_AUDIO_REPORT.md. Mekâna özel ambiyans (makine/rüzgâr) ve darbe/yürüme sesi için yeni bir SOUND komutu önerisi
raporda duruyor; onayın olmadan başlamadım.

R1 (yalnız JSON, eklenti 0.7.0 aynen): M4.6 paketi kuruluysa yalnız şu dosyayı değiştir:
  oyun klasörü\stories\nmu_m46_title_captions.json  (GitHub'daki yeni sürümüyle; menü adı aynı)
  * Rock'ın girişi: kadroda "triple_h, the_rock" listesi vardı. Liste, oyunun seçtiği şampiyonu atlar; senin
    kaydında World şampiyonu Triple H olduğu için rol The Rock'a geçti. Artık her rol tek güreşçi.
  * Jericho'nun kemeri: kayıtta vardı (0:16-0:21, sol omzunda altın kemer; pozda sırtı dönük). Değişiklik yok.
  * Kapanış: demo kadrosuz bir "place ring" ile bitiyordu; bu adım kamera komutu üretmez, oyunun kendi görüntüsü
    kaydı. Artık Holly yolun başında, sabit tek bir çekim, 2 sn, kararma bu çekimde.
  * Yeni kalıcı kural: her segment sabit, kontrollü bir son çekimle biter (referans §4.2).

M4.6'da değişen:
  * Oyunun kendi girişinde ("do": "entrance") alttaki isim etiketi, maçtaki gibi adın üstünde unvan satırını
    gösterebilir. Yeni grafik, katman ya da sistem yok: oyunun kendi etiketi ve kendi metinleri.
  * Yazımı: BELT'e üçüncü bir değer. 7E000E00 güreşçi kemer [unvan]
      unvan 0 World Heavyweight Champion    4 Hardcore Champion
            1 Tag Team Champion             5 Light Heavyweight Champion
            2 Intercontinental Champion     6 Women's Champion
            3 European Champion            -1 unvan satırı yok
    Üçüncü değer yazılmazsa her şey eskisi gibi (eski hikâyeler aynen oynar).
  * Kemer ve unvan ayrı değerlerdir: kemersiz şampiyon (kemer -1, unvan 0-6) da olur.
  * Yalnız o sahnedeki o girişte geçerlidir. Kayda, şampiyonlara ve unvan kayıtlarına hiçbir şey yazılmaz.
  * M1-M4.5 komutları, beş güreşçi desteği ve onaylı DX demosu değişmedi.


1. KURULUM
----------

1. NMU-Directing-M4.6.zip dosyasını Ultimate No Mercy klasörüne ("Ultimate No Mercy.exe" dosyasının olduğu
   klasör) çıkar.
2. "1 - Install NMU Directing.bat" dosyasına çift tıkla. Eklenti (0.7.0), M4R2 demosu, seyirci testi, T1-T5, onaylı
   DX demosu ve M4.6 testi (stories\nmu_m46_title_captions.json, menüde "NMU M46 TITLE CAPTIONS") kopyalanır. Kayıt,
   ayar ya da senin bir hikâyen değişmez.

Kaldırmak / geri dönmek için:
  "2 - Remove the add-on only.bat"   yalnız eklenti silinir; hikâyeler kalır ve yedek adımlarını oynar
  "3 - Remove everything.bat"        eklenti ve bu paketin bütün hikâyeleri silinir
  "4 - Roll back to M4R2.bat"        onaylı M4R2 eklentisi (0.5.0) geri konur; T1-T5, DX demosu ve M4.6 testi silinir
  Onaylı M4.5 durumuna (0.6.3) dönmek istersen: GitHub'daki nmu-directing-m4-5-r3 sürümünün ZIP'ini aynı biçimde kur,
  sonra stories\nmu_m45_dx_ambush_dynamic.json dosyasını bu paketteki (onaylı R5) ile değiştir.


2. OYUNDA TEST - SIRAYLA
------------------------

İLK BAŞARISIZ TESTTE DUR ve 3. bölümdeki dosyaları gönder. OBS kaydı yeterli (ses bu testte önemli değil).

T0 - "NMU M4R2 DIRECTING DEMO"  (yaklaşık 2 dakika) - gerilemeye karşı
  Eskisi gibi görünmeli. Rock'ın girişinde etiket eskisi gibi (unvan satırı YOK; bu demoda unvan yazılmadı).

M46 - "NMU M46 TITLE CAPTIONS" (R1)  (yaklaşık 2 dakika) - dört giriş art arda ve kapanış
  ÖNEMLİ: Süperstar olarak bu dördünden (Triple H, Jericho, Kurt Angle, Holly) BAŞKA birini seç (ör. Kane).
  1) Triple H: omzunda kemer, etikette adının üstünde "World Heavyweight Champion".
  2) Chris Jericho: kemerli, etikette "Intercontinental Champion".
  3) Kurt Angle: BELT yok; etiket eskisi gibi (yalnız adı ya da oyunun lakap satırı), unvan satırı yok.
  4) Hardcore Holly: KEMERSİZ, etikette "Hardcore Champion".
  5) Kapanış: Holly yolun başında, kamera ringin üstünden ona bakan TEK SABİT çekim, 2 sn; kararma bu çekimde.
     Kamera kaymamalı, spiker masasına ya da arena dışına gitmemeli. Sonra normal tekli maç (sonuç ayarlı değil).
  Bak: a) unvan satırı oyunun maçtaki etiketiyle aynı görünüyor mu (yazı tipi, yer, renk)?
       b) etiket görünürken satır titriyor ya da bir an kayboluyor mu?
       c) bir güreşçinin unvanı diğerinde görünüyor mu? (görünmemeli)
       d) Jericho'nun omzundaki altın kemer Intercontinental kemeri mi? (kemer 2)
       e) ilk giren Triple H mi? kapanış çekimi sabit ve temiz mi?
       f) maçtan sonra Champions/Title History ekranında hiçbir şey değişmemiş olmalı.

BİLİNEN RİSKLER (oyunda ilk kez görülecek):
  * Etiketin ilk görünen karesinde ve beyaz kapanışın son 1-2 karesinde unvan satırı görünmeyebilir (güvenlik
    için bilerek); gözle fark edilmemesi beklenir.
  * Kemer 1-6'nın görüntüsü doğrulanmadı; unvan metinleri oyunun kendi belleğinden okundu.


3. GÖNDERİLECEK DOSYALAR
------------------------

  1. NoMercyRecompiled.log - oyun klasöründe ya da %LOCALAPPDATA%\NoMercyRecompiled içinde. Oyunu yeniden açmadan
     önce al. (Beklenen: M46 testinde kontrol noktaları 45600, 45601, 45603.)
  2. Oyun çöktüyse: crash_reports\crash_*.txt (en yeni) ve mümkünse aynı adlı _rdram.bin.
  3. OBS kaydı ve kısa bir not (yukarıdaki a-f'den hangisi sorunlu).
  Klasör yollarında Windows kullanıcı adın görünebilir; istersen paylaşmadan önce silebilirsin.


4. NASIL ÇALIŞIR (kayıt için)
-----------------------------

Oyuna göre her yönetmen sözcüğü, hiçbir şeyi atlamayan bir sahne "seçim testidir" (op 0x7_); oyun onu yok sayar.
Eklenti 0.87.0'ın derlenmiş iki yerine kanca atar (M1.1'den beri aynı): func_80106AB0 ve func_8010DD38. Oyunun
programına, ana moda ve 93 mevcut hikâyeye dokunulmaz (statik denetim).
Oyun etiketteki unvan satırını yalnız "title_on_the_line" 0 ya da büyükse çizer; hikâye sahnelerinde bu değer -1'dir.
0.7.0 bu değeri (ve gerekirse kemer taşıyıcısını) yalnız etiketin çizildiği karede ödünç verir ve bir sonraki karenin
başında geri alır.
Komut başvurusu: NMU_DIRECTING_REFERENCE.md (§2.9). Kaynak: nmu-lab/directing/src/nmu_directing.c.
