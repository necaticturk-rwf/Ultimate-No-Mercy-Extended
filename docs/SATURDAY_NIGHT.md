# Brian Pillman ve Ultimate No Mercy 0.87.0

0.87.0, ayrı EXE derlemeden bağımsız güreşçi klasörlerini okuyabiliyor. Tam bir klasör dört düşük ayrıntılı model
descriptor’ı, model dosya havuzu, 64×64 CI4 portre ve sabit metin ID’si kullanır. `moves.json` 292 hareket yuvasını,
bayrakları, hareket kayıt değişikliklerini ve klasöre ait `own:` hareketlerini destekler. Maç içindeki hareketlerle
Edit Mode verisi farklı yollardan yüklenir. Oyun yetenekleri ve Edit Mode’un kopyaladığı hareketleri
`wrestler.json` içindeki 216 baytlık paketlenmiş `moveset` alanından alır. Bu yüzden yalnızca `moves.json` ile CPU AI
ve Edit Mode uyumluluğu tamamlanmaz.

## Windows x64 aracı

Komutlar `ri_cli.exe` bulunan dizinde PowerShell’den çalıştırılır. ROM dizininde yetkili yerel kopyalar kullanılır.
Aracın çalışması için Python veya bir geliştirme aracı gerekmez.

```powershell
.\ri_cli.exe saturday-night-capture "C:\oyun\roms"
.\ri_cli.exe saturday-night-model "C:\oyun\roms" "C:\aktarma-test\Pillman-model"
```

İlk komut, doğrulanmış USA v1.0 ROM’undan `0x0503` kaydının dört kostümünü oyunun kendi model yükleyicisiyle kurar ve
descriptor özetlerini yazdırır. İkinci komut ayrıca No Mercy USA Rev 1 gerektirir. Hedef oyun için dört descriptor,
dosya havuzu ve birinci kostümün kaynak yüzünden çizilen portreyi yeni bir dizine yazar. WM2000 dönüştürücüsü
No Mercy’nin el geometrisini kullanır ve kaynak modelin bileklerini buna uyarlar. Portre bu dönüştürülmüş modelden
çizilir. Kadro kaydı için hareketler, yetenekler ve oyun içi doğrulama bekliyor.

## Gerçek kaynak verisiyle doğrulananlar

USA v1.0 yükleyicisi, ROM `0x03E00000` adresinden `0xC124` bayt okuyarak 12.361 dosya sınırını tek tabloda
yükler. Önceki araştırmada ayrı tablo adayı olarak kaydedilen `0x03E0A1E0` bölgesi bu tablonun devamıdır.
Kaynak oyun 76 roster işaretçisini genişletilmiş RAM’e taşır. Pillman’ın kayıt adresi `0x80401650` olur ve
ID’si `0x0503` kalır. Yetkili ROM üzerinde, mevcut araştırma yorumlayıcısıyla çalıştırılan sınırlı Select ve
maç yükleyicisi dört farklı descriptor üretti. Dördünde de 20 ana gövde parçası ile yüzün doku ve palet
işaretçileri bulundu. Bu doğrulama kaynak oyun rutini ve yerel ROM üzerinde yapıldı. Windows C++ çıktısının
eşdeğerliği, 0.87.0’da görünüm, finisher, CPU AI, Edit Mode, kayıtlar ve maç türleri ayrıca doğrulanmalıdır.

Tam klasör hazır olduğunda hedef metin ID’si `saturday_night_usa_1_0_0503_brian_pillman` olur. 0.87.0’ın önerilen
varsayılan akışı güreşçiyi MORE sayfasına alabilir. Düzenlenmiş `select_pages.json` varsa oyuncu mevcut ayarları
içinden bu ID’yi kullanabilir. Sayfa başlığı sınırı 15 karakter olduğu için kategori adı `SATURDAY NIGHT` biçimindedir.
