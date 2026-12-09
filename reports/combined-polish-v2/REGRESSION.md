# Birleşik kadro rötuşları · regresyon özeti

Başlangıç `c31b726875efa014f39eb1874097fe123bc9fdd5`. Bu uç, MNR aktarımı `bb1336e`, Saturday Night rötuşu `a43be8a` ve Pillman pilotu `edb0ffa` üzerine kuruludur.

| Kontrol | Gözlem |
| --- | --- |
| Kurulu kadro | Gerçek ROM’lardan oluşturulmuş bir test kurulumunda 58 Saturday Night ve 67 MNR kalıcı kimliği tanındı. |
| Birleşik önizleme | Ayrı önizlemeler birleşik seçimle aynı dosyaları işaretledi. Yanlış önizleme kimliği reddedildi. |
| Dosya koruması | Uygulama öncesinde yedek alındı. Uygulama sonrasında değişen dosyalar önizlemeyle eşleşti. Override testi, kullanıcı moveset’ini korudu. |
| Irish whip special | Açılış ve yakalama kaydı gerçek Rev 1’de yüklenip CPU vs CPU maçlarında Mable ve Quebecer Jacques için tetiklendi. Mr. Hughes için aynı zincirin paket ve maç belleği okuması doğrulandı. |
| Edit Mode hareket karşılığı | Sid ve Cactus Jack için dört stok seçim paketten yeniden okundu. Maç verisi ve kaynak animasyon dosyaları korundu. |
| CPU profili | Typhoon’un Enhanced tercihi, bir oyuncu kontrolündeki pasif rakibe karşı maç telemetrisinde gözlendi. Varsayılan profil kaynak tercihinin dönüşüm açığını korur. |
| Maçlar | Stok Windows 0.87.0 ve Wine ile karma Singles, dört güreşçili Tag ve Royal Rumble örnekleri çalıştırıldı. |
| Kalan doğrulamalar | Aday taunt’ların tamamının görsel karşılaştırması, Edit Mode kayıt ve yeniden yükleme, ayrı Battle Royal ve kemer değişimi yeniden doğrulanmalıdır. |

Ana hareket ve special kapsama sayıları için 102 numaralı source Irish whip girişi bir hareket, 103 numaralı yakalama bir türev olarak ölçülür. Enhanced CPU tercihi kaynak kapsamasını artırmaz. Karakter bazlı kanıtlar kullanıcının özel veri deposunda teslim edilir.
