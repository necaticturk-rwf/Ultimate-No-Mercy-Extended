NMU DIRECTING - M4.5 REVISION 3
===============================

Ultimate No Mercy 0.87.0 (Windows) için eklenti (add-on), sürüm 0.6.3. Story Mode'a, kullandığın hikâye JSON'u
içinde yazılan yönetmen komutlarını ekler:

  M1:      POS (konum ve yön), FACE (anında yön), CAM (sabit özel kamera)
  M2:      WALK (yürüme/koşma yolu), TURN (yerinde dönüş), GLIDE, ORBIT, FOLLOW (hareketli kameralar)
  M3/M3.1: MUSIC (giriş müziği başlat/kısarak durdur), CROWD (seyirci tepkisi), MIX (ses düzeyleri)
  M4/M4R2: ANIM (animasyon dosyası, taunt), MOVE (iki kişilik hareket), BELT (kemer)
  M4.5:    EXTRA, XWALK (beşinci güreşçi)
  R3:      CROWD 0 (arenanın kendi seyirci uğultusu, segment boyunca)

DURUM
  M4 Revision 2 ............ ONAYLANDI / OYUNDA DOĞRULANDI (eklenti 0.5.0)
  M4.5 Revision 2 (0.6.2) .. T0, T3, T4, T5 OYUNDA GEÇTİ: beş güreşçili statik sahne doğrulandı.
                             Dinamik DX demosu çökmeden bitti; fiziksel etkileşim ve ses ONAYLANMADI.
  M4.5 Revision 3 (0.6.3) .. bu paket. OYUNDA DENENMEDİ.
  6-8 güreşçi .............. denenmedi, kapsam dışı
  M5 ve sonrası ............ BEKLEMEDE

GitHub'daki derleme ve statik denetimlerin geçmesi, yumrukların, tekmelerin ya da seyirci sesinin oyunda doğru
göründüğü/duyulduğu anlamına GELMEZ.

R3'te değişen:
  * Eklentide tek bir ekleme var: CROWD cue 0. Oyunun maçta ve girişte başlattığı seyirci uğultusunu (oyunun kendi
    keep_ambient_sound_playing'i) hikâye sahnesinde de başlatır; level 1-128 onun ses düzeyidir. Önceki demoda promo
    sırasında ve saldırıda ses tamamen kesiliyordu (videoda ölçüldü): uğultu hikâye sahnesinde hiç başlamıyordu ve
    mevcut hiçbir komut onu başlatamıyordu. 0.6.2 bu komutu yok sayar (eski hikâyeler aynen oynar).
  * DX demosu baştan yazıldı (NMU M45 DX ASSAULT): dört DX üyesi de koridorda görünür ve girer; Austin'i çevrelerler,
    yumruklarla saldırırlar, Triple H'nin clothesline'ı Austin'i yere indirir, yerde tekmelerler, Austin yerde kalır,
    DX tauntlarıyla biter. Stunner yok, finisher yok, sonuç ayarlı maç yok.
  * M1-M4R2 komutları, T0-T5 test hikâyeleri ve beşinci güreşçinin kurulumu değişmedi.


1. KURULUM
----------

1. NMU-Directing-M4.5R3.zip dosyasını Ultimate No Mercy klasörüne ("Ultimate No Mercy.exe" dosyasının olduğu
   klasör) çıkar.
2. "1 - Install NMU Directing.bat" dosyasına çift tıkla. Eklenti (0.6.3), M4R2 demosu, seyirci testi, T1-T5 ve
   yeni DX demosu (stories\nmu_m45_dx_ambush_dynamic.json, menüde "NMU M45 DX ASSAULT") kopyalanır. Kayıt, ayar ya
   da senin bir hikâyen değişmez.

Kaldırmak / geri dönmek için:
  "2 - Remove the add-on only.bat"   yalnız eklenti silinir; hikâyeler kalır ve yedek adımlarını oynar
  "3 - Remove everything.bat"        eklenti ve bu paketin bütün hikâyeleri silinir
  "4 - Roll back to M4R2.bat"        onaylı M4R2 eklentisi (0.5.0) geri konur; T1-T5 ve DX demosu silinir
  Doğrulanmış 0.6.2'ye dönmek istersen: GitHub'daki nmu-directing-m4-5-r2 sürümü olduğu gibi duruyor.


2. OYUNDA TEST - SIRAYLA
------------------------

T1-T5 0.6.2 ile geçti; R3 onların kullandığı hiçbir şeyi değiştirmedi: tekrar gerekmez.
İLK BAŞARISIZ TESTTE DUR ve 3. bölümdeki dosyaları gönder. OBS kaydını SESLİ al (ses de test ediliyor).

T0 - "NMU M4R2 DIRECTING DEMO"  (yaklaşık 2 dakika) - gerilemeye karşı
  Eskisi gibi görünmeli ve duyulmalı. Geçti: demo eskisi gibi bitti, maç yüklendi.

DX - "NMU M45 DX ASSAULT"  (yaklaşık 2,5 dakika)
  Güreşçiler yürürken A'ya basma (yürüyüş yarıda kalır). Bak ve dinle:
  a) Ses: promo dahil hiçbir anda ses tamamen kesilmiyor mu? Uğultu konuşmayı ve DX müziğini bastırmıyor mu?
     Müzik önce net duyulup yuhalar sonra mı başlıyor?
  b) Giriş: Triple H, X-Pac, Road Dogg ve Mr. Ass (sarışın, yeşil tayt) koridorun başında görünüyor mu?
     Triple H ile Mr. Ass birlikte, sonra X-Pac ve Road Dogg yürüyor mu? Dördü ön apron'dan birlikte giriyor mu?
     (Koridorun dibinden apron'a geçiş bir kamera kesmesiyle olur.)
     Triple H yerine başka biri (ör. Shawn Michaels) görünürse yaz.
  c) Çevreleme: dördü Austin'in dört yanında, Austin'e dönük, kimse kimsenin içinde değil mi?
  d) Yumruklar: yumruk Austin'e doğru mu, Austin her yumrukta sarsılıyor mu, ritim doğal mı?
  e) Clothesline: Triple H'nin kolu Austin'e değiyor mu, Austin sırtüstü yere düşüyor mu?
  f) Yerde: tekmeler yerdeki Austin'e uygun mu, yoksa üzerinden havaya mı gidiyor? Austin her darbede yerde
     sarsılıyor ve kalkmıyor mu? Ayaklar gövdesinin içinden geçiyor mu?
  g) Final: Austin yerde, DX ayakta/taunt, beşi geniş çekimde görünüyor mu? Kimse son pozda donmuş kalmıyor mu?
  h) Maç normal yükleniyor mu?
  Ekran beyaza kapanırken Mr. Ass son birkaç karede kaybolabilir (bilinen sınır).

BİLİNEN RİSKLER (oyunda ilk kez görülecek):
  * Yumruk 5044, ikinci yumruk 1876, Austin'in darbe tepkileri 5031/2565/2566/2567, clothesline 3381/3383,
    tekme 6867 ve yerde darbe 2901-2903 dosyaları oyunda hiç görülmedi.
  * Tekme 6867 ayakta bir rakibe atılan tekmedir. Oyunun yerdeki rakibe stomp'u hareket 4510'dur (dökümden), ama
    onun dosya numarası yalnız maç sırasında yüklenen bir tabloda: şimdilik okunamadı. Tekme havaya gidiyorsa bu
    beklenen sınırdır.
  * Seyirci tepkilerinin (69, 71, 72, 73, 78, 82) anlamı doğrulanmadı; yalnız 79 (yuhalama) doğrulandı.
    85/86/87 (önceki demoda tuş sayımına benzeyen) kullanılmadı.


3. GÖNDERİLECEK DOSYALAR
------------------------

  1. NoMercyRecompiled.log - oyun klasöründe ya da %LOCALAPPDATA%\NoMercyRecompiled içinde. Oyunu yeniden açmadan
     önce al.
  2. Oyun çöktüyse: crash_reports\crash_*.txt (en yeni) ve mümkünse aynı adlı _rdram.bin.
  3. Sesli OBS kaydı ve kısa bir not (yukarıdaki a-h'den hangisi sorunlu).
  Klasör yollarında Windows kullanıcı adın görünebilir; istersen paylaşmadan önce silebilirsin.


4. NASIL ÇALIŞIR (kayıt için)
-----------------------------

Oyuna göre her yönetmen sözcüğü, hiçbir şeyi atlamayan bir sahne "seçim testidir" (op 0x7_); oyun onu yok sayar.
Eklenti 0.87.0'ın derlenmiş iki yerine kanca atar (M1.1'den beri aynı): func_80106AB0 ve func_8010DD38. Oyunun
programına, ana moda ve 93 mevcut hikâyeye dokunulmaz (statik denetim). CROWD 0 oyunun kendi play_crowd_cue(0)
çağrısıdır; maçın ve girişin kullandığı yol.
Komut başvurusu: NMU_DIRECTING_REFERENCE.md. Kaynak: nmu-lab/directing/src/nmu_directing.c.
