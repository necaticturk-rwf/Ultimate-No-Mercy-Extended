# Saturday Night ve Monday Night Raw rötuşları

Paket, Windows x64 üzerinde Ultimate No Mercy 0.87.0 ile çalışır. Kurulu 58 Saturday Night ve 67 Monday Night Raw 1.1 güreşçisini kalıcı kimlikleri ve kaynak bilgileriyle tanır.

## Kurulum ve kullanım

1. Windows x64 ZIP'i bir klasöre çıkarın. Ultimate No Mercy'yi kapatın.
2. `Ultimate No Mercy Importer.exe` dosyasını açın ve `Ultimate No Mercy.exe` dosyasının bulunduğu klasörü seçin.
3. Oyun klasörünün `roms` dizinine kendi No Mercy USA Rev 1 ROM'unuzu ve güncelleyeceğiniz kadronun tam sürüm ROM'unu yerleştirin. Saturday Night için USA v1.0, Monday Night Raw için 1.1 gerekir.
4. Her koleksiyonun profilini seçin. Tek kadro için **SN rötuşlarını önizle** veya **MNR rötuşlarını önizle** düğmesini kullanın. İkisi için **İkisini birlikte önizle** düğmesini kullanın.
5. Alanları ve çakışmaları kontrol edin. **Önizlemeyi uygula** düğmesinden sonra onay verin. Importer yedek alır, dosyaları günceller ve son durumu diskten okur. İsterseniz **Raporu kaydet** ile JSON raporunu saklayın.

**Original ROM Accurate** varsayılan profildir. Kaynak animasyonlarını korur ve doğrulanan dönüşüm düzeltmelerini uygular. **Enhanced Wrestler Authenticity**, ayrıca onaylı karakter tercihlerini kullanır. Profil seçimi koleksiyon başına geçerlidir ve yeni aktarımda da kullanılır. Kurulu karakterlerin rötuşları için karakter listesinde seçim gerekmez.

## Yedekler ve kullanıcı düzenlemeleri

Yedekler oyun klasöründeki `.unm-roster-polish-backups` altında tutulur. **Son rötuşu geri al** düğmesi geri alma önizlemesini açar. Yarım kalan bir işlemde importer sonraki açılışta geri alma önizlemesini sunar. Bir güreşçinin sonradan düzenlenen dosyası varsa geri alma sırasında o güreşçinin ilgili dosya grubu korunur.

Profil alanları dosyalardaki kaynak ve mevcut değerlerle karşılaştırılır. Kullanıcının değiştirdiği yuvalar, onlara bağlı animasyon dosyaları ve `wrestler.override.json` çakışma olarak gösterilir. Birden fazla koleksiyon seçildiğinde işlem ortak yedek günlüğünü kullanır.

**CLI** seçeneklerini görmek için `ri_cli.exe --help` çalıştırabilirsiniz. `roster-polish-preview` ve `roster-polish-apply` çağrılarında aynı `--saturday original` ve `--monday enhanced` seçeneklerini kullanın. Uygulama çağrısı önizlemenin `preview_id` değerini alır.

## Dönüşüm notları

- Mable, Quebecer Jacques ve Mr. Hughes için Boss Man Slam’in Irish whip special zinciri kaynak açılışı ve Rev 1’in yerel yakalama kaydıyla kurulur.
- Saturday Night’ta Sid’in Jackknife Powerbomb’u ve Cactus Jack’in iki jest yuvası için Edit Mode seçimi güncellenir. Maç sırasında güreşçinin kaynak animasyonu ve hareket kaydı kullanılır.
- Enhanced profilde Typhoon’un CPU ikinci tercihi mevcut Body Avalanche yuvasına bağlanır. Original profiline dönüldüğünde importer’ın uyguladığı bu tercih geri alınır.
- Rev 1, bazı kaynak duruş kodlarını ve iç hareket yuvalarını seçime sunmaz. Edit Mode önizlemesi, kaynak animasyon eklentili hareketlerde stok karşılığı oynatabilir. Maçtaki kaynak animasyonlarını korumak için mevcut güreşçi klasörünün yedeğini saklayın.
