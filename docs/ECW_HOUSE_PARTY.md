# ECW House Party Mixtape SK Edition v1.2 aktarımı

Windows x64 için hazırlanan bağımsız importer, stok Ultimate No Mercy 0.87.0 kurulumuna 64 ECW karakteri ekler. Aynı araçta Monday Night Raw 1.1 ve WCW Saturday Night USA v1.0 aktarımı ile mevcut rötuş seçenekleri bulunur.

## Kurulum

1. `Ultimate-No-Mercy-Importer-Windows-x64.zip` dosyasını bir klasöre çıkarın. Ultimate No Mercy’yi kapatın.
2. Yetkili **ECW House Party Mixtape – SK Edition (USA) (v1.2)** ve **WWF No Mercy (USA) (Rev 1)** ROM dosyalarınızı oyun klasörünün `roms` dizinine koyun. Importer N64 bayt sıralarını tanır ve ROM içeriğini doğrular.
3. `Ultimate No Mercy Importer.exe` dosyasını açın. **Klasör seç** ile `Ultimate No Mercy.exe` dosyasının bulunduğu klasörü seçin.
4. Kaynak listesinden **ECW House Party Mixtape - SK Edition v1.2** seçin. Tek tek karakter seçebilir veya **Tümünü seç** ile bu koleksiyonda henüz kurulu olmayanları işaretleyebilirsiniz.
5. **İçe aktar** düğmesine basın. **Raporu kaydet** ile ayrıntılı JSON çıktısını saklayabilirsiniz. **Kısmi başarı**, karakterin kurulduğunu ve bazı kaynak özelliklerinin stok oyuna taşınamadığını gösterir.

Karakterler `wrestlers/Other/ECW House Party/` altında, kaynak kimliklerine bağlı kalıcı ID’lerle oluşturulur. Her karakterin `conversion.json` raporu kostümleri, giriş varlıklarını, hareketleri ve desteklenen CPU tercihlerini gösterir. Stok oyunda **Merge Same Wrestlers** açıksa bir kişinin farklı koleksiyonlardaki sürümleri aynı ailede görünebilir.

## Profiller ve seçim ekranı

**Original ROM Accurate** varsayılandır. Eşdeğer Rev 1 hareketlerini, doğrulanmış yakın yerel karşılıkları ve uygun olduğunda karaktere ait kaynak animasyonlarını kullanır. **Enhanced Wrestler Authenticity** ayrı seçilebilir. Bu sürümde iki ECW profili aynı doğrulanmış hareketleri kullanır. Kurulu ECW karakterlerini yeniden aktarmanız gerekmez. Mevcut SN ve MNR profilleri ve rötuş önizlemeleri kendi kontrollerinden yönetilir. [Birleşik rötuş kılavuzu](COMBINED_POLISH.md)

**Seçim grubu ekle** işaretliyken `ECW HOUSE PARTY` grubu mevcut `select_pages.json` sonuna eklenir ve önceki dosyanın yedeği aynı dizine yazılır. Mevcut sayfaların sırası ve `unlisted` tercihi korunur. Stok EXE her sayfada en fazla dokuz karakter ve en fazla 32 adlandırılmış sayfa kullanır. `unlisted` ayarı izin veriyorsa adlandırılmış gruba sığmayan karakterler `MORE` altında yer alır. `unlisted: hide` taşan karakterleri gizleyebilir. Sayfa düzenine dokunmadan aktarım yapmak için kutunun işaretini kaldırın.

## Stock Edit Mode ve kaynak mekanikleri

Maç sırasında karakter klasöründeki `moves.json` ile kaynak animasyonları kullanılır. Rev 1’in Edit Mode kataloğu bazı hareketlerde stok taşıyıcı hareketi veya boş seçim gösterebilir. Her karakter için bu fark `conversion.json` içinde listelenir. Kaynak paketteki bazı iç hareket yuvaları, özel geçişler ve refakatçi alanları stok hedefte aktarılabilir bir karşılığa sahip değildir. ECW kadrosunda giriş videosu ataması bulunmadı.

CLI’de `ri_cli.exe roster-scan <oyun-klasörü>` desteklenen kaynakları ve kurulu kimlikleri listeler. `roster-import <oyun-klasörü> --ecw original --no-pages <karakter-kimliği>` tek bir karakter ekler ve seçim dosyasına dokunmaz. CLI’de karakter kimliği verilmezse tanınan tüm kaynaklar işlenir.
