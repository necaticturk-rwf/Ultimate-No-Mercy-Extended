# Monday Night Raw 1.1 aktarımı

Windows x64 için hazırlanan araç, stok Ultimate No Mercy 0.87.0 kurulumuna Monday Night Raw 1.1 ve WCW Saturday Night Remastered USA v1.0 kadrolarını ekler. ZIP’i bir klasöre çıkarın ve `Ultimate No Mercy Importer.exe` dosyasını açın.

1. Yetkili yerel Monday Night Raw 1.1 ve WWF No Mercy (USA) (Rev 1) ROM dosyalarınızı oyunun `roms` klasörüne koyun. Saturday Night kadrosunu da kullanıyorsanız onun ROM’u aynı klasörde durabilir.
2. Oyunu kapatın ve importer’da `Ultimate No Mercy.exe` bulunan klasörü seçin.
3. Kaynak listesinden **Monday Night Raw 1.1**’i seçin. Tek tek güreşçi seçebilir veya **Tümünü seç** ile bu kaynakta henüz kurulu olmayanların tamamını işaretleyebilirsiniz.
4. **İçe aktar** düğmesine basın. **Kısmi başarı**, klasörün kurulduğunu ve bazı kaynak alanlarının stok oyuna aktarılamadığını gösterir. Ayrıntıları **Raporu kaydet** ile saklayabilirsiniz.

Karakterler `wrestlers/Other/Monday Night Raw/` altına yerleşir. Her birinin klasöründeki `conversion.json` model, kostüm, giriş, hareket ve CPU kapsamını gösterir. Katalogdaki diğer sürümler ayrı kalıcı kimliklerle yüklenir. Oyun, **Merge Same Wrestlers** açıksa aynı kişinin sürümlerini bir aile altında gösterebilir.

Aktarım, mevcut karakter klasörlerini ve üzerinde yaptığınız değişiklikleri korur. Seçim yapılandırması değişecekse importer önceki `select_pages.json` dosyasının yedeğini aynı dizinde bırakır. Adlandırılmış `MONDAY NIGHT RAW` grubunun metnini oyun 15 karaktere kısaltır. Kurulum 32 adlandırılmış sayfayı aşarsa stok oyun devamını `MORE` altında gösterebilir. Mevcut `unlisted: hide` ayarı kullanılıyorsa aktarıcı sınırı raporlar.

Maç, klasördeki `moves.json` ve karaktere ait animasyonları kullanır. Stok Edit Mode yalnızca kendi hareket kataloğundaki eşleşme veya taşıyıcı hareketi gösterir. Özgün animasyonları taşımak için Edit Mode üzerinden hareket listesini kopyalayıp kaydetmek yerine karakterin klasörünü ve `moves` dizinini birlikte saklayın. Saturday Night rötuşları aynı araçta önizleme ve ayrı onay üzerinden uygulanır.

`ri_cli.exe roster-scan <oyun-klasörü>` kurulu karakterleri ve tanınan kaynakları JSON olarak listeler. `ri_cli.exe roster-import <oyun-klasörü> <karakter-kimliği>` seçilen karakteri aktarır. Kimlik verilmediğinde CLI tüm tanınan kaynakları işler.

Monday Night Raw 1.1 için beklenen SHA-256, büyük uçlu ROM baytlarında `89bb8a56a66a2d8baff6436d5ad0783f142007a01f67faa1388e0f8bb66d89db` değeridir.
