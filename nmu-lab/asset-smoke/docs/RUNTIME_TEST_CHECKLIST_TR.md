# NMU Asset Smoke Test M5.2.3A - oyun içi test listesi

**Durum:** hiçbir madde oyunda denenmedi; hepsi `UNVERIFIED`. Sonuçları siz işaretlersiniz (PASS / FAIL / not).
Aşamalar sırayla yapılır; ilk başarısız aşamada durun ve log klasörünü gönderin.

Hazırlık: Directing 0.7.0 kurulu. Oyun kapalıyken ilgili `.bat` çalıştırılır. Her aşamadan sonra `5 - Collect the log.bat`
(oyunu yeniden açmadan önce, çünkü oyun log'u her açılışta yeniler).

## Aşama A - OFF (stok Locker Room)
`1 - Install OFF` → oyun → Story Mode → `NMU M523A S1 FIXED`.
| # | Kontrol | Sonuç |
|---|---|---|
| A1 | Oda tamamen her zamanki gibi; fazladan bir nesne yok | |
| A2 | Sahne akışı normal (kameralar, karakterler, bitiş); çökme yok | |
| A3 | Başka bir mevcut hikâye (örn. `NMU M51 T2 - LOCKER ROOM`) hâlâ normal | |
| A4 | `smoke_events.txt`: `MODE 0`, `Locker Room is up`, `Locker Room is gone` satırları var, `BUILD` satırı yok | |

## Aşama B - SINGLE (sol çekmece bloğu)
`2 - Install SINGLE` → S1, sonra S2, S3.
| # | Kontrol | Sonuç |
|---|---|---|
| B1 | Bir blok görünüyor (54 geniş x 108 derin x 72 yüksek birim; yaklaşık bir güreşçinin yarı boyundan biraz az) | |
| B2 | Beklenen yerde: masanın sol-sahip köşesi, odanın ortası (dünya x 30-84, z 6-114, zemin y 0'dan 78'e) | |
| B3 | Zeminde mi duruyor (havada ya da zeminin içinde değil) | |
| B4 | Texture var (düz beyaz, düz siyah ya da bozuk renk değil); renkler `desk_pedestal` paletine benziyor | |
| B5 | Yüzler doğru yöne bakıyor (içi dışı değil, yüzler kaybolmuyor) | |
| B6 | Kamera değişse de blok yerinde, odanın duvarlarının önünde/arkasında doğru sıralanıyor | |
| B7 | Sahne bitince blok kayboluyor; hikâyeden sonraki maçta oda/arena normal | |
| B8 | S1'i art arda 3 kez oynayın: her seferinde aynı, çökme/yavaşlama/artan bozulma yok | |
| B9 | Log: `BUILD DONE: 1 part(s), 24 vertices`, `12 triangles, 1 native texture`, `RESTORE CHECK ... unchanged`, `TEARDOWN done`, `FREED 5 heap block(s) for 1 part(s)` | |

## Aşama C - FULL (Executive Desk)
`3 - Install FULL` → S1, S2, S3.
| # | Kontrol | Sonuç |
|---|---|---|
| C1 | Yedi parça masa olarak birleşik görünüyor (üst plaka, kenar şeridi, iki çekmece bloğu, ön panel, kaideler) | |
| C2 | Boyut: masa üstü Triple H'nin belinden biraz yukarıda (96 birim; güreşçi ~180) ve masa 264 x 144 | |
| C3 | Parçalar arasında boşluk, çatlak ya da yanlış üst üste binme yok; çizim sırası doğru görünüyor | |
| C4 | Dört texture da doğru parçada (üst, şerit, çekmece, panel) | |
| C5 | Her açıdan (S1 altı görüntü, S2 kaymalar) masa bütün; kayarken titreme/kaybolma yok | |
| C6 | S3'te iki güreşçi ile ölçek makul; masa içlerinden geçilebilir olsa da görsel sorun yok | |
| C7 | Kare hızı düşmüyor | |
| C8 | Sahne bitince masa kayboluyor, tekrar girişte yeniden kuruluyor (S1 x3) | |
| C9 | Log: `BUILD DONE: 7 part(s), 168 vertices`, `84 triangles, 4 native texture/palette pair(s)`, `RESTORE CHECK ... unchanged`, `FREED 23 heap block(s)` | |

## Aşama D - yalnızca bir görüntü sorunu varsa: tek değişkenli karşılaştırma
Önce varsayılan sürümün ekran görüntüsünü alın. Sonra `4 - Install a variant` ile **yalnızca birini**: 1/4 WM_LOOK kapalı ya da 2/5 vertex 200.
Aynı hikâyeyi aynı görüntüde oynayın; farkı yazın. İki ayarı birlikte denemeyin.

## Gönderilecekler ve sonuç kaydı
`smoke_log` klasörü + ekran görüntüleri/OBS + her aşama için PASS/FAIL ve not. Log satırlarını `docs\decode_log.py ile` çözebilirsiniz
(`python -I decode_log.py smoke_events.txt`); biz de çözeriz.

Önemli gözlem soruları (hata olmasa da yazın): masa tam nerede göründü (odanın hangi köşesi/duvarı), zemine göre yükseklik,
bir duvar ya da eşyayla kesişti mi, kameradan görünür miydi. Bunlar M5.2.3B'de yerleşimi düzeltmek için kullanılır.
