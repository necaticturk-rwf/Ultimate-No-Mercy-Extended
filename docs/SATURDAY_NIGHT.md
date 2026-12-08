# Brian Pillman pilotu · Ultimate No Mercy 0.87.0

Windows x64 aracı, Saturday Night’taki Brian Pillman için stok 0.87.0’ın okuyabildiği bir güreşçi klasörü
oluşturur. Pilot, stok oyun EXE’siyle çalışır.

## Kurulum

Oyun kapalıyken yetkili yerel **WCW Saturday Night Remastered USA v1.0** ve **WWF No Mercy USA Rev 1**
ROM’larını 0.87.0’ın `roms` klasörüne koyun. Araç ROM’ların içerik parmak izini doğrular. Artifact ZIP’ini
açın ve `ri_cli.exe` bulunan dizinden şu PowerShell komutunu çalıştırın.

~~~powershell
.\ri_cli.exe saturday-night-install-pilot "C:\Oyunlar\Ultimate No Mercy"
~~~

Araç klasörü geçici dizinde hazırlar ve `wrestlers/Other/Saturday Night/` altına taşır. Aynı metin ID’sine
sahip bir klasör başka bir konuma taşındıysa da tekrar kurulum onu kullanır. Kadro ID’si
`saturday_night_usa_1_0_0503_brian_pillman` ve oyundaki adı `FLYIN' BRIAN` olur. Stok seçim sayfalarında
güreşçi `MORE` bölümünden bulunabilir. Feature dalındaki `mod/select_pages.json` tanımı grup adı olarak
`SATURDAY NIGHT` kullanır. Mevcut bir özel sayfa metin ID’siyle güreşçiyi gösterebilir.

`--help`, yerel model karşılaştırması ve kurulum dışı klasör çıktısı için ek komutları gösterir.
`saturday-night-folder` stok oyunun `firstrun/romimport` dizinindeki yükleme haritasını okur.
Pillman tek pilot güreşçidir. Toplu aktarım ve oyun açılışında otomatik kurulum bekliyor.

## Gerçek ROM’larla doğrulananlar

- Kaynak Select ve maç yükleyicisi Pillman’ın taşınmış `0x0503` kaydından dört ayrı görünüm üretti.
  Gövdenin 20 parçası, yüz, dokular ve paletler Saturday Night ROM’undan gelir. Dönüştürücü No Mercy’nin
  el geometrisini kullanır ve bilekleri uyarlar. Dört portre, ilgili görünümün dönüştürülmüş modelinden çizilir.
- 143 dolu kaynak yuvanın 135’i aktarıldı. Maçta kullanılan ilk animasyon çifti 80 yuvada hedefle birebir
  eşleşti. 54 yuva kendi yerel animasyon dosyalarını kullanır. Bir yuva oyunun aynı işi yapan hareketine bağlanır.
  51 türetilmiş hareket de eşleştirildi. Tornado DDT’nin animasyon çifti eşleşti ve special bayrağı korundu.
  Değişen iki taunt animasyonu kaynaktan aktarıldı.
- 216 baytlık moveset, No Mercy’nin kendi paketleme ve açma rutinlerinden geçti. Paketlenen yuvalar, üç
  hareket bayrağı ve eşleştirilen yetenek değerleri geri okumada korundu. Kaynak yetenek alanı 43 için hedef
  eşlemesi bekliyor. Dolu sekiz kaynak yuvanın stok pakette karşılığı bulunamadı.
- Resmî 0.87.0 Windows EXE’siyle Wine üzerinden başsız testte Singles, Tag ve Arcade Royal Rumble maçları oynandı.
  Tag testinde dört kostümün her biri kendi model dosyalarını yükledi. Bir oyuncu slotu ve üç CPU slotu
  kullanıldı. Pillman, stok kadroyla ve WrestleMania 2000’in içe aktarılan kadrosuyla birlikte yüklendi.
  Maç belleğinde dört slotun da Tornado DDT kaydı `4000` ve special bayrağı doğrulandı.
- Taşınmış bir Pillman klasörü, kullanıcı değişikliği ve test kayıt dosyasıyla tekrar kurulum sınandı.
  Yeniden denemeden önceki ve sonraki dosya özetleri eşleşti.

Edit Mode’un stok paketleyicisi özel animasyonları saklayamaz. Kopyalanan karakter bu yuvaların paketlenebilir
No Mercy karşılıklarını kullanır. Hareket ve yetenek kaydının ayrıntıları `conversion.json` dosyasındadır.
Tam Edit Mode akışı, kalan maç türleri ve ekranda çizilen görünüm için oyun içi doğrulama bekliyor.

## Kaynak düzeni

USA v1.0 yükleyicisi, `0x03E00000` adresinden `0xC124` bayt okuyarak 12.361 dosya sınırını tek tabloda yükler.
Önceki araştırmadaki `0x03E0A1E0` bölgesi bu tablonun devamıdır. Kaynak oyun 76 roster işaretçisini
genişletilmiş RAM’e taşır ve Pillman’ın gerçek kayıt adresi `0x80401650` olur. `conversion.json`, her kostümün
kaynak descriptor özetini, dönüşüm kapsamını ve eşleştirilemeyen girdileri kaydeder.
