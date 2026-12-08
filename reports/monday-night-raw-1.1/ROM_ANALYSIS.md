# Monday Night Raw 1.1 ROM analizi

| Alan | Ekli ROM |
| --- | --- |
| Dosya boyutu | 32.545.256 bayt (`0x1F099E8`) |
| Bayt sırası | Büyük uçlu N64 (`80371240`, z64) |
| N64 başlığı | `Monday Night RAW`, `NWXE`, ABD/NTSC |
| Sürüm | Ekteki 1.1 dağıtımı. Kartuşun dahili sürüm baytı `00` |
| Kartuş CRC1 / CRC2 | `2cefe043` / `e5e6f10f` |
| Dosya CRC32 | `0f86495e` |
| Dosya SHA-1 | `9eeb8701addf2ad03228657eaea57e69e19ddf30` |
| Dosya SHA-256 | `89bb8a56a66a2d8baff6436d5ad0783f142007a01f67faa1388e0f8bb66d89db` |

Tarayıcı z64, v64 ve n64 verisini büyük uçlu biçime çevirip SHA-1, SHA-256 ve uzunluğu doğrular. Başlık kabul için yeterli değildir. Kaynak çözümü, yetkili retail WrestleMania 2000 USA ve hedef No Mercy USA Rev 1 ROM’larıyla karşılaştırıldı.

## Bankalar ve yükleme haritası

| Yapı | Monday Night Raw 1.1 | Gözlem |
| --- | --- | --- |
| Önyükleme | ROM `0x40–0xFFF` | Retail WrestleMania 2000 ile aynı |
| Ana kod/veri | ROM `0x1000` → RAM `0x80000400` | Roster işaretçileri `0x800411B0` |
| Select | ROM `0x4C180` → RAM `0x800E1BB0` | `0x800F6180` başlatıcısı ve `0x80090320` kostüm çalışma alanı |
| Maç | ROM `0xD2730` → RAM `0x800E1BA0` | Model yükleyici `0x800144C0` |
| AKI dosya bankası | Taban `0x144AA0`, sınır tablosu `0x10812A6` | 10.312 sınır, 10.311 dosya kimliği, 5.279 ve 5.280 boş |
| Hareket ve parametreler | Hareket kayıtları `0x3AD`, indeksler `0x3AE–0x3AF` | 67 dolu kaydın açılmış hareket ve yetenek paketleri 200 ve 30 bayt |
| Animasyonlar | Animasyon dosyaları `0x1609–0x2847`, kayıt tablosu `0x435` | Retail ile 4.402 aynı ve 269 farklı dosya |
| Giriş tablosu | Select RAM `0x8010206C`, 12 baytlık kayıtlar | Kullanılan 60 video yuvasının kare listesi işaretçisi sıfır |
| Giriş ses bankası | ROM başlık `0x1349758`, kontrol `0x134A1A8`, örnekler `0x134C808` | Taşınmış `N64 PtrTablesV2` ve `N64 WaveTables` başlıkları doğrulandı |

Retail WrestleMania 2000 dosya sınırları `0x11778BE` adresinde başlar. Monday Night Raw tablosu aynı sayıda kimlik taşır ve verisi tablonun başlangıcında biter. ROM’un son 1.584.800 baytı `FF` dolgusudur. Monday Night Raw’da Saturday Night’ın 64 MiB uzantısı veya taşınmış roster başlatıcısı kullanılmaz. Kaynak Select ve maç yükleyicileri her kostümün gerçek model tanımlayıcısını, ağ verisini, dokusunu ve paletini verir. Dört kostüm işaretçisi bazı karakterlerde aynı görünümü tekrarlar.

## Kadro

76 kayıtta 67 dolu karakter, sekiz boş Edit şablonu ve sıfır kimlikli bir dummy bulunuyor. Edit için ayrılmış 51–58 numaralı yuvalarda özel adı, kostümü ve hareket paketi olan sekiz karakter var. Bunlar aktarılıyor. 59–66 numaralı yuvaların hareket ve yetenek paketleri boş.

Roller dolu roster ve refakat ilişkileri üzerinden belirlendi. Ted DiBiase, Mr. Fuji, Harvey Wippleman ve Paul Bearer menajer, Luna Vachon refakatçi olarak işaretlendi. Kalan 62 kayıt güreşçidir. Kaynak kaydında bağımsız lakap alanı belirlenemedi. Tam ad ve kısa ad ROM’un WM biçimindeki ad işaretlerinden çözülür.
