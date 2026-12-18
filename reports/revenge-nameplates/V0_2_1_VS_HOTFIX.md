# v0.2.1 · Görünmeyen VS ön planı

v0.2.0, fiziksel Windows kabul testinde başarısız oldu. Giriş isimlikleri çalışırken maç öncesi ön plan özgün kaldı. Kullanıcı kurulumundan yükleme kaydı veya VS tanısı bulunmadığı için gerçek makinedeki ilk reddin nedeni henüz belirlenmedi.

## İncelenen kurulum ve yükleme yolu

Yayımlanan v0.2.0 arşivindeki iki mod dosyasının özetleri, importer’ın doğruladığı özetlerle eşleşiyor. NRM kimliği `unm_plates`, sürüm 0.2.0. Yükleyici manifestin bulunduğu dizindeki DLL’yi tam yoluyla açar. Mod yöneticisi etkinliği ve sıralamayı kimliğe göre saklar. Modlar aynı süreç içinde yüklenmiş kalabilir. Yükseltici hedef oyunun kapalı olmasını denetler, DLL ve NRM’yi aynı işlemde yedekler ve her iki dosyanın özetini doğrular.

Sürüm / rapor düğmesi diskteki çifti yayımlanan özetlerle karşılaştırır. Çalışan sürüm için ayrıca opt-in logdaki `runtime=0.2.1` ve `hook=queue_frame_draw_passes` satırları gerekir. Farklı oyun kopyasının başlatılması ya da aynı kimlikle başka mod kopyasının bulunması fiziksel kurulumda henüz dışlanmadı. v0.2.1 NRM, aynı sürüme ait `plate_frame_021` sembolünü ister. Bu, yanlış sürüm DLL ile çizim çağrısına girilmesini engeller.

## İncelenen VS uyumluluğu

`arena_choose` Arcade arena kimliğini ve arena yerel VS tablosunu birlikte günceller. Kopya venue baytı bu bilgiyle uyuşmazsa v0.2.0, VS komut listesine bakmadan geri döner. v0.2.1, `arena_current` gibi asıl menü venue baytını (`0x800A10F1`) okur. Arcade seçimi için asıl venue değeri yine 7 olmalıdır. Giriş kopyasını (`0x800BD5A0`) tanıda ayrı gösterir. Geçerli ön plan komutları ve görüntü sınırları için önceki kontroller devam eder. Giriş ve Titantron çizim yolları aynı kalır.

Tanı, VS ekran numarasını, modu, maç türünü, değerlendirilebildiğinde arena ve satırı, imza aşamasını, profili ve sonucu kaydeder. `applied=1` listede çizim değişikliği olduğunu bildirir. Piksel çıktısını ekran görüntüsüyle karşılaştırın. Sonuç `no_profile` ise atanmış bir Revenge profili yoktur veya WWF sunumu seçilmiştir. `row_*`, `list_*`, `storage_bounds` ve `signature` daha erken retleri ayırt eder. Normal oyun sırasında boş tanı klasörü oluşturulmadıkça log üretilmez. [Windows tanı adımları](../../docs/REVENGE_NAMEPLATES.md).

## Odaklı yerel test

Aynı Nitro seçimiyle VS hook’una girişte yalnızca kopya venue baytı 0 yapıldı. İşlev dönüşünde değer geri yüklendi. Arcadenin gerçek menü venue değeri 7, arena kimliği 10 olarak kaldı. The Rock ve Triple H ile v0.2.0 öncesi karede özgün metal çerçeve, v0.2.1 sonrasında turuncu Nitro çerçevesi görüldü. Tanıda `venue=7 venue_copy=0`, `signature=matched`, `profile=revenge_nitro` ve `applied=1` kaydedildi. Bu, yeniden üretilebilir bir uyumluluk hatasıdır. Fiziksel Windows’taki ilk ret için yeni kayıt gerekir.

Yayımlanmış v0.2.0’dan v0.2.1’e geçiş, atamanın korunması, değiştirilmiş dosyanın reddi, işlem kesintisinden kurtarma ve v0.2.0’a geri alma yerel regresyonda geçti.

Nitro’da ayrıca ekran kimliği 42 olduktan sonra 25 numaralı VS satırının altı kare daha çizildiği yakalandı. İlk v0.2.1 paketinde bu sırada özgün çerçeve yeniden görünüyordu. Son pakette yalnızca 25’ten başlayan, giriş adımı sıfır olan 42 geçişinde aynı doğrulamalar uygulanır. Yeni kare ve tanı, iki modeli ve Nitro ön planını gösterdi. Tanıda 25 ve 42 için `applied=1`, satır kapanınca `row_inactive` görüldü. Giriş başladıktan sonra VS kodu devreden çıkar.

İlk v0.2.1 paketi geri dönüş ve doğrulama için saklanır. Son importer bu paketi tanır ve işlem geçmişiyle yükseltebilir. Son tanı kaydı `revision=transition` içerir.

## Altı arenada görünür kareler

The Rock ve Triple H ile resmî 0.87.0 Windows EXE’si, özel Wine kopyasında çalıştırıldı. Aşağıdaki zamanlar gerçek görüntü kayıtlarından alınmıştır. Tablodaki ilk v0.2.1 adayları asıl venue düzeltmesini, son adaylar ayrıca 25 → 42 geçiş düzeltmesini içerir. Grafik katmanları iki adayda aynıdır.

| Arena | Kayıt | Gözlem |
|---|---|---|
| Nitro | Son aday 77,1 sn | İki model, iki ad, maç başlığı, VS ve turuncu ön plan. v0.2.0 karşılaştırmasında 85,5 sn’de özgün metal çerçeve |
| Halloween Havoc | Venue adayı tekrar 61,5 sn | Figürler ve kırmızı ön plan |
| Bash at the Beach | Venue adayı 83,6 sn | Aynalı palmiyeler ve yeşil vurgu |
| Souled Out | Son aday 90,3 sn | İki rozet, altın vurgu ve iki ad |
| SuperBrawl | Venue adayı 96,0 sn | İki SuperBrawl amblemi |
| Starrcade | Venue adayı 89,3 sn | İki logo ve mavi vurgu |
| RAW IS WAR | Venue adayı 81,7 sn | Özgün WWF ön planı, iki model ve iki ad |

Her arenada VS ve giriş adımları kaydedildi. Nitro’da v0.2.0 ve son adayın ilk yerel giriş videosundan iki örnek kare, 96 × 72 RGB karşılaştırmasında üstteki oyuncu uyarısı çıkarıldıktan sonra eşleşti. Bu, tüm Titantron ve donanım yollarının kapsamlı regresyon testi değildir. Havoc ve Souled Out’un birer ilk denemesinde Wine görüntü kaydı erken durdu ve otomatik kapanış zaman aşımına uğradı. Görsel sonuçlar sonraki karelerden alındı.

Yerel grafik arayüz testinde Sürüm / rapor sırasıyla v0.2.0, v0.2.1 ve geri almadan sonra v0.2.0 gösterdi. İki mod dosyası ve 12 profil dosyası özetleri geri dönüşte eşleşti. İlk yayımlanan v0.2.1 paketinden son adaya geçiş ve işlem zinciri üzerinden v0.2.0’a geri dönüş ayrıca doğrulandı.

## Doğrulanmış Windows x64 paketi

[Son Windows x64 Actions koşusu](https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/actions/runs/50299567920) başarılı. Derleme commit’i `a95797e04907cb9a618b8b22ab8c9d314194eeb0`. [Son v0.2.1 ön sürümü](https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/releases/tag/revenge-broadcast-graphics-v0.2.1-a95797e04907).

Yayımlanan ZIP’in 26 dosyası, x64 yürütülebilirleri, gömülü DLL/NRM özetleri ve sürüme özgü hook kaydı doğrulandı. ZIP SHA-256 `92f6df8f48e88cbdb6b12ca00cde5d74309c33b278f985fd54fa9e858ef39f85`. İndirilen grafik arayüzde v0.2.0 → v0.2.1 → v0.2.0 sürüm göstergeleri ve geri alımdan sonra 14 dosya özeti eşleşti. Test görüntüleri ve ROM verileri yayımlanmadı.
