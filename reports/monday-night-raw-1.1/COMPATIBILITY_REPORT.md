# Stok Ultimate No Mercy 0.87.0 uyumluluğu

Oyun testlerinde stok Windows x64 EXE’si Wine altında kullanıldı. EXE’nin SHA-256 değeri `0f525303ba8b23db7f2afbb52ca5c83534b971a8d585b12994b86dcffb5adf9b` olarak kaldı. Maç gözlemleri oyunun kendi QA telemetrisi ve yükleme günlüklerinden alındı.

| Kontrol | Gözlem |
| --- | --- |
| İki kaynağı birlikte tarama | GUI filtreleri 58 Saturday Night, 67 Monday Night Raw ve tüm kaynaklarda 125 satır gösterdi. Yanlış parmak izli ROM kabul edilmedi. |
| Kurulum ve tekrar | 67 karakterin dört model tanımlayıcısı, dört portresi, hareket bağımlılıkları ve giriş ses dosyaları doğrulandı. İkinci taramada 125/125 kayıt bulundu. Tekrar aktarımda karakter dosyalarının SHA-256 değerleri eşleşti. |
| Mevcut dosyalar | Saturday Night karakter klasörlerinin, örnek kullanıcı override’larının, öykülerin, modların, ayarların ve stok oyun EXE’sinin içerik özetleri aynı kaldı. Seçim yapılandırması yedeklendi. |
| Saturday Night regresyonu | Sid Vicious ve Arn Anderson yeni importer’la ayrı bir kurulumda yeniden üretildi. Her biri için `wrestler.json`, `moves.json`, hareket kütüğü, model tanımlayıcısı, birinci portre ve giriş sesi a43be8a kurulumuyla bayt düzeyinde eşleşti. |
| Sayfa ve geçici kadro yuvaları | Stok günlükleri 67 Monday Night Raw, 58 Saturday Night ve mevcut WrestleMania 2000 kayıtlarını okudu. 181 klasör karakteriyle geçici yuvalar devreye girdi. 36 adlandırılmış sayfanın ilk 32’si paketlendi. Kaydırılan sayfa penceresinde taşan Terry Taylor ve yanındaki üç eski CAW karakteri listelendi. |
| Sayısal kimlik sınırı | 1.785 sentetik klasör içeren testte importer kapasite hatası verdi. Yeni güreşçi koleksiyonu oluşturulmadı. |
| Rakipler | Stok oyun ayrı Monday Night Raw dosyasından 109, Saturday Night dosyasından 37 ve WrestleMania 2000 dosyasından 71 çifti birlikte okudu. |
| Singles, CPU vs CPU | Yokozuna / Brian Pillman, üçüncü ve dördüncü kostüm. Oyun 1.477 aktif maç karesine ulaştı ve iki karakterin klasör hareket listesini yükledi. |
| Tag Team | Bret Hart ve Hulk Hogan / Arn Anderson ve Brian Pillman. Dört katılımcı ve kostüm seçimleri 1.095 aktif kareye kadar izlendi. |
| Triple Threat | Shawn Michaels / Nikolai Volkoff / Brian Pillman, 1.080 aktif kare. Michaels’ın kaynak CPU ikinci tercih yuvası 81 → 81 ve Teardrop Suplex (hedef 7480) maç telemetrisinde görüldü. |
| Survivor | 3’e 3 düzeninde Monday Night Raw ve Saturday Night katılımcılarıyla 1.440 aktif kare. Yedek takım üyesinin hareket listesi de yüklendi. |
| Royal Rumble | Arcade Rumble’da Yokozuna ve Brian Pillman aynı akışa girdi. İlk iki kaynakla birlikte WrestleMania 2000’den katılımcı da yüklendi. 1.276 aktif kare ve yeni girişler gözlendi. |
| Giriş sesi | 67 yerel tema kodlandı. Stok günlükleri Yokozuna’nın klasör temasını istedi ve VADPCM olarak açtı. Headless test duyusal ses kontrolü içermez. |
| Costume Select | Maç QA’sı seçili farklı kostümleri taşıdı ve model/palet bağımlılıkları doğrulandı. Elle menüde gezinmenin tüm adımları için doğrulama tamamlanmadı. |
| Edit Mode | Stok editör Yokozuna’nın kendi modelini ve birinci kostümünü yükledi. Hedef hareket paketi tüm karakterlerde yeniden açıldı. Düzenleme kaydı ve tekrar yükleme doğrulanmadı. |
| Custom Story, kemer ve Fatal Four Way | Dünya kemeri seçeneğiyle hazırlanan test hikâyesi dört kişilik maçı başlattı. Missy Hyatt, Brian Pillman, Nikolai Volkoff ve Steve Austin 215 aktif kareye kadar izlendi. Senaryonun rakipleri sabit kimlikle çözüldü. Sürücü oyuncu tarafında planlanan Shawn Michaels yerine Missy Hyatt’ı seçti. Kemerin el değiştirmesi denenmedi. |
| Battle Royal | Ayrı Battle Royal maç akışı doğrulanmadı. Royal Rumble sonucu yukarıda ayrı verilmiştir. |

İzlenen aktif maç örneklerinde model matrisi, animasyon karesi veya hareket sahibi hata sayacı yükselmedi. Özel hareketlerin 470’i için kaynak bayrağı, taşıyıcı yuva ve stok paket uyumluluğu doğrulandı. Bu sayı, 470 hareketin tamamının CPU tarafından kullanıldığı anlamına gelmez.

## Duruş ve CPU doğrulaması

Kaynak maç yeteneği yordamı `0x80005228` ve Rev 1 yordamı `0x800063BC`, sahadaki duruş bitini ayrı ayrı çözer. Kaynak seçimleri 0–5 sırasıyla motor stili 0, 2, 1, 3, 4 ve 5’i verir. Rev 1’in paketlenebilir seçimleri 0–4 sırasıyla 0, 2, 1, 4 ve 6’yı verir. Kaynak stil 4 bu nedenle hedef seçim 3 olarak kurulur. Undertaker için maç belleğinde stil 4’ün `0x80` biti okundu. 13 kayıtta kaynak stili için paketlenebilir seçenek bulunmadı. Giant Gonzalez için maç belleğinde stok stil 0’ın `0x08` biti okundu. Giriş stilleri 0, 1 ve 2 tüm kaynak örneklerinde hedef paketten aynı değerle okundu.

CPU birinci ve ikinci tercihleri, hareket listesinde karşılığı olan hedef yuvalara bağlandı. Maç belleğinde Bret Hart’ın birinci tercihi 240, Shawn Michaels’ın ikinci tercihi 81 ve Yokozuna’nın ikinci tercihi 128 olarak okundu. CPU’nun etkin tercih değerleri de aynı yuvaları gösterdi. Michaels için Irish whip special kullanılabilirlik biti 4 maç belleğinde açıktı. İki kaynak tercihinin karşılığı güvenle kurulamadı. Bağlantı ayrıntıları [MOVESET_CONVERSION_REPORT.json](MOVESET_CONVERSION_REPORT.json) dosyasındadır.
