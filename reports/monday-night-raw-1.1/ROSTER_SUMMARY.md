# Monday Night Raw 1.1 kadro özeti

Stok Ultimate No Mercy 0.87.0 test kurulumunda **67/67 karakter** oluşturuldu ve disk yeniden taramasında bulundu. Mevcut 58 Saturday Night kaydı korundu. Her karakterin en az bir eşleştirilemeyen kaynak yuvası olduğundan aktarım durumu **kısmi başarı**. Maç modeli, kostümler, portreler ve giriş müziği her karakter için üretildi.

| Sonuç | Sayı |
| --- | ---: |
| Kaynak roster kayıtları | 76 |
| Aktarılan güreşçi / menajer / refakatçi | 62 / 4 / 1 |
| Aktarılan eski CAW yuvası | 8 |
| Üretilen kostüm tanımlayıcıları / portreler | 268 / 268 |
| Giriş müziği ataması / farklı dönüştürülmüş ses | 67 / 43 |
| Kaynak ana hareket yuvası | 9.401 |
| Maçta temsil edilen ana yuva | 8.864 (%94,29) |
| Birebir ana animasyon / kaynak ana animasyonu / uyumlu motor hareketi | 5.051 / 3.782 / 31 |
| Maçta temsil edilen, Edit Mode paketinde doğrudan tutulamayan ana yuva | 84 |
| Temsil edilen türev | 3.384 |
| Eşleşmeyen ana yuva / ek türev | 537 / 484 |
| Aktarılan `special` bayraklı ana yuva | 470 / 473 (%99,37) |
| CPU birinci tercih | 12 / 12 |
| CPU ikinci tercih | 57 / 59 |
| Çözülen rakip referansı / yazılan tekil rakip çifti | 147 / 109 |
| Refakatçi referansı | 14, dönüşüm raporunda |

Ana hareket oranı dolu kaynak yuvalarını kullanır. Türevler ayrı sayılır. `Special` toplamı kaynak hareket yuvasındaki bayrağı ölçer. Bir karakterin finisher’ını CPU’nun kullanması ayrı maç kanıtı gerektirir.

Yeniden çalıştırılan aktarım, iki kaynaktaki 125 karakteri mevcut olarak tanıdı. Karakter klasörleri ve test için eklenen kullanıcı override’ları önceki SHA-256 değerlerini korudu. `wrestler.json` içindeki sabit `monday_night_raw_1_1_<kaynak_id>` değerleri maç seçimleri, özel hikâyeler ve rakip kuralı için kullanılabilir. Stok motor çalışma zamanı sayısını kendi 12 bitlik tahsis sistemiyle verir.

Kadro ve ölçüm ayrıntıları [ROSTER_DATABASE.json](ROSTER_DATABASE.json), [MOVESET_CONVERSION_REPORT.json](MOVESET_CONVERSION_REPORT.json) ve her yerel karakter klasöründeki `conversion.json` dosyasındadır.
