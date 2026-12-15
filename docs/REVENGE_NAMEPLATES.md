# Revenge giriş isimliklerini kurma

**Windows x64 · Ultimate No Mercy 0.87.0 taşınabilir sürüm · Ön sürüm 0.1.0**

Arena seçimi, güreşçi girişinde kullanılan çerçeveyi belirler. Aynı güreşçi Nitro’da turuncu bantla, Halloween Havoc’ta hareketli logoyla görünür. Adı, eşlik eden metni ve giriş süresini No Mercy verir. Revenge’in altı gösterisinden alınan özgün dokular ve paletler kullanılır. Hareketler kısmen uyarlanmıştır.

## İlk kurulum

1. Oyunu kapatın. Önce oyun klasörünün tamamını başka bir konuma kopyalayın ve ilk denemeyi bu kopyada yapın. Kopyadan oyunu bir kez çalıştırıp **Arcade** modunda Revenge arenalarının seçilebilir olduğunu kontrol edin. Oyunu kapatın.
2. **Ultimate-No-Mercy-Revenge-Nameplate-Update-Windows-x64.zip** arşivinin tamamını oyun ve eski importer klasörlerinden ayrı, yeni bir klasöre çıkarın. ZIP’in içinden çalıştırmayın. DLL ve NRM dosyalarını elle kopyalamayın.
3. **Ultimate No Mercy Importer.exe** dosyasını açın. **İsimlikler** sekmesine geçin. Oyun klasörünü seçerken içinde **Ultimate No Mercy.exe** bulunan kopyayı gösterin.
4. **Revenge ROM’u seç** düğmesiyle kendi özgün **WCW/nWo Revenge USA** ROM’unuzu seçin. Örneğin `WCW-nWo.Revenge.U.z64`. Aynı içeriğin diğer bayt sıraları ve tek ROM içeren ZIP de okunur. Redux desteklenmez. Mevcut kurulumdaki No Mercy USA Rev 1 otomatik doğrulanır.
5. Bir satıra tıklayarak gerçek katmanların yazısız sabit önizlemesini görün. Başlangıçta hiçbir kutu işaretli değildir. **Altısını da kur** ile eksik olanların listesini inceleyip onaylayın. İsterseniz kutuları tek tek işaretleyip **Seçilenleri kur** kullanın. Çakışma görünen satırlar korunur.
6. **Raporu aç** ile işlemin eklediği dosyaları inceleyin. Oyunu açıp girişleri açık tutun. İlk kontrol için aynı güreşçiyi Monday Nitro, Halloween Havoc ve Raw Is War’da deneyin. Geçişler otomatik olmalıdır. Mod yöneticisinde görünüyorsa **Arena nameplates** ve Arcade modu etkin olmalıdır.

Kurulum güreşçi veya arena aktarımı çalıştırmaz. 189 güreşçiyi ve yedi ECW arenasını tekrar aktarmayın. Kurulu WM2000 bağımlılıklarını koruyun. ROM’u klasöre eklemek tek başına isimlik kurmaz.

## Atama, geri dönüş ve güncelleme

- Oyun kapalıyken **İsimlikler** sekmesinde kurulu isimliğin satırını vurgulayın. Alt listeden **hedef arenayı** seçin. **Satırı arenaya ata** ve onay, yalnızca bu arenanın sunumunu değiştirir. Kutular yalnız kurulum içindir.
- Aynı hedef seçiliyken **WWF’ye dön** o arenada özgün No Mercy sunumunu zorlar. Otomatik eşlemeye dönmek için eklediğiniz atamaları **Son işlemi geri al** ile ters sırada kaldırın. Tekrar kurulum atamaları sıfırlamaz.
- **Son işlemi geri al** son isimlik işleminin değişmemiş dosyalarını gizli `.unm-nameplate-history` içinde yedeğe taşır. Yarım kalmış işlem varsa önce onu geri alın. Önceki işlemlere dönmek için tekrarlayın. Oyun EXE’si ve kullanıcı ayarları değiştirilmez. Oyun mod listesini kendi yönetir.
- Değiştirilmiş bir dosya geri almayı engellerse önce kişisel düzenlemenizin ayrı kopyasını alın. İşlem kaydındaki özgün dosyayı kendi yedeğinizden geri yükleyip yeniden deneyin. Geçmiş klasörünü silmeyin.
- Gelecek sürümlerde farklı bir DLL veya NRM kurulacaksa eski importer ile önce eski isimlik işlemlerini geri alın. İki mod dosyasını birlikte tutun. Yeni arşivi ayrı bir klasöre açın.

## Bir sorun olursa

| Belirti | Kontrol |
|---|---|
| Sürüm veya özet hatası | Resmî taşınabilir 0.87.0 x64 sürümünü, ilk çalıştırmayı ve doğru oyun klasörünü doğrulayın. Farklı oyun EXE’sinin üzerine yazmayın. |
| WWF grafiği kalıyor | Atamayı, modun etkinliğini ve kurulu satırın durumunu kontrol edin. Eksik veya bozuk isimlikte bu güvenli davranıştır. |
| Revenge arenası seçilemiyor | Önceden var olan Revenge ek içeriğini kontrol edin. İsimlik işlemi arena açmaz. |
| Logo ekrandan ayrılıyor | SuperBrawl’da çerçeve düşer, ad zıplayarak kalır. Bash at the Beach’te yanlarda iki palmiye vardır. |
| Eski aktarım engeli | Oyunu ve diğer importer pencerelerini kapatın. Yarım kalan işlemi kendi sekmesinden geri alın. |

Windows kontrol listesi ve sınırlar ZIP içindeki `revenge-nameplates/REGRESSION.md` ve `revenge-nameplates/KNOWN_ISSUES.md` dosyalarındadır. Paket ROM, doku, hazır oyun veya yeniden derlenmiş oyun EXE’si içermez.
