# Hulkamania 64 - Beta 2 Release: seçmeli güreşçi ve arena kataloğu

Bu sürüm, mevcut **Ultimate No Mercy Importer.exe** programına Hulkamania 64 - Beta 2 Release kaynağını ekler. Importer
ROM'u tanır, gerçek ROM verilerinden güreşçi ve arena kataloğunu çıkarır. İçerikleri tek tek seçip inceleyebilir ve
aktarım öncesi özeti görebilirsiniz.

**Güncel durum (2026-12-22):** Hulkamania **güreşçileri seçilerek oyuna aktarılabilir**. 82 adlandırılmış güreşçinin
79'u gerçek kaynak modeli, kostümleri, portreleri ve hareket setiyle dönüştürülür. Bunlar "Kısmi başarı" olarak
listelenir, çünkü bazı hareket yuvalarının stok karşılığı yok ve giriş müziği henüz dönüştürülmüyor. 3 güreşçi
(Road Warrior Animal, Brian Blair, Sherri) "Desteklenmiyor" olarak kalır. **Arenalar hâlâ yalnız kataloglanır**, oyuna
kurulmaz. Oyun içi test henüz yapılmadı. Ayrıntılar aşağıda ve
[ROM analizinde](../importer-research/hulkamania-beta2/ROM_ANALYSIS.md).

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
* `ri_cli.exe hulkamania-pilot <roms> <importer_data> <slot> <yeni-klasör>`: tek bir güreşçiyi, importer'ın kullandığı
  aynı yazıcıyla yeni bir test klasörüne dönüştürür; oyuna kurmaz. No Mercy Rev 1 ROM'u ve `loadmaps` gerekir.

Kimlik verilmeyen toplu `roster-import` çalıştırmaları Hulkamania'yı atlar. Bu kaynak yalnız açık seçimle işlenir.

## Bilinen sorunlar

* Aktarılan Hulkamania güreşçileri oyunda henüz test edilmedi (seçim ekranı, görünüm, maç, Edit Mode).
* Giriş müziği dönüştürülmüyor; 3 güreşçi aktarılamıyor (yukarıdaki tablo).
* Arena kurulumu mümkün değil. Arena önizlemesi üretilmez ("Önizleme yok").
* Kaynak hareketlerin bir kısmı maçta çalışsa da Edit Mode hareket listesinde stok taşıyıcı hareket olarak görünebilir
  (önceki kaynaklarla aynı sınırlama).
* Tamamlanmış bir aktarımı arayüzden geri alma özelliği yok. Gerekirse ilgili `hulkamania64_beta2_*` klasörünü elle
  silebilirsiniz; importer başka klasöre dokunmaz.
