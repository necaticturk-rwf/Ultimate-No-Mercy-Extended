# WCW Saturday Night kadro aktarımı

Windows x64 için **Ultimate No Mercy Importer.exe**, resmî Ultimate No Mercy 0.87.0 kurulumuna
WCW Saturday Night Remastered USA v1.0 kadrosunu ekler. Aktarılan güreşçiler oyunun mevcut klasör biçimini kullanır.

## Kurulum

1. Ultimate No Mercy’yi kapatın. Yerel **WCW Saturday Night Remastered USA v1.0** ve **WWF No Mercy (USA) (Rev 1)**
   ROM’larını oyunun `roms` klasörüne koyun. Araç ROM’ları içerik parmak iziyle tanır. WrestleMania 2000
   kurulumda bulunabilir. Saturday Night dönüşümü için gereken kaynaklar ilk iki ROM’dur.
2. GitHub Actions’tan `Ultimate-No-Mercy-Importer-Windows-x64` artifact ZIP’ini indirip açın.
   **Ultimate No Mercy Importer.exe** dosyasını çalıştırıp oyun EXE’sinin bulunduğu klasörü seçin.
3. Listedeki güreşçileri işaretleyin veya **Tümünü seç** düğmesini kullanın. **İçe aktar** düğmesine basın.
   Pencere ilerlemeyi ve her güreşçinin sonucunu gösterir. **Raporu kaydet** seçeneği ayrıntılı bir JSON oluşturur.
4. Oyunu açın ve Superstar Select’te **SATURDAY NIGHT** grubuna geçin. Stok oyun grubu dokuzarlı sayfalara böler.
   Kurulumda **Merge Same Wrestlers** açıksa oyun kendi aile kurallarını uygular.
   Stok oyun `select_pages.json` içindeki gruplardan ilk 32 sayfayı alır. Daha kalabalık kurulumlarda `unlisted`
   ayarı kalan güreşçilerin `MORE` sayfalarında görünüp görünmeyeceğini belirler.

Aktarım klasörleri `wrestlers/Other/SATURDAY NIGHT/` altında oluşturulur. Brian Pillman’ın kimliği
`saturday_night_usa_1_0_0503_brian_pillman` olarak devam eder. Oyundaki adı kaynakla aynı şekilde `FLYIN' BRIAN`’dır.
Diğer kimliklerin son dört hanesi kaynaktaki kodu gösterir. Çakışma denetimi klasör taşınmış olsa da ID üzerinden yapılır.
Normal aktarımda kurulu güreşçiler atlanır. Yeni güreşçiler eklenirse araç seçim grubunu ve çözümlenebilen rakip eşleşmelerini
ekleyebilir. Var olan sayfa dosyası güncellendiğinde özgün içerik `select_pages.json.backup-*` olarak saklanır.
İptal isteği geçerli güreşçinin dönüşümü bitince uygulanır. Sorunlu bir sayfa dosyası düzeltilip aktarım yeniden çalıştırılabilir.

## Kurulu güreşçilere rötuş uygulama

1. Oyunu kapatın ve importer’da oyun klasörünü seçin. Saturday Night profilini seçip **SN rötuşlarını önizle** düğmesine basın.
2. Raporda alanların eski ve önerilen değerlerini inceleyin. **Korundu** satırları kullanıcının düzenlediği veya
   kaynağı doğrulanamayan alanları gösterir. İsterseniz önizlemeyi **Raporu kaydet** ile dışarı alın.
3. **Önizlemeyi uygula** düğmesini seçin. Importer önce yedekleri oyun klasöründeki
   `.unm-roster-polish-backups` dizinine yazar. Yarım kalan işlem sonraki önizlemede geri alınabilir.

İki kadroyu birlikte güncelleme ve profil değiştirme adımları birleşik kılavuzda bulunur. [Birleşik rötuş kılavuzu](COMBINED_POLISH.md)

Araç güreşçileri kalıcı kimlikle bulur. Rötuş; paketlenmiş hareketleri, ilgili maç yuvalarını ve dönüşüm raporlarını
alan bazında karşılaştırır. `wrestler.override.json` ile tanımlanan hareket paketi kullanıcının düzenlemesi olarak
korunur. Yedekteki `journal.json` göreli dosya yollarını, numaralı `.before` dosyaları da önceki içeriği gösterir.
Oyun kayıtları, hikâyeler, seçim sayfaları, modeller, portreler, temalar ve kostümler bu güncellemenin dışındadır.

## Dönüşüm kapsamı

- Kaynak 76 kayıt içerir. Bunlardan 48 güreşçi, sekiz menajer ve iki valet aktarılır. 16 Edit/CAW yuvası ve iki
  boş kayıt atlanır. Rol bilgisi oyunun rastgele seçim filtrelerine gider. Oyuncu menajerleri elle seçebilir.
- 58 karakter için kaynak profil, yüz, saç ve gövde görünümü, toplam 232 kostüm descriptor’ı ve 232 portre üretilir.
  Portreler ilgili kostümün modelinden çizilir. Modelde pilotun No Mercy el geometrisi ve bilek uyarlaması kullanılır.
  Gövde ölçeği kaynaktan okunup 0.87.0’ın `size` alanına yuvarlanır. Yedi karakterin kaynak görünümü dört yuvada da aynıdır.
- Hareket dönüştürücü izin verilen taşıyıcı hareketleri, kaynak animasyon çiftlerini, hareket kaydı alanlarını ve special
  bayraklarını işler. Aynı animasyon dosya içeriği bir güreşçinin klasöründe bir kez saklanır. `own:` hareket kimlikleri
  her güreşçinin klasöründe çözümlenir. Ortak No Mercy, WrestleMania 2000 ve Revenge hareket kitaplıkları korunur.
- 58 giriş teması Saturday Night’ın ses bankasından çıkarılır ve stok oyunun okuyabildiği biçime dönüştürülür.
  Kaynak kadrodaki 58 Titantron alanının değeri sıfırdır.

## Uyumluluk ve tanılama

Yetkili Saturday Night ve No Mercy ROM’larıyla 58 klasörün tamamı üretildi. Her kostümün model, mesh, doku ve palet
referansları, portreleri ve her güreşçinin hareket paketi ile yerel animasyon bağımlılıkları doğrulandı.
Resmî 0.87.0 Windows EXE’si, Wine altında tüm 58 kaydı ve mevcut WrestleMania 2000 kadrosunu aynı kurulumda yükledi.
Sting, Ric Flair, Vader, Great Muta, Abdullah the Butcher ve Brian Pillman ile Singles, Tag Team, Triple Threat,
Arcade Royal Rumble, Survivor elemesi ve Custom Story kemer maçı çalıştırıldı. Edit Mode, Pillman’ın klasör modelini
yükledi. Ayrı Battle Royal akışı ve Edit Mode’da yapılan bir değişikliğin oyun içinden kaydedilip yeniden yüklenmesi
doğrulanmayı bekliyor.

- Arayüz **Kısmi** gösterdiğinde klasör kurulmuştur ve `conversion.json` etkilenen kaynak alanlarını listeler.
  Arn Anderson’ın Spinebuster’ı, İrlanda kamçısı special’ı için ayrılmış 94/95 yuvalarını kullanır. Back Toss
  normal İrlanda kamçısı yuvasında oynanabilir. Steamboat’ın Arm Dragon Screw’ü ve karşı hamlesi, Rev 1’deki
  eş animasyonlu yerel hareket kayıtlarını kullanır.
- Kaynak yetenek 43, CPU’nun ikinci tercih hareketinin yuvasıdır. Importer bu alanı son maç yuvasına çevirip
  hedef 48’e paketler. Pillman’da `0x0101` hareket yuvası 257’yi ve Flying body press’i gösterir.
- Rakip ilişkileri stok oyunun `rivals.json` desteğiyle kalıcı kimliklerden çözülür. Eşlikçi ilişkileri ve
  kadroda karşılığı bulunamayan kaynak kimlikleri karakter raporunda yer alır. Missy Hyatt’ın iki normalizasyonu
  da raporlanır.
- Edit Mode’un stok paketi özel animasyonları kaydedemez. Düzenleyicideki kopyalar paketlenebilir No Mercy hareketlerini
  kullanır. Maça özgü 48 yuvanın stok kayda nasıl sığdırıldığı `target_required_defaults` altında görülür.

Her klasörün raporu kaynak ve hedef hareket yuvalarını, dönüştürülen ve eşleşmeyen hareketleri, stok paketleme
ayarlamalarını ve kostüm doğrulamalarını içerir. İleri kullanım için `ri_cli.exe roster-scan <oyun-klasörü>` ve
`ri_cli.exe roster-import <oyun-klasörü> [güreşçi-ID ...]` komutları JSON verir. Önceki `saturday-night-install-pilot`
ve deney komutları kullanılabilir.

## Teknik tasarım

`tools/romimport/native/roster_import.cpp` kaynak adaptörlerini çalıştırır, kurulum kilidini tutar ve tamamlanan
klasörü yerine taşır. `saturday_night_model.cpp` bu sürümün kaynak Select ve maç yükleyicilerini çalıştırarak her
kostümün etkin modelini bulur. Hareket ve model dönüşümü mevcut WrestleMania 2000 ve Badd Blood bileşenlerini kullanır.
Yeni kaynaklar için her adaptör kendi ROM parmak izini, roster düzenini ve varlık çözümlemesini doğrulamalıdır.

USA v1.0 yükleyicisi `0x03E00000` adresinden `0xC124` bayt okuyarak 12.361 dosya sınırını tek tabloda yükler.
`0x03E0A1E0` bölgesi aynı tablonun devamıdır. Kaynak oyun 76 roster işaretçisini genişletilmiş RAM’e taşır. Pillman’ın
etkin kaydı `0x80401650` adresindedir. Giriş teması başlığı, kontrol ve örnek verisi sırasıyla `0x12D9048`,
`0x12D9A98` ve `0x12DC0F8` adreslerindedir.

Importer GPL-3.0 kapsamındaki Ultimate No Mercy ve ilgili upstream çalışmasına dayanır. Artifact’te kaynak lisansı ve
derlemede kullanılan üçüncü taraf lisansları bulunur. Güreşçi varlıkları oyuncunun yerel ROM’larından üretilir.
