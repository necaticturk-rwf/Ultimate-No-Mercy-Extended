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
