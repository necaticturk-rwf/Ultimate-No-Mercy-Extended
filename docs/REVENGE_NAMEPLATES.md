# Revenge giriş ve VS grafiklerini kurma

**Windows x64 · Ultimate No Mercy 0.87.0 taşınabilir sürüm · Ön sürüm 0.2.1**

Arena seçimi, güreşçi girişinde kullanılan çerçeveyi belirler. Aynı güreşçi Nitro’da turuncu bantla, Halloween Havoc’ta hareketli logoyla görünür. Adı, eşlik eden metni ve giriş süresini No Mercy verir. Revenge’in altı gösterisinden alınan özgün dokular ve paletler kullanılır. Hareketler kısmen uyarlanmıştır.

Altı Revenge arenanın teke tek maç öncesi ekranı arena profiline göre düzenlenir. Mevcut Revenge dokuları No Mercy’nin VS ekranına uyarlanmıştır. İsimler, maç başlığı, VS işareti, modeller ve arka plan oyundan gelir. Profil yoksa veya kartın yapısı tanınmazsa oyun özgün ön planı çizer.

## v0.2.0 kuruluysa

1. Oyunu kapatın. Önce klasörün yedeğini alın. **Ultimate-No-Mercy-Revenge-Broadcast-Graphics-Hotfix-v0.2.1-Windows-x64.zip** arşivini eski importer ve oyun klasörlerinin dışında yeni bir klasöre çıkarın.
2. Yeni **Ultimate No Mercy Importer.exe** içinde **İsimlikler** sekmesini açın. **Ultimate No Mercy.exe** bulunan oyun klasörünü seçin. **v0.2.1’e yükselt** düğmesini kullanın ve onaylayın. ROM seçmeyin. **Altısını da kur** ilk kurulum içindir.
3. **Sürüm / rapor** ile son işlemde yalnızca `mods/unm_plates.dll` ve `mods/unm_plates.nrm` olduğunu doğrulayın. Önceki çift `.unm-nameplate-history/<işlem>/old/mods` içinde saklanır. Mevcut atamalar, yerel dokular, 189 güreşçi, yedi ECW arenası, kayıtlar, medya ve kontroller yeniden aktarılmaz.
4. Oyun kapalıyken geri dönmek için **v0.2.1 importer** içinden **Son işlemi geri al** düğmesini kullanın. Güncellemeden sonra atama yaptıysanız önce o işlemler geri alınır. **Sürüm / rapor** ile sıradaki kaydı kontrol edin. Güncellemeyi bir kere geri almak güncelleme öncesindeki DLL ve NRM çiftini geri yükler. Daha fazla geri alma eski işlemleri de kaldırır.
5. Kesinti olduysa oyunu açmadan aynı v0.2.1 paketiyle yarım işlemi geri alın. Kurulum veya yedek özeti farklıysa, geçmiş eksikse veya oyun açıksa güncelleme engellenir. Dosyaları elle silmeyin veya iki sürümün dosyalarını karıştırmayın. Kendi düzenlemelerinizi ayrı yerde saklayıp kurulumla eşleşen yedeğinizi kullanın.

## Windows’ta VS grafikleri görünmüyorsa

1. Importer’da **İsimlikler → Sürüm / rapor** ile oyun klasöründeki DLL ve NRM çiftini denetle. Yükseltmeden sonra ikisi de v0.2.1 ile eşleşmeli. Bu ekran diskteki dosyaları doğrular.
2. Oyun kapalıyken EXE’nin yanına boş `unm-vs-diagnostics` klasörü oluştur. Oyunu yeniden başlat, Monday Nitro’da teke tek The Rock ve Triple H seç ve VS ekranını gör. Entranceler çalışsa bile VS ekranını ayrıca kontrol et.
3. Oyunu kapat. Klasördeki en yeni `vs-*.log` dosyasını ve VS ekran görüntüsünü paylaş. `runtime=0.2.1` satırı yeni hook’un çalıştığını, `result` ilk reddedilen aşamayı gösterir. `applied=1` listeye çizim eklendiğini gösterir. Son görüntü için ekran karesi gerekir. Yeni log hiç oluşmazsa **Sürüm / rapor** sonucu ve oyunun mod listesindeki **Arena nameplates** durumu yeterli ilk bilgidir.
4. Tanı kaydını kapatmak için oyun kapalıyken tanı klasörünü yeniden adlandır. Tanı her çalıştırmada en çok 512 satır yazar.

## Windows’ta video sorununu ayırt etme

Kayıt varsayılan olarak kapalıdır. Her denemeden önce oyunu tamamen kapatın. Aşağıdaki klasörleri **Ultimate No Mercy.exe'nin yanında** oluşturun. Mod yapılandırmanızı düzenlemeniz gerekmez.

1. Önce boş bir `unm-plates-trace` klasörü oluşturun. Aynı giriş ve ekran ayarlarıyla Monday Nitro’da Triple H ile Stephanie’yi ve ardından The Rock’ı deneyin. Tam ekran videonun ilk saniyelerini, adın gelişini ve maça geçişi izleyin. İki satır turuncu çerçeve içinde ortalanmalıdır. Hata anında arena, kostüm, video kaynağı ve yaklaşık saniyeyi not edin.
2. Oyunu kapatıp klasörün adını `unm-plates-observe` yapın ve aynı maçı tekrarlayın. İsimlik eklentisi yalnızca gözlem yapar. Özgün WWF isimliği görünür, videolar çalışmaya devam eder. İki klasör varsa gözlem önceliklidir.
3. Her iki modda Bash at the Beach’i de deneyin. Tam ekran giriş klibi ile sahnenin üzerindeki küçük panoyu ayrı değerlendirin. Pano testi için yalnızca bu denemede tam ekran seçeneğini kapatıp arena ekranlarını açık tutabilirsiniz. Sonra önceki ayarı geri alın. Normal kullanımda videoyu kapatmanız gerekmez.
4. Kontrol için Starrcade’de lakaplı Steve Austin’i, Havoc’ta hareket eden figürü, art arda iki maçı ve giriş atlamayı deneyin. İlk bozuk kareyi, yalnızca o iki çalıştırmanın `plates-*.log` dosyasını, Windows sürümünü, ekran kartı ve sürücü sürümünü paylaşmanız yeterli. Oyun klasörünüzü, ROM’u veya videolarınızı göndermeyin.
5. Kapatmak için oyun kapalıyken klasörü `test-bitti` gibi başka bir ada çevirin. Her çalıştırmada en çok 4096 satır kaydedilir. Log yoksa iki modun etkinliğini, klasör konumunu ve yazma erişimini kontrol edin. Tamamen eklentisiz kontrol gerekiyorsa yalnızca oyun kopyasında mod yöneticisinden **Arena nameplates** modunu devre dışı bırakıp yeniden başlatın.

Tanı kaydı oyun içi komutların ve iki video tamponunun sayısal özetlerini içerir. GPU’nun son görüntüsünü kaydetmez. Fiziksel Windows’ta bildirilen yeşil bozulma Wine denemelerinde tekrarlanamadı. Video düzeltmesi doğrulanmış değildir.

## İlk kurulum

1. Oyunu kapatın. Önce oyun klasörünün tamamını başka bir konuma kopyalayın ve ilk denemeyi bu kopyada yapın. Kopyadan oyunu bir kez çalıştırıp **Arcade** modunda Revenge arenalarının seçilebilir olduğunu kontrol edin. Oyunu kapatın.
2. **Ultimate-No-Mercy-Revenge-Broadcast-Graphics-Hotfix-v0.2.1-Windows-x64.zip** arşivinin tamamını oyun ve eski importer klasörlerinden ayrı, yeni bir klasöre çıkarın. ZIP’in içinden çalıştırmayın. DLL ve NRM dosyalarını elle kopyalamayın.
3. **Ultimate No Mercy Importer.exe** dosyasını açın. **İsimlikler** sekmesine geçin. Oyun klasörünü seçerken içinde **Ultimate No Mercy.exe** bulunan kopyayı gösterin.
4. **Revenge ROM’u seç** düğmesiyle kendi özgün **WCW/nWo Revenge USA** ROM’unuzu seçin. Örneğin `WCW-nWo.Revenge.U.z64`. Aynı içeriğin diğer bayt sıraları ve tek ROM içeren ZIP de okunur. Redux desteklenmez. Mevcut kurulumdaki No Mercy USA Rev 1 otomatik doğrulanır.
5. Bir satıra tıklayarak gerçek katmanların yazısız sabit önizlemesini görün. Başlangıçta hiçbir kutu işaretli değildir. **Altısını da kur** ile eksik olanların listesini inceleyip onaylayın. İsterseniz kutuları tek tek işaretleyip **Seçilenleri kur** kullanın. Çakışma görünen satırlar korunur.
6. **Sürüm / rapor** ile işlemin eklediği dosyaları inceleyin. Oyunu açıp girişleri açık tutun. İlk kontrol için aynı güreşçiyi Monday Nitro, Halloween Havoc ve Raw Is War’da deneyin. Geçişler otomatik olmalıdır. Mod yöneticisinde görünüyorsa **Arena nameplates** ve Arcade modu etkin olmalıdır.

Kurulum güreşçi veya arena aktarımı çalıştırmaz. 189 güreşçiyi ve yedi ECW arenasını tekrar aktarmayın. Kurulu WM2000 bağımlılıklarını koruyun. ROM’u klasöre eklemek tek başına isimlik kurmaz.

## Atama, geri dönüş ve güncelleme

- Oyun kapalıyken **İsimlikler** sekmesinde kurulu isimliğin satırını vurgulayın. Alt listeden **hedef arenayı** seçin. **Satırı arenaya ata** ve onay, yalnızca bu arenanın sunumunu değiştirir. Kutular yalnız kurulum içindir.
- Aynı hedef seçiliyken **WWF’ye dön** o arenada özgün No Mercy sunumunu zorlar. Otomatik eşlemeye dönmek için eklediğiniz atamaları **Son işlemi geri al** ile ters sırada kaldırın. Tekrar kurulum atamaları sıfırlamaz.
- **Son işlemi geri al** son isimlik işleminin değişmemiş dosyalarını gizli `.unm-nameplate-history` içinde yedeğe taşır. Yarım kalmış işlem varsa önce onu geri alın. Önceki işlemlere dönmek için tekrarlayın. Oyun EXE’si ve kullanıcı ayarları değiştirilmez. Oyun mod listesini kendi yönetir.
- Değiştirilmiş bir dosya geri almayı engellerse önce kişisel düzenlemenizin ayrı kopyasını alın. İşlem kaydındaki özgün dosyayı kendi yedeğinizden geri yükleyip yeniden deneyin. Geçmiş klasörünü silmeyin.

## Bir sorun olursa

| Belirti | Kontrol |
|---|---|
| Sürüm veya özet hatası | Resmî taşınabilir 0.87.0 x64 sürümünü, ilk çalıştırmayı ve doğru oyun klasörünü doğrulayın. Farklı oyun EXE’sinin üzerine yazmayın. |
| WWF grafiği kalıyor | Atamayı, modun etkinliğini ve kurulu satırın durumunu kontrol edin. Eksik veya bozuk isimlikte bu güvenli davranıştır. |
| Revenge arenası seçilemiyor | Önceden var olan Revenge ek içeriğini kontrol edin. İsimlik işlemi arena açmaz. |
| Logo ekrandan ayrılıyor | SuperBrawl’da çerçeve düşer, ad zıplayarak kalır. Bash at the Beach’te yanlarda iki palmiye vardır. |
| Eski aktarım engeli | Oyunu ve diğer importer pencerelerini kapatın. Yarım kalan işlemi kendi sekmesinden geri alın. |

Windows kontrol listesi ve sınırlar ZIP içindeki `revenge-nameplates/REGRESSION.md` ve `revenge-nameplates/KNOWN_ISSUES.md` dosyalarındadır. Paket ROM, doku, hazır oyun veya yeniden derlenmiş oyun EXE’si içermez.
