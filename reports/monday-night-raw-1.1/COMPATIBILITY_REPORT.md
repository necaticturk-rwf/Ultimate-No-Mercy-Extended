# Stok Ultimate No Mercy 0.87.0 uyumluluğu

Oyun testlerinde stok Windows x64 EXE’si Wine altında kullanıldı. EXE’nin SHA-256 değeri `0f525303ba8b23db7f2afbb52ca5c83534b971a8d585b12994b86dcffb5adf9b` olarak kaldı. Maç gözlemleri oyunun kendi QA telemetrisi ve yükleme günlüklerinden alındı.

| Kontrol | Gözlem |
| --- | --- |
| İki kaynağı birlikte tarama | GUI filtreleri 58 Saturday Night, 67 Monday Night Raw ve tüm kaynaklarda 125 satır gösterdi. Yanlış parmak izli ROM kabul edilmedi. |
| Kurulum ve tekrar | 67 karakterin dört model tanımlayıcısı, dört portresi, hareket bağımlılıkları ve giriş ses dosyaları doğrulandı. İkinci taramada 125/125 kayıt bulundu. Tekrar aktarımda karakter dosyalarının SHA-256 değerleri eşleşti. |
| Mevcut dosyalar | Saturday Night karakter klasörlerinin, örnek kullanıcı override’larının, öykülerin, modların, ayarların ve stok oyun EXE’sinin içerik özetleri aynı kaldı. Seçim yapılandırması yedeklendi. |
| Sayfa ve geçici kadro yuvaları | Stok günlükleri 67 Monday Night Raw, 58 Saturday Night ve mevcut WrestleMania 2000 kayıtlarını okudu. 181 klasör karakteriyle geçici yuvalar devreye girdi. 36 adlandırılmış sayfanın ilk 32’si paketlendi. Oyunun kaydırılan sayfa penceresi ve `MORE` akışı etkinleşti. |
| Singles, CPU vs CPU | Yokozuna / Brian Pillman, üçüncü ve dördüncü kostüm. Oyun 1.477 aktif maç karesine ulaştı ve iki karakterin klasör hareket listesini yükledi. |
| Tag Team | Bret Hart ve Hulk Hogan / Arn Anderson ve Brian Pillman. Dört katılımcı ve kostüm seçimleri 1.095 aktif kareye kadar izlendi. |
| Triple Threat | Shawn Michaels / Nikolai Volkoff / Brian Pillman, 1.080 aktif kare. Michaels’ın kaynak CPU ikinci tercih yuvası 81 → 81 ve Teardrop Suplex (hedef 7480) maç telemetrisinde görüldü. |
| Survivor | 3’e 3 düzeninde Monday Night Raw ve Saturday Night katılımcılarıyla 1.440 aktif kare. Yedek takım üyesinin hareket listesi de yüklendi. |
| Royal Rumble | Arcade Rumble’da Yokozuna ve Brian Pillman aynı akışa girdi. İlk iki kaynakla birlikte WrestleMania 2000’den katılımcı da yüklendi. 1.276 aktif kare ve yeni girişler gözlendi. |
| Giriş sesi | 67 yerel tema kodlandı. Stok günlükleri Yokozuna’nın klasör temasını istedi ve VADPCM olarak açtı. Headless test duyusal ses kontrolü içermez. |
| Costume Select | Maç QA’sı seçili farklı kostümleri taşıdı ve model/palet bağımlılıkları doğrulandı. Elle menüde gezinmenin tüm adımları için doğrulama tamamlanmadı. |
| Edit Mode | Hedef paketi karakter başına yeniden açılıp yuvaları doğrulandı. Stok editörde kaydetme ve yeniden yükleme tamamlanmadı. |
| Custom Story, kemer ve Fatal Four Way | Kaynaklar arası sabit kimlik kullanan dörtlü kemer senaryosu stok oyun tarafından derlendi. Bu denemede maçın başladığı henüz doğrulanmadı. |
| Battle Royal | Ayrı Battle Royal maç akışı doğrulanmadı. Royal Rumble sonucu yukarıda ayrı verilmiştir. |

İzlenen aktif maç örneklerinde model matrisi, animasyon karesi veya hareket sahibi hata sayacı yükselmedi. Özel hareketlerin 470’i için kaynak bayrağı, taşıyıcı yuva ve stok paket uyumluluğu doğrulandı. Bu sayı, 470 hareketin tamamının CPU tarafından kullanıldığı anlamına gelmez.

## Duruş ve CPU doğrulaması

Kaynak maç yeteneği yordamı `0x80005228` ve Rev 1 yordamı `0x800063BC`, sahadaki duruş bitini ayrı ayrı çözer. Kaynak seçimleri 0–5 sırasıyla motor stili 0, 2, 1, 3, 4 ve 5’i verir. Rev 1’in paketlenebilir seçimleri 0–4 sırasıyla 0, 2, 1, 4 ve 6’yı verir. Kaynak stil 4 bu nedenle hedef seçim 3 olarak kurulur. 13 kayıtta kaynak stili için paketlenebilir seçenek bulunmadı. Giriş stilleri 0, 1 ve 2 tüm kaynak örneklerinde hedef paketten aynı değerle okundu.

CPU birinci ve ikinci tercihleri, hareket listesinde karşılığı olan hedef yuvalara bağlandı. İki kaynak tercihinin karşılığı güvenle kurulamadı. Bağlantı ayrıntıları [MOVESET_CONVERSION_REPORT.json](MOVESET_CONVERSION_REPORT.json) dosyasındadır.
