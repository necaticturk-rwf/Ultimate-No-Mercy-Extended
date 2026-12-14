# ECW House Party SK v1.2 arenaları · Windows x64

Ultimate No Mercy 0.87.0 için ön sürüm. Aynı importer içinde **Arenalar** ve **Güreşçiler** sekmeleri var. Arena işlemleri kadroyu güncellemez. Bu pakette oyun, ROM ve hazır arena dosyası yoktur.

## Başlamadan önce

* Oyunu kapatın. İlk denemeyi tüm oyun klasörünüzün yedeği üzerinde yapın. Kendi kayıtlarınız ve ayrı tuttuğunuz içerikler için de yedek alın. Importer’ı oyunun dışındaki bir klasöre çıkarın.
* Mevcut oyunun `roms` klasöründe **WWF No Mercy USA Rev 1** ve **WWF WrestleMania 2000 USA** olmalı. WM2000 arenalarının oyunda etkin olduğunu kontrol edin. Örneğin ARENA sayfasında RAW IS WAR WM 2000 bulunmalı. 0.87.0 bu temel sahnelerin tablolarını kullanır.
* **WM2000 etkin değilse** yalnızca tarama ve importer önizlemesi kullanılabilir. WM2000’i ilk defa ekleyecekseniz bunu önce yedek kopyada yapın. Oyunun kendi ilk açılışı ek güreşçi ve paketler üretebilir. Açılış işlemi bitince oyunu kapatın. Importer bu işlemi yapmaz, orijinal oyunu güncellemez. Tekrar kurulum gerekmez.
* Yetkili **ECW House Party Mixtape SK Edition USA v1.2** dosyanızı hazır tutun. Oyun dışından seçebilirsiniz. Normalleştirilmiş boyut 37.568.308 bayt, SHA-256 `817bbb62eefe6030434d3869065e9e110cd7a7f2d13566bddf66c9dd4019b901`. .z64, .n64, .v64 ve tek ROM içeren ZIP okunur. Dosyayı roms içine koymak otomatik kurulum yapmaz.

## Kurulum

1. `Ultimate-No-Mercy-ECW-House-Party-Arena-Importer-Windows-x64.zip` dosyasını tamamen ayıklayın. **Ultimate No Mercy Importer.exe** dosyasını çift tıklayın.
2. **Arenalar** sekmesini açın. **Klasör seç** ile `Ultimate No Mercy.exe` dosyasının bulunduğu klasörü seçin. **ECW ROM’u seç** ile kaynak dosyanızı gösterin. Kaynak roms içinde zaten bulunduysa seçim gerekmez.
3. Satıra tıklayıp modeli inceleyin. Başlangıçta hiçbir kutu işaretli değildir. Arama işaretleri temizlemez. Kurulu olanlar ve ad çakışmaları atlanır.
4. Tek işlemle kurmak için **Tüm uyumlu ECW arenalarını aktar** düğmesine basın. Bu işlem arama filtresi dışındakileri de kapsar. Belirli arenalar için kutuları işaretleyip **Aktarımı önizle**, ardından **Seçilenleri aktar** düğmesini kullanın.
5. Listedeki adları, adetleri ve gereken alanı inceleyin. **Evet** ile onaylayın. Tamamlanana dek oyunu açmayın. **Raporu aç** son işlem kaydını, **Klasörü aç** arenas dizinini gösterir.
6. Oyunu yeniden açın. Exhibition → ARENA sayfasında aşağı ilerleyin. ECW etiketleri mevcut klasörlerin arkasına eklenir. Sağdaki fotoğraf ve VS arka planı temel WM2000 arenasını gösterir. Seçimi **etiketle** yapın. Importer’daki görüntü dönüştürülmüş modelden üretilir.
7. Custom Story için `match.arena` alanında tam adı kullanın, örneğin `"arena": "Hostile City"`. Kalıcı kimlik klasörün arena.json verisindedir. Oyun özel hikâyeleri adla eşleştirir.

## Güncelleme ve geri alma

**WM2000 veya Revenge ROM kümesini ya da oyun sürümünü değiştirmeden önce tüm ECW arena aktarımlarını geri alın.** Oyun paketleri yeniden üretilirse dosya numaraları değişebilir. Yeni paketler hazır olduğunda yeniden aktarın. Importer güncellemesi için yeni ZIP’i ayrı klasöre çıkarın. Önceki kurulumların üzerine yazılmaz.

* Oyun kapalıyken aynı oyun klasörünü seçin, Arenalar → **Son aktarımı geri al** → **Evet**. Son işlemle eklenen ve değişmemiş klasörler `.unm-arena-history/txn-…/backup` altına taşınır. Birden fazla işlemi sondan başa geri alın. Geri almak için kaynak ROM gerekmez.
* İşlem kesildiyse oyunu açmadan aynı düğmeyi kullanın. Hata sürerse işlem geçmişini ve düzenlenmiş klasörleri saklayın. Eksik, taşınmış veya düzenlenmiş klasörlerde otomatik geri alma durabilir. Kullanıcı değişikliklerini ayrı yedekleyin, gerektiğinde kurulum öncesi yedeğinize dönün. İşlem geçmişini veya kayıtları silmeyin.
* Oyun harici klasörleri ad sırasına göre numaralandırır. Sonradan klasör taşımak veya araya yeni klasör eklemek numaraları kaydırabilir. Özel hikâyeler için adları değiştirmeyin. İçe aktarılan bir arenayı kullanan hikâyeyi geri almadan önce başka bir arenaya yönlendirin.

## Windows oynanış kontrolü

Her satır için sonucu, oyunun sürümünü ve varsa ilk hatanın adımlarını kaydedin. ROM ve kayıt dosyalarını paylaşmayın.

- [ ] Yedi etiketi sayın. Hardcore TV, TNN, House Party, Hardcore Heaven, Nov.to Remember, Hostile City ve Heatwave için ayrı ayrı girişleri atlamadan tekli maç başlatın.
- [ ] Ring minderi, dört etek, direkler, seyirci, rampa ve sahneye bakın. House Party ve Hardcore Heaven’da kemer dokularını yakın ve uzak planda kontrol edin.
- [ ] İki girişi, ringe dönüşü, kamera geçişlerini, ekranlı sahneleri ve maç sonunu izleyin. Dört yanda bariyerlere, sahne kenarlarına ve rampaya yürüyün. Takılma, zemine gömülme veya görüntü kesilmesi arayın.
- [ ] Takım ve Hardcore maçlarını bitirin. Aynı oturumda ECW → başka ECW → standart arena geçişini ve yeniden başlatmayı deneyin. Özel hikâyeden bir arena seçin.
- [ ] Önceki özel arenalar, 58 + 67 + 64 güreşçi, giriş medyası, ilişkiler, ayarlar, sayfalar ve kayıtlarınızı karşılaştırın. Tekrar aktarımda yeni kopya oluşmadığını, geri alma sonrasında önceki arenaların kaldığını doğrulayın.
