# ECW House Party Mixtape SK Edition USA v1.2 · arena araştırması

14 Aralık 2026 · SOURCE VERIFIED / CONVERSION VERIFIED. Adresler büyük uçlu görüntüye aittir. ROM konumları sıfırdan başlayan bayt ofsetleridir. RAM adresleri yüklenmiş N64 belleğindedir. [Veritabanı](ARENA_DATABASE.json) yalnız analitik üstveri tutar.

## Kimlik ve yükleme

| Girdi | SHA-256 |
|---|---|
| ECW SK v1.2, 37.568.308 bayt | `817bbb62eefe6030434d3869065e9e110cd7a7f2d13566bddf66c9dd4019b901` |
| No Mercy USA Rev A .n64, 33.554.432 bayt | `4ccd0a9ae43844d904bf0651c281173b8c7819ca31ba28c40e5e2810a81d5cac` |
| No Mercy Rev 1 büyük uçlu | `fc561fce443010b114cc8ea41226772b7b2a2d33055be163fad91ac9c3b096cb` |
| WM2000 USA karşılaştırma ve hedef temel paket | `cbd44033868d3747241f5028206056e64836d744c756b5c39dc7b3a446e8ce5b` |

ECW SHA-1 `e82673e3b792d3868621ac756f171b4e416735b2`, No Mercy büyük uçlu SHA-1 `91cee3d096f4a76644d8b35b9aead6448909abd1`. `ri_roms.cpp` normalleştirir. ECW AKI tabanı 0x144AA0, sınır tablosu 0x113C6C2, son sınır dahil 0x2848 girdi. Son değer 0xFF7C22. WM2000 tablosu 0x11778BE konumunda. Her dosyanın sınırları ardışık sözcüklerden gelir, düşük bit sıkıştırmayı belirtir. EcwHousePartyRom sınırları doğrular. RomFiles, ECW GameInfo ile açılır.

Ana blok ROM 0x1000 → RAM 0x80000400, 0x4B0C0 bayt. Giriş sahnesi bloğu ROM 0x4C180 → RAM 0x800E1BB0, 0x27210 bayt. Bu eşleme ECW dizgileri, model işaretçileri ve banka girdileriyle karşılaştırıldı. `wm3d_scenes` ve `wm_venues` bu iki bloktan okur.

## Seçim ve yükleyici kanıtı

Yedi ad işaretçisi ROM 0x70A28 / RAM 0x80106458. ROM 0x59F5C çevresindeki ad hazırlama döngüsü 0x59FA4’te yediyle sınırlandırılır. 0x5B4F8–0x5B508 ad erişimi. 0x9C488’de seçim alanı yüklenir, 0x9C48C’de `sltiu a0,7` koşulunun sonucu 0x9C498’deki ad çağrısını sınırlar. 0xAE6D0–0xAE6D8 ve 0xAED1C–0xAED24 aynı alanı 0x800B1014’e yazan yollardandır. 0x53484–0x534A4 sahne kaydını 52 bayt adımla adresler. Ana ring, etek, minder, zemin ve seyirci için incelenen ROM konumları sırasıyla 0x1BC6C, 0x1BD18, 0x1BD40, 0x1BF34 ve 0x1D7C0.

| Yuva | Adın ROM konumu | Ad | AKI geometri / malzeme | Model | Rampa / palet | Temel |
|---:|---|---|---|---:|---|---:|
| 0 | 709BC | Hardcore TV | 2F / 30 | 31 | 6FD / 655 | 13 |
| 1 | 709C8 | TNN | 31 / 32 | 31 | 6FD / 655 | 17 |
| 2 | 709D0 | House Party | 33 / 34 | 15 | 6CF / 66D | 18 |
| 3 | 709E0 | Hardcore Heaven | 35 / 36 | 17 | 6C5 / 66D | 19 |
| 4 | 709F4 | Nov.to Remember | 37 / 38 | 16 | 6E7 / 6A9 | 20 |
| 5 | 70A08 | Hostile City | 39 / 3A | 26 | 6F1 / 6B9 | 21 |
| 6 | 70A18 | Heatwave | 3B / 3C | 14 | 6DC / 68D | 22 |

Ad, tam ring listeleri ve giriş mimarisi ile doğrulanmış normal seçici toplamı **7**. 0x709B4’teki sekiz değer 0x59968 çevresinde ayrı kopyalanır. Sekizinci yuvanın bazı ring alanları 0x585 boş model ve sıfır palete gider. Sahne dizisinde 7–12 tek modelli 0x43/44 çiftini paylaşır, 13 ayrı 0x45/46 çiftiyle 30 model içerir, 14 sonlandırıcıdır. Bunları bağımsız oynanabilir arena olarak gösterecek isim ve seçim yolu saptanmadı. Özel modlara özgü gizli yolların yokluğu kanıtlanmadı.

## Modeller ve malzemeler

0x70340 / 0x80105D70 sahne tablosu. 20 baytlık model başlığını köşe grupları izler. 16 baytlık düğüm kayıtlarında ilk model, adet, bayraklar, konum ve Y dönüşü bulunur. Sıfır adet listeyi bitirir. Veritabanı model başına geometri, palet ve doku alt indekslerini içerir. ECW ve WM2000 görüntülerinde [0x47D60,0x48800) ile [0x6D000,0x7064C) eşit çıktı. **Yedi açılmış geometri bankası eşit, yedi doku bankası farklı.** Bu yüzden aynı tablolara göre yeniden kodlanan ECW geometrisi hedefin sahne ve duvar düzenine uyar. Her model yine ECW ROM’undan üretilir. Doku kimliği tek başına eşitlik sağlamaz.

* RAM 0x80047A1C/28 minder, 0x80047A50/5C etek, 0x80047A84/A4 zemin, 0x8004797C ve 0x8004799C bariyerler, 0x8004790C/14/1C köşe listeleri. AKI 0x5C2 minder, 0x5C0/1 malzeme çifti. Bariyer 0x645/6, zemin 0x647/8 ve 0x649/A. Örneğin 0x64A, WM’de 32×32 iken ECW’de 64×32. 0x80047AF4/7B14/7B34 ve özel grup 0x80047B5C/7C/9C iki kareli seyirciyi verir. Üçüncü grubun 0x603–611 aralığı kullanılır. Sıfır paletli kayıtlar çizim listesine girmez.
* Giriş ve maçta aynı sahne düğümlerinin farklı dönüşümleri, özgün yürüme alanı ve WM okuyucusunun sıralaması kullanılır. Ölçek 0,3 × kaydın +32 yarım sözcüğü / 2048. Hostile City maç ölçeğinde ek 0,8 çarpanı bulunur. Hedef poz noktası, masa boşluğu ve tribün kayması mevcut WM2000 uyarlamasına aittir. Ekran bayrağı 0x100, 0 ve 1’de bulunur. Logo adayları ve parlama paletleri kaydedildi. Ayrı afişler, özgün ışık komutları, ekran oynatımı, kaynak menü fotoğrafı ve VS eşlemesi tam çözümlenmedi.
* İlk iki pilot Hardcore TV ve Hostile City idi. Yedi önizleme kümesinde sırasıyla 66, 66, 73, 76, 69, 74 ve 64 parça karşılaştırıldı. WM2000 karşılığına göre değişen malzeme sayıları 42, 42, 47, 50, 38, 47 ve 41. Dönüştürülmüş geometrilerde fark bulunmadı. House Party ve Hardcore Heaven’da hedef paket iki farklı ECW malzemesi için tek palet numarası ayırır. Görünür kemer ile bir şeffaf panelin model ve malzemesi birlikte yer değiştirir. Eş boyutlu, tamamı sıfır paletli iki panel indeksleri paylaşır. Bilinmeyen çakışma işlemi durdurur.

## Hedef motor ve sınırlar

`arcade_arenas.cpp` klasör adına göre sıralar. `arena.c` her klasörü 23’ten itibaren listeler. 256 baytlık liste 10 standart, 13 ayrılmış ek satır ve en fazla 233 harici klasör taşır. 10 görünür satır kaydırılır. `arena_plays_as` temel satırı verir, `arena_there` etkin WM2000 paketini ister. `arena_file` seçili klasörün modeli ve malzemesini döndürür. `files.c` bu aramayı ek dosyalar için yapar. Paket numaraları 0x5000’den başlar, WM2000 ve Revenge bileşimine göre değişebilir. Bu nedenle `hdrfill.bin`, ilk açılış kaydı, `modextra.bin` ve `wmport.bin` doğrulanıp gerçek satır ve dosya konumları çözülür. Aynı numaralı farklı içerik reddedilir. Klasör başına ad ve etiket ayrı, yerleşik arenalar değişmez.

`ri_collide` ile dönüştürülmüş sahne, bariyer ve seyirciden hedef ızgara tekrar hesaplanır. Sayılar veritabanındadır. Oyun `walls_take` ile temel satırın duvarlarını, `arena_entrance.c` ile o satırın yollarını kullanır. Orijinal ECW çarpışma kodunun birebir aktarımı yapılmadı. Yeniden üretilen modeller ve parça sayıları birebir eşlendiği ve yedi maç çalıştığı için bu aktarımda yürütülebilir oyun dosyasını değiştirmek gerekmedi. İki ROM ile bağımsız çalışma için etkin satır kontrolünün yanında dosya numaraları, kamera, giriş, önizleme ve duvar tablolarının klasörden ayrı okunması gerekir. Yalnızca etkinlik kontrolünü kaldırmak boş tablolara eriştirir.

PR #3 yalnızca okundu. Bağımsız sekmeler, kalıcı kaynak kimliği, seçim incelemesi ve uyumluluk kaydı örnek alındı. Bu dalda Hulkamania kodu, Expansion Pak işlemi veya Cutscene Lab değişikliği yoktur.
