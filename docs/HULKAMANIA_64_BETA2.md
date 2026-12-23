# Hulkamania 64 - Beta 2 Release: seçmeli güreşçi ve arena kataloğu

Bu sürüm, mevcut **Ultimate No Mercy Importer.exe** programına Hulkamania 64 - Beta 2 Release kaynağını ekler. Importer
ROM'u tanır, gerçek ROM verilerinden güreşçi ve arena kataloğunu çıkarır. İçerikleri tek tek seçip inceleyebilir ve
aktarım öncesi özeti görebilirsiniz.

**Güncel durum (2026-12-23, importer 2.0.1):** 2.0'daki onarım çökmesi düzeltildi; bkz. aşağıdaki 2.0.1 bölümü.
Onarımın oyun içi sonucu henüz sizin testinizi bekliyor.

**Önceki durum (2026-12-22):** Hulkamania **güreşçileri seçilerek oyuna aktarılabilir**. 82 adlandırılmış güreşçinin
79'u gerçek kaynak modeli, kostümleri, portreleri ve hareket setiyle dönüştürülür. Bunlar "Kısmi başarı" olarak
listelenir, çünkü bazı hareket yuvalarının stok karşılığı yok ve giriş müziği henüz dönüştürülmüyor. 3 güreşçi
(Road Warrior Animal, Brian Blair, Sherri) "Desteklenmiyor" olarak kalır. **Arenalar hâlâ yalnız kataloglanır**, oyuna
kurulmaz. Oyun içi test henüz yapılmadı. Ayrıntılar aşağıda ve
[ROM analizinde](../importer-research/hulkamania-beta2/ROM_ANALYSIS.md).

## Onarım çökme düzeltmesi (2.0.1, 2026-12-23)

2.0'daki onarım düğmesi Windows'ta, tarama bittikten sonra importer'ı **sessizce kapatıyordu**. Neden bulundu ve
düzeltildi:

* **Neden.** Tarama gerçekten bitiyordu. Önizleme metni yazılırken pencere, onarım raporunda olmayan bir alanı
  (`profile`) okumaya çalıştı. Oluşan hata pencere kodunda yakalanmadığı için Windows programı mesaj göstermeden
  kapattı. Ayrıntılar: [çökme raporu](../reports/hulkamania64-beta2/REPAIR_CRASH_2_0_1.md).
* **Dosyalarınız değişmedi.** Önizleme oyun klasörüne hiçbir şey yazmaz. Dosyalar yalnız siz **Önizlemeyi uygula**'yı
  onayladıktan sonra yazılır; 2.0 bu noktaya hiç gelmedi. Geçici dönüşüm dosyaları `%TEMP%` altında
  `unm-hulkamania-repair-…` klasörlerinde kalmış olabilir; bunlar oyunla ilgisizdir ve silinebilir.

2.0.1'de neler değişti:

* Önizleme metni eksik veya beklenmedik alanlarda artık hata vermiyor.
* Bir hata olursa importer **kapanmaz**. Türkçe bir mesaj gösterir ve tanı dosyasının yerini söyler.
* Her onarım denemesi bir **tanı dosyası** yazar: `<oyun klasörü>\import-reports\diagnostics\repair-preview-….log`
  (tarama) ve `repair-apply-….log` (uygulama). Program beklenmedik biçimde kapansa bile dosya o ana kadarki adımları
  içerir. Dosyada ROM verisi veya kişisel bilgi bulunmaz.
* Tarama sırasında durum satırında `3/34 · JUNK YARD DOG · … · %35` gibi **ilerleme** görünür.
* Onarım düğmesi tarama sırasında **"Onarım taramasını durdur"** olur. Durdurduğunuzda hiçbir dosya değişmez.
* Önizleme, değişecek her dosyayı ve eski/yeni SHA-256 özetini listeler.
* Bir `wrestler.override.json` veya `hd.bin` dosyası düzeltmenin oyunda görünmesini engelleyebilecekse önizleme sizi
  uyarır. Bu dosyalar değiştirilmez.

### 2.0.1 ile onarım testi (sırayla)

1. Ultimate No Mercy'yi kapatın.
2. Yeni ZIP'i **yeni bir klasöre** açın ve `Ultimate No Mercy Importer.exe`'yi çalıştırın. Pencere başlığında
   "2.0.1" yazmalı.
3. Oyun klasörünüzü seçin ve tarama bitene kadar bekleyin.
4. Güreşçi işaretlemeden **"Hulkamania 64 — Mevcut Güreşçileri Onar / Güncelle"** düğmesine basın ve **Evet** deyin.
   İlk denemede yalnız dört güreşçiyi işaretlemek de mümkündür.
5. Durum satırında ilerlemenin `1/34 … 34/34` diye ilerlediğini izleyin. 34 güreşçi için birkaç dakika sürebilir.
6. Düzenlemeleriniz için soru gelirse **Hayır** deyin (önerilen).
7. Rapor alanında önizleme görünmeli. "Önizleme hazır" yazınca **Önizlemeyi uygula** → **Evet**.
8. "Hulkamania 64 onarımı uygulandı" mesajını görmelisiniz.
9. Oyunu açın ve aşağıdaki oyun içi test listesini deneyin.

Bir sorun olursa:

* `import-reports\diagnostics` klasöründeki en yeni `.log` dosyalarını paylaşın.
* Importer'ın klasöründe `importer-crash.log` oluştuysa onu da paylaşın.
* Görünen hata mesajının ekran görüntüsünü de ekleyin.

## Doğruluk güncellemesi (2.0, 2026-12-22): ten rengi, taunt'lar, mevcut kurulum onarımı

Bu güncelleme oyun içi testinizde bildirdiğiniz sorunları düzeltir.

* **Ten rengi, saç ve yüz.** Asıl neden bulundu. Hack'in açılış kodu bir bayrak (0x8004A050) koyuyor. Kostüm verisinin
  ten, saç ve yüz alanları ancak bu bayrak varken doğru çözülüyor. Importer bu bayrağı koymuyordu. Bu yüzden Junkyard
  Dog, Tony Atlas ve Rocky Johnson açık tenli; Adrian Adonis ise üç kostümde koyu, birinde açık çıkıyordu. Düzeltme
  genel bir düzeltme: hiçbir güreşçiye özel renk ayarı yapılmadı.
  * 79 güreşçinin 316 kostümü denetlendi; 231 kostümün modeli düzeldi.
  * Artık her güreşçinin dört kostümü kaynaktaki tek ten setini kullanıyor.
  * Adonis'in 4. kostümündeki siyah saç kaynakta da öyle; bu fark korunuyor.
* **Taunt'lar.** Eski sürüm çoğu taunt'u "Angle 01" (Kurt Angle'ın diz çökme taunt'u) veya "Austin" taşıyıcısı üzerine
  koyuyordu. Artık her taunt için No Mercy'nin kendi animasyonu kullanılıyor.
  * 679 dolu taunt yuvasından 444'ü birebir aynı animasyonla, 235'i hareketi en yakın animasyonla eşleşti.
  * "Angle 01" kullanımı 272'den 0'a indi.
  * Diğer hareketler, finisher'lar ve yapay zekâ değişmedi.
* **Arenalar.** Hulkamania arenaları bu sürümde de **oyuna eklenmez**. Arena listesinde bu artık açıkça yazıyor.
  Neden ve sonraki adımlar: [arena raporu](../reports/hulkamania64-beta2/ARENA_EXTRACTION_REPORT.md).

### Daha önce aktardığınız güreşçileri onarma

Güreşçileri silip yeniden aktarmanıza gerek yok.

1. Ultimate No Mercy'yi kapatın. Yeni ZIP'teki `Ultimate No Mercy Importer.exe`'yi açın ve oyun klasörünüzü seçin.
2. İsterseniz listeden onarılacak kurulu Hulkamania güreşçilerini işaretleyin. Hiçbirini işaretlemezseniz kurulu
   Hulkamania güreşçilerinin tamamı taranır.
3. **"Hulkamania 64 — Mevcut Güreşçileri Onar / Güncelle"** düğmesine basın. Önce yalnızca bir önizleme hazırlanır;
   bu birkaç dakika sürebilir ve hiçbir dosyaya dokunulmaz.
4. Rapor alanında hangi güreşçide neyin güncelleneceği görünür: model ve paletler, portreler, taunt yuvaları ve Edit
   Mode hareket seti. Sizin değiştirdiğiniz bir alan bulunursa importer size sorar. **Hayır** (önerilen) derseniz
   düzenlemeniz korunur ve yalnız importer'ın eski değerleri güncellenir.
5. **Önizlemeyi uygula** ile onaylayın. Önce yedek alınır, sonra dosyalar yazılır ve tekrar okunarak doğrulanır.
   Sorun çıkarsa değişiklik otomatik geri alınır.
6. Geri dönmek isterseniz **Son rötuşu geri al** son onarımı yedekten geri yükler.

Onarımın **dokunmadığı** şeyler:

* güreşçi adları, istatistikleri ve yetenekleri; yapay zekâ ayarları;
* `wrestler.override.json` dosyaları;
* giriş müzikleri (`theme.mp3` vb.) ve Titantron videoları;
* save dosyaları, Story Mode, ayarlar ve kontroller;
* `select_pages.json`;
* diğer kaynakların güreşçileri ve orijinal kadro / CAW yerleri.

Onarımı ikinci kez çalıştırmak bir şey değiştirmez. Bu sürümle yeni aktarılan güreşçiler onarım gerektirmez.

### Oyun içi test listesi

1. Junkyard Dog, Tony Atlas, Rocky Johnson: dört kostümde de yüz, boyun, gövde, kollar, eller ve bacaklar koyu tenli mi?
   Saçları ve kostümleri doğru mu?
2. Adrian Adonis: kostüm 1–3'te sarışın ve açık tenli, kostüm 4'te siyah saçlı ve açık tenli mi?
3. 3–4 farklı Hulkamania güreşçisiyle maç yapın ve taunt düğmelerini deneyin. Kurt Angle'ın diz çökme taunt'u hâlâ
   çok sayıda güreşçide görünüyor mu?
4. Edit Mode'da onarılan bir güreşçinin hareket listesi açılıyor mu, kaydedilebiliyor mu?
5. Seçim ekranında bütün güreşçiler (önceki kaynaklar ve Hulkamania, MORE sayfaları dahil) erişilebilir mi?
6. Önceden düzenlediğiniz bir güreşçinin değişiklikleri ve özel müzik/videoları duruyor mu?
7. Saturday Night, Monday Night Raw ve ECW güreşçileri, Story Mode ve save'ler eskisi gibi mi?

Sonuçları ve mümkünse oyun klasöründeki logdaki `[moves]` satırlarını paylaşın.

## Desteklenen ROM

| Alan | Değer |
| --- | --- |
| Dosya | `Hulkamania.64.-.Beta.2.Release.z64` (adı farklı olabilir) |
| Boyut | 67.108.864 bayt (64 MiB) |
| İç ad | `HULKAMANIA 64 BETA 2` |
| Temel oyun | WWF WrestleMania 2000 (USA) |
| SHA-1 | `2cf6cebe8cd9acbccda811e02cfbe4944ae9ead2` |
| SHA-256 | `5b6eeb41579640f02ed43c0d6445a5a6049ee96b6631737a76e659d9f16bf720` |

`.z64`, `.v64` ve `.n64` bayt sıraları tanınır. Başka bir Hulkamania sürümü (ör. Beta 1) veya değiştirilmiş bir dosya
desteklenmiş sayılmaz. Importer bu durumda "doğrulanmış Beta 2 Release parmak izi gerekiyor" mesajını gösterir.

## Kullanım

1. `Ultimate-No-Mercy-Importer-Hulkamania64-Beta2-Windows-x64.zip` dosyasını bir klasöre çıkarın. Kurulum veya
   geliştirme aracı gerekmez.
2. Ultimate No Mercy'yi kapatın.
3. `Ultimate No Mercy Importer.exe` dosyasını çift tıklayın. **Klasör seç** ile mevcut UltimateNoMercy-0.87.0
   klasörünüzü seçin. Oyunu yeniden kurmanız veya önceki 189 güreşçiyi yeniden aktarmanız gerekmez.
4. Hulkamania ROM'u oyunun `roms` klasöründeyse kendiliğinden bulunur. Başka bir yerdeyse **Kaynak ROM seç…** ile
   dosyayı seçin. ROM'un `roms` klasörüne konması hiçbir otomatik aktarım başlatmaz.
5. Kaynak listesinden **Hulkamania 64 - Beta 2 Release** seçin.
6. **Güreşçiler** ve **Arenalar** sekmelerinde içerikleri inceleyin. Arama kutusu ve görünüm filtresi kullanılabilir
   (Tümünü göster, Kurulu olanları gizle, Yalnız kurulu olanlar, Yalnız uyumlu, Kısmi uyumluluk, Desteklenmeyen).
   Seçimler sekme değiştirince korunur ve başlangıçta boştur.
7. **İçe aktar** önce bir inceleme özeti gösterir. Bu özet seçilen güreşçileri ve arenaları, yeni ve önceden kurulu
   içeriği, olası çakışmaları, desteklenmeyen bileşenleri ve tahmini disk kullanımını içerir. Onay vermeden hiçbir
   işlem yapılmaz. Onaydan sonra yalnız seçtiğiniz güreşçiler
   `wrestlers/Other/Hulkamania 64/hulkamania64_beta2_<kimlik>/` klasörlerine kurulur. Arena seçimleri yalnız rapora
   yazılır. "Seçim grubu ekle" işaretliyse `select_pages.json` dosyasının sonuna "HULKAMANIA 64" sayfası eklenir (önce yedek alınır);
   mevcut sayfalarınız silinmez ve sıraları değişmez.
8. Raporlar oyun klasöründe `import-reports/import-<tarih>.json` ve `.txt` olarak saklanır. **Raporu aç** son raporu
   açar.

## Katalog içeriği (gerçek ROM'dan)

* **217 roster kaydı.** 76'sı WrestleMania 2000 tablosundan, 141'i Hulkamania'nın genişletilmiş tablosundan gelir.
* **82 adlandırılmış güreşçi listelenir:**
  * 55 temel güreşçi,
  * 2 menajer (Jimmy Hart, Bobby Heenan),
  * 1 kadın karakter (Sherri),
  * 24 genişletilmiş kadro güreşçisi (Owen Hart, Dusty Rhodes, Bam Bam Bigelow, Harley Race ve diğerleri).
* **Listelenmeyen kayıtlar:**
  * 16 "ORIGINAL" düzenleme yeri,
  * 2 boş/dummy kayıt,
  * 84 genişletilmiş yer tutucu,
  * adı yalnız çalışma anında oluşan 33 kayıt.
* **16 arena.** SNME, Prime Time, Royal Rumble, King of the Ring, Survivor Series, WrestleMania, SummerSlam, SUPERSTARS,
  Manhattan Center, WRESTLEMANIA IX, In Your House, SummerSlam 92, Monday Night RAW, WRESTLEFEST, WRESTLEMANIA III,
  WRESTLEMANIA VI.
* **Kalıcı kimlikler.** Güreşçi kimliği `hulkamania64_beta2_<kaynak kimliği>`, arena kimliği
  `hulkamania64_beta2_arena_<slot>` biçimindedir. Kimlik görünen isimden üretilmez. Aynı isimli başka koleksiyon
  güreşçileri (ör. Saturday Night Hulk Hogan) "Varyant" sütununda gösterilir ve korunur.

## Doğrulanmış ve bekleyen durumlar

| Bileşen | Durum |
| --- | --- |
| ROM tanıma ve parmak izi | Kaynakta doğrulandı; Windows'ta kullanıcı testi yapıldı (katalog) |
| Güreşçi ve arena kataloğu | Kaynakta doğrulandı |
| Model, yüz, doku, kostümler, portreler | Uygulandı: 79/82 güreşçi bulut test klasöründe dönüştürüldü; oyun içi test bekliyor |
| Hareket seti dönüşümü | Uygulandı: 79 güreşçide 14.993 dolu kaynak yuvasının 14.293'ü (≈ %95,3) dönüştürüldü |
| Giriş müziği | Henüz dönüştürülmüyor (stok müzik kullanılır); raporda "failed" olarak yazılır |
| Giriş videosu | Kaynakta kare listesi yok (50) veya video yok (29) |
| Road Warrior Animal, Brian Blair | Engelli: hack'in giriş müziği yaması maç yükleyicisinde RAM dışına okuyor |
| Sherri | Engelli: duruş 6 eşlemesi doğrulanmadı |
| Arena geometri, doku, çarpışma, kamera | Engelli (Desteklenmeyen arena) |
| Oyun içi test | Yapılmadı |

## Komut satırı (isteğe bağlı, geliştiriciler için)

* `ri_cli.exe hulkamania-scan <rom>`: ROM profili, tüm roster ve arena kataloğunu JSON olarak yazar.
* `ri_cli.exe roster-scan <oyun-klasörü>`: desteklenen kaynakları, güreşçileri ve arenaları listeler.
* `ri_cli.exe roster-import <oyun-klasörü> --rom <dosya> --arena <kimlik> <güreşçi-kimliği>`: seçmeli aktarım.
  Güreşçiler kurulur, arenalar yalnız rapora yazılır.
* `ri_cli.exe hulkamania-repair-preview <oyun-klasörü> [--overwrite] [--rom <dosya>] [kimlik...]` ve
  `hulkamania-repair-apply <oyun-klasörü> <önizleme-kimliği> ...`: arayüzdeki onarımın komut satırı karşılığı.
* `ri_cli.exe hulkamania-pilot <roms> <importer_data> <slot> <yeni-klasör> [--legacy]`: tek bir güreşçiyi, importer'ın kullandığı
  aynı yazıcıyla yeni bir test klasörüne dönüştürür; oyuna kurmaz. No Mercy Rev 1 ROM'u ve `loadmaps` gerekir.

Kimlik verilmeyen toplu `roster-import` çalıştırmaları Hulkamania'yı atlar. Bu kaynak yalnız açık seçimle işlenir.

## Bilinen sorunlar

* Aktarılan Hulkamania güreşçileri oyunda henüz test edilmedi (seçim ekranı, görünüm, maç, Edit Mode).
* Giriş müziği dönüştürülmüyor; 3 güreşçi aktarılamıyor (yukarıdaki tablo).
* Arena kurulumu mümkün değil. Arena önizlemesi üretilmez ("Önizleme yok").
* Kaynak hareketlerin bir kısmı maçta çalışsa da Edit Mode hareket listesinde stok taşıyıcı hareket olarak görünebilir
  (önceki kaynaklarla aynı sınırlama).
* Tamamlanmış bir aktarımı arayüzden geri alma özelliği yok. Gerekirse ilgili `hulkamania64_beta2_*` klasörünü elle
  silebilirsiniz; importer başka klasöre dokunmaz. (Onarım ise "Son rötuşu geri al" ile geri alınabilir.)
* Onarım, eski taunt animasyon dosyalarını (`moves/` klasörü) silmez. Artık kullanılmıyorlar ve zararsızlar.
* Kadro 32 adlandırılmış sayfayı aşarsa fazla gruplar MORE sayfalarına geçer. `select_pages.json` içinde
  `"unlisted": "hide"` ayarlıysa bunlar gizlenebilir (importer bu durumda uyarır).
