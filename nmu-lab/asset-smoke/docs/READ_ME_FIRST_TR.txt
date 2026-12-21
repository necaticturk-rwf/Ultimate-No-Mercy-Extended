NMU ASSET SMOKE TEST - M5.2.3A (deneysel, v0.1)
===============================================

DURUM: Bu paket yalnızca STATİK ve DERLEME denetimlerinden geçti. Oyunda HİÇBİR ŞEY denenmedi.
Bu yüzden hiçbir özellik "VERIFIED" ya da "APPROVED" değildir; o kararı oyundaki sonucunuzdan sonra siz verirsiniz.

Amaç: ilk özgün NMU asset'ini (Executive Desk Pilot v0.1) stok Locker Room'un içinde, oyunun kendi çizim
yoluyla görmek. Bu Custom Environment Loader DEĞİLDİR: yeni mekân, çarpışma, animasyon, ses yok; masa yalnızca
görsel bir test nesnesidir (içinden geçilebilir).


1. GEREKENLER
-------------
  * Ultimate No Mercy 0.87.0 (Windows x64) ve içindeki "Ultimate No Mercy.exe".
  * NMU Directing eklentisi 0.7.0 (nmu_directing.nrm) KURULU olmalı: test hikâyelerinin sabit kameraları ve
    karakter konumları onun yönetmen komutlarıyla çalışır. (Yoksa hikâyeler yedek adımlarla oynar; kamera sabit olmaz.)
  * Python gerekmez. ROM ya da oyun dosyası pakette yok.


2. KURULUM / KALDIRMA
---------------------
  1. ZIP'i Ultimate No Mercy klasörüne açın ("Ultimate No Mercy.exe"nin yanına). "NMU Asset Smoke Test" klasörü oluşur.
  2. Oyun KAPALIYKEN, aşağıdaki .bat dosyalarından birini çift tıklayın. Aynı anda yalnızca bir mod kurulu olur
     (hepsi aynı dosya adını kullanır: assets\mods\nmu_asset_smoke.nrm; yenisi eskisinin yerine geçer).
  3. Oyunu başlatın. Bir şeyi değiştirmek için oyunu kapatıp başka bir .bat çalıştırın (canlı geçiş yok).
  Kaldırma: "6 - Remove the Smoke Test.bat". Yalnızca nmu_asset_smoke.nrm (her kopyası) ve 3 test hikâyesi silinir.
  Kayıtlara, ayarlara, mods.json'a, ROM'a, programa ve Directing eklentisine dokunulmaz. Aynı adlı sizin hikâyeniz
  (içinde "NMU Directing M5.2.3A" yazmayan) hiç ezilmez ya da silinmez.


3. ÜÇ MOD
---------
  1 - Install OFF     STOK Locker Room. Masa kurulmaz; eklenti yalnızca log yazar (kontrol testi: oda hiç değişmemeli).
  2 - Install SINGLE  Yalnızca desk_left_pedestal (sol çekmece bloğu): 1 mesh, 24 vertex, 12 üçgen, 1 texture + 1 palet.
  3 - Install FULL    Yedi parçanın tamamı: 7 mesh, 168 vertex, 84 üçgen, 4 texture, 4 palet (scene_layout.json sırasıyla).
  4 - Install a variant   YALNIZCA ilk sonuçtan sonra, istenirse: varsayılandan TEK ayar farklı sürümler
                      (WM_LOOK kapalı ya da vertex rengi 200,200,200). İkisi birden değişmez.
  Varsayılan yerel çizim ayarları (dönüştürücünün varsayılanları): WM_LOOK açık, vertex baytları 255,255,255,
  mesh ölçeği 6, mesh ofseti 0, texture clamp/clamp.


4. TEST HİKÂYELERİ (Story Mode, "NMU M523A ..." adlı menü girdileri)
-------------------------------------------------------------------
  Hepsi Locker Room'da geçer; yalnızca doğrulanmış Directing komutlarını kullanır (konum, sabit kamera, kayma).
  Oyuncu seçimi: hikâyeyi başlatırken herhangi bir seçim yeterli; sahnedeki karakterler hikâyenin kendisindendir:
  Triple H ve X-Pac. Her sahne sonunda sıradan bir maç gelir; sahneyi izledikten sonra oyundan çıkabilirsiniz.
    S1 FIXED   Masa altı sabit görüntüden (üç çeyrek açılar, yüksekten, sahibinin tarafından). Triple H masanın
               sahibi tarafında (150, 0, -45) ölçek için durur. Her görüntü yaklaşık 5 saniye.
    S2 SWEEPS  Üç kamera kayması (ön solundan sağına; yükselerek; arkadan soldan sağa).
    S3 SCALE   Triple H masanın ziyaretçi tarafında, X-Pac sahip tarafında; ölçek karşılaştırması.
  İlk önce S1'i oynayın. Sırayla: OFF (S1), SINGLE (S1, sonra S2, S3), FULL (S1, S2, S3).


5. NE ARANIR (ayrıntı: docs\RUNTIME_TEST_CHECKLIST_TR.md)
---------------------------------------------------------
  OFF: oda her zamanki gibi mi? Masa yok mu? Çökme yok mu?
  SINGLE/FULL: masa görünüyor mu? nerede? (beklenen: odanın ortasında, sahne zemininde; zemin y=0)
    boyut doğru mu (masa üstü Triple H'nin belinde, ~96 birim), texture'lar var mı (düz beyaz/siyah değil),
    parçalar yanlış sırada üst üste binmiş mi, titreşme/kırılma var mı, oda kamerası ve karakterler normal mi,
    sahne bitince masa kayboluyor mu, aynı sahneye tekrar girince (S1'i 3 kez oynayın) yine temiz mi, çökme var mı?


6. GERİ GÖNDERİLECEKLER
-----------------------
  1. "5 - Collect the log.bat" çalıştırın (oyunu kapattıktan sonra; oyunu yeniden açmadan): "smoke_log" klasörü
     oluşur (NoMercyRecompiled.log, smoke_events.txt, varsa son crash raporu). Klasörü gönderin.
  2. Mümkünse S1'in ekran görüntüleri ya da kısa OBS kaydı + hangi modu denediğiniz + gözlemleriniz.
  Klasör yollarında Windows kullanıcı adınız görünebilir; paylaşmadan önce silebilirsiniz.


7. TEKNİK NOT (kısa)
--------------------
  Eklenti oyunun hiçbir tablosunu yazmaz; kendi kemik/parçalarını oyunun belleğinde (heap) oyunun kendi çağrılarıyla kurar,
  oda kapanınca çizim listesinden çıkarıp belleği geri verir. "Orijinal işaretçileri geri yükleme" diye bir iş yoktur
  (hiçbiri değiştirilmez). Ayrıntı: docs\IMPLEMENTATION_REPORT.md. Log satırlarını çözmek: docs\decode_log.py.
