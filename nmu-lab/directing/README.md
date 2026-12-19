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
  M4.5 Revision 3 (0.6.3) .. bu paket. DX demosu oyunda çökmeden bitti; giriş - saldırı öncesi ONAYLANDI.
  M4.5 R4 (yalnız JSON) .... DX demosunun saldırı bölümü yeniden yazıldı (aşağıda). OYUNDA DENENMEDİ.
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


R4 (yalnız JSON, eklenti 0.6.3 aynen): R3 paketi kuruluysa yalnız şu dosyayı değiştir:
  oyun klasörü\stories\nmu_m45_dx_ambush_dynamic.json  (GitHub'daki yeni sürümüyle; menü adı aynı)
  Saldırı artık tek tek ve sırayla: Mr. Ass (arkadan), X-Pac, Road Dogg, Triple H (Austin'i yere indirir).
  1876 (ipi çeken apron dosyası, bir dönüşüm hatasıydı), clothesline, yerde düşürme tepkileri ve saldırı sonrası
  yürüyüşler kaldırıldı.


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

DX - "NMU M45 DX ASSAULT" (R4)  (yaklaşık 2 dakika)
  Giriş ve promo R3 ile aynı (onaylı). Güreşçiler yürürken A'ya basma. İlk yumruktan sonrasına bak ve dinle:
  a) Ayakta: yumruklar tek tek mi (Mr. Ass arkadan, X-Pac sağdan, Road Dogg soldan, Triple H önden)? Saldıran
     Austin'in içine giriyor mu? Bekleyen DX üyeleri yerinde mi, birbirine yumruk atıyor gibi görünen var mı?
  b) Austin her yumrukta sarsılıyor mu (yumruğun değdiği anda)? Bir sonraki yumruk, önceki tepki bitmeden geliyor mu?
     Aralar uzun mu kısa mı?
  c) İpler: herhangi bir anda ip uzuyor ya da çekiliyor mu? Herkes iplerin içinde mi?
  d) Triple H'nin yumruğu: Austin doğal biçimde sırtüstü düşüyor mu, çömelip donuyor mu?
  e) Yerde: tekmeler sırayla mı, Austin her tekmede yerde sarsılıyor mu, tekmesiz sarsılma var mı? Ayak gövdenin
     üstünden mi geçiyor, gövdeye değiyor gibi mi görünüyor?
  f) Final: Austin yerde, Triple H tauntı, beşi geniş çekimde, kısa mı? Kimse donmuş kalmıyor mu?
  g) Seyirci: saldırıda yükselip sonra uğultuya dönüyor mu, sayım benzeri ses yok mu?
  h) Maç normal yükleniyor mu?

BİLİNEN RİSKLER (oyunda ilk kez görülecek):
  * Austin'in ayaktaki tepkisi "hurt" (sahne 23) ve yumruğun (5044) uzunluğu bilinmiyor; 64 karelik aralık bir tahmin.
  * Yumruğun saldıranı ≈ 62 birim ileri taşıdığı R3 kaydından ölçüldü (±15): saldıran biraz kısa ya da biraz içeri
    kalabilir.
  * Tekme 6867 bel hizasında: yerdeki gövdeye gerçek temas gösteremez; tepki bacağın uzandığı kareye bağlandı.
    Gerçek stomp dosyası (hareket 4510) maç sırasında alınmış bir bellek görüntüsü gerektirir.
  * Seyirci tepkilerinden yalnız 79 (yuhalama) doğrulandı.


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
