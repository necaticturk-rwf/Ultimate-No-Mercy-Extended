# ECW arena doğrulaması · 14 Aralık 2026

## SOURCE VERIFIED / CONVERSION VERIFIED

- Özel, geçici dizindeki doğrulanmış ROM’lar kullanıldı. Analiz ve dönüştürme için ilgili C++ birimleri ve aynı `arena_cli.h` girişini kullanan odaklı deneme sürücüsü derlendi. Bu sürücüde `UNM_ARENA_FIXTURE` ile kilit dizini ve yayın sonrası hata enjeksiyonu kullanıldı. Windows derlemesi mevcut gerçek kurulum kilidini ve oyun süreci kontrolünü kullanır.
- Resmî v0.87.0 Windows x64 sürümünün arşiv SHA-256 değeri `dde2a938e4036ed928bef7480a4b1342d548adabf160ea646f48e24ad438d1f3`. İzole oyunda No Mercy Rev 1 ve WM2000 USA ile ilk açılış tamamlandı. Dönüşüm oyunun kendi ürettiği dosya tablolarına karşı tekrarlandı. ECW ROM’u ayrı seçildi.
- `tools/romimport/native/test_ecw_arenas.py` dışarıdan verilen kurulumun yalnızca gerekli girdilerini geçici kopyaya alır. Geliştirici kullanımında `python test_ecw_arenas.py ri_cli.exe OYUN_KOPYASI ECW.z64`. Özel derleme için ayrıca `--fault-injection`. Normal oyuncu kurulumu bu betiği gerektirmez.
- Doğrulanan girdiler ve ön koşullar arasında tam parmak izi, üç bayt sırası, yanlış/kesik/bozuk kaynak reddi, yedi benzersiz kimlik ve tam adlar, boş ilk seçim, onaysız işlem reddi, kilit, eksik etkinlik biti, değiştirilmiş paket ve ters Revenge kaynak biti, ad çakışması ve eski paket damgası bulunuyor.
- Başarılı olan kontroller arasında Hardcore TV ve Hostile City tekli pilotları, 2 ve 7 klasör, tüm yayın özetleri, kurulu klasörü taşımak, kullanıcı düzenlemesinde geri almayı durdurmak, tekrar aktarım, ilk klasör sonrası yapay hata, yarım işlemden geri dönüş ve yedek bulunuyor. Doku boyutları, palet, hedef ID, model eşitliği, hücre ve duvar sayıları dönüşümde denetlendi.
- Son yapay kurulumda 58 SN + 67 MNR + 64 ECW güreşçi klasörü ve WM2000/Revenge temelli harici örnekler dahil önceki 587 dosya korundu. Ayrıca oyunun kendi oluşturduğu test kurulumunda son aktarımdan önceki 4.414 dosyanın tamamı aynı kaldı. 4.163’ü wrestlers altındaydı. Arenalar altında 1.304 yeni dosya oluştu. İşlem geçmişi sayım dışındadır. Kullanıcının kişisel kurulumu kullanılmadı.

## IN-GAME VERIFIED · Wine ile Windows x64

Oyunun yerel Windows yürütülebilir dosyası, Wine, yazılımsal Vulkan ve D3D12 ile çalıştırıldı. GitHub işlerinde özel ROM kullanılmaz. Ayrı oturumlarda QA durum günlüğü, giriş/çıkış kodları, oyun kaydı ve oyun içi görüntüler incelendi. Ekran görüntüleri ve oyun verileri pakete dahil edilmedi.

`qa/scenarios/folder_arena.json` temel alındı. Sadece ECW klasörlerinin bulunduğu kurulumda `arena` 24–30 (QA birden başlar), iki CPU 0x0001 ve 0x0002, varsayılan kamera. `qa_tool.config` için üretilmiş roster_ext.h gerekmedi, sayısal kimlik kullanıldığından deneme sürücüsü ad sözlüğünü boş verdi. Başarı ölçütleri oyun içinde `stage == 2`, `match_frames > 30` ve 65535 dışında geçerli sayaç, beklenen `venue`, sonlu konumlar, `bad_mtx == 0`. Sayaç hedef arenanın numarasını verir. Aktarılan dosyaların kullanımını ayrıca ECW etekleri ve sahne görüntüleriyle kontrol ettik.

| Yuva | Ad | venue | Tekli maçta görülen en büyük match_frames | Hücre / duvar | Yüklenen etiket ve dosya |
|---:|---|---:|---:|---:|---:|
| 0 | Hardcore TV | 13 | 1752 | 1803 / 23 | 191 |
| 1 | TNN | 17 | 1262 | 1803 / 23 | 191 |
| 2 | House Party | 18 | 1270 | 2684 / 35 | 187 |
| 3 | Hardcore Heaven | 19 | 1096 | 2681 / 37 | 201 |
| 4 | Nov.to Remember | 20 | 1159 | 836 / 11 | 178 |
| 5 | Hostile City | 21 | 1235 | 2089 / 29 | 190 |
| 6 | Heatwave | 22 | 1283 | 812 / 3 | 159 |

- House Party’de takım maçı dört katılımcıyla başladı. Hardcore Heaven’da 0x11 Hardcore ön ayarıyla tekli maç başladı. İki ek sabit kamera çalıştırmasında 03 ve 05 yüklendi. Orijinal WM2000 RAW için ayrı QA 14 denemesinde venue 13 geldi.
- İki maçlı CPU senaryolarında House Party → Heatwave (26 → 30) ve Nov.to Remember → standart arena (28 → 1) geçişleri gözlendi. Son kayıtlarda matches 2, ikinci maçta geçerli sayaç ve sırasıyla venue 22 ile 0 görüldü. Bu sonuç her arenada doğal maç bitişi kapsamı sağlamaz.
- `folder_arena_page.json` oyun kumandası girdileriyle Hardcore TV seçilip maça geçildi. Önceki seçim hatırlandığında sabit sayıda aşağı tuşu listenin başına döndü. Ayrı test kaydında 6 ilave aşağı girdisiyle son satıra kadar kaydırıldı. Etiketlerin yüksekliği düzeltildi. Yedi satır ve Heatwave seçimi, ardından venue 22 ile maç gözlendi. Son etiket değişikliği öncesi ve sonrası model ve malzeme dosyaları aynıdır.
- `story_arena_wm.json` ve `001_arena_wm.json` geçici kopyalarında `match.arena` değeri Hostile City yapıldı. Oyun hikâyeyi derledi. Giriş evreleri ve venue 21 ile maç gözlendi. Otomatik senaryolarda bozuk matris veya incelenen iki güreşçi koordinatlarında sonlu olmayan değer yoktu.

## Rampalar ve bariyerler

`qa/ecw_arenas.py` tekli maç, sahne ve duvar senaryolarını hazırlayabilir ve bir çalıştırmanın gerçek günlüklerini denetler. Örnek geliştirici komutları `python qa/ecw_arenas.py prepare stage YENI_DIZIN` ve `python qa/ecw_arenas.py check stage CALISMA_DIZINI --slot 2`. Diğer kipler `singles` ve `walls`. Tam yedi ECW klasörü bulunan izole kurulum gerekir. Klasör numarasını başka özel arenalar bulunan bir oyunda sabit varsaymayın. Durum CSV’si ve oyun günlüğü yerel kalır.

Her arena için üç çalıştırmanın kayıtları denetlendi. `stagecpu_*` senaryolarındaki `qa_ringstage = 257` iki CPU’yu rampa hareketini sınamak için yeniden konumlandırır. Bu nedenle Z eşiği testi normal güreşçi girişinin yerine geçmez. Beklenen sahne önünü aşma, sonlu koordinatlar, doğru arena ve sıfır bozuk matris ölçüldü. `qa_walls = 1` maçında arka bariyerin en küçük Z değeri `bs_tries & 0xFFFF` alanında okunur. Yedi kayıtta 0xFD4E (−690) geldi. 0xFDEE (−530) gözlenmedi. Tüm kenarlardaki fiziksel temaslar sınanmadı.

| Arena | Ön Z | Gözlenen en büyük Z | Rampa örnekleri | Bariyer örnekleri |
|---|---:|---:|---:|---:|
| Hardcore TV | 1790 | 1981.3 | 258 | 75 |
| TNN | 1790 | 2000.6 | 257 | 77 |
| House Party | 1230 | 2560.8 | 259 | 73 |
| Hardcore Heaven | 1230 | 2560.8 | 262 | 77 |
| Nov.to Remember | 1630 | 1698.0 | 258 | 74 |
| Hostile City | 930 | 1885.6 | 258 | 81 |
| Heatwave | 1590 | 1654.9 | 257 | 76 |

## PARTIAL / REQUIRES USER TEST

Fiziksel Windows GPU’su, tüm özel girişler, tüm yürünebilir alanlar, görünmeyen duvarlar, kafes, ekran videoları, kamera kesişmeleri ve 189 güreşçili gerçek kişisel kurulum sınanmadı. Revenge ROM’u mevcut değildi. Kaynak biti ve mevcut klasör koruması sınandı. Gerçek Revenge paketleriyle çalışma doğrulanmadı. Tam güreşçi aktarımı tetiklenmedi. Windows işinin ve paketin sonuçları [test geçmişinde](../../project-memory/TEST_HISTORY.md) tutulur.

## BUILD VERIFIED · Yayımlanan Windows paketi

[Windows x64 işi](https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/actions/runs/49388722739) 54968e3472340068dcdac3fac438e4eafd2f7e0f için başarıyla tamamlandı. Sabitlenmiş LLVM-MinGW, ROM’suz Saturday Night kontrolleri, rötuş kurtarma, yanlış MNR ve ECW parmak izleri, geçersiz arena tarama ve kurulum denemeleri, eksik ROM denetimi, paketleme ve ön sürüm adımları geçti. Tam oyun derlemesi gerekmedi.

- [Ön sürüm ZIP’i](https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/releases/download/ecw-house-party-arenas-v1.2-54968e347234/Ultimate-No-Mercy-ECW-House-Party-Arena-Importer-Windows-x64.zip) indirildi. 5.080.617 bayt, SHA-256 `35232b8cef089ffbd2de92adf7c1b2ff5f2116f5ebfd37bc191dde6e6731e816`. Arşivin CRC’leri ve tam dosya listesi, iki AMD64 PE başlığı ve Windows sistem DLL bağımlılıkları kontrol edildi. 13 dosya, üçüncü taraflara ait dört lisans bildirimi, kurulum ve uyumluluk belgeleri dahil. ROM veya harici hazır oyun varlığı yok. [Ayrı Actions arşivi](https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/actions/runs/49388722739/artifacts/16807369316) oluşturuldu. Depolama yönlendirmesi HTTP 403 döndürdüğünden bu ikinci arşivle içerik karşılaştırılamadı.
- Ön sürümün `ri_cli.exe` dosyası Wine altında aynı gerçek ROM regresyonunu hata enjeksiyonu hariç geçti. No Mercy + ECW ile 7 kayıt tarandı. WM2000 yokken kalıcı yazma reddedildi. Açık oyun algılandığında geri alma reddedildi ve 7 klasör korundu. Saturday Night ve ECW kaynaklarıyla roster-scan 122 aday buldu. Yeni güreşçi aktarılmadı. Yetkili MNR ve Revenge ROM’ları hazır olmadığından tam pozitif regresyonları açıktır.
- Ön sürümün `Ultimate No Mercy Importer.exe` dosyası Wine altında çalıştırıldı. Arenalar sekmesinde 7 kayıt ve 0 işaret gözlendi. Tek satır önizleme, toplu onay, 7 kurulu satır, kurulu olanları gizleme ve geri alma denendi. Tüm model, malzeme ve etiket dosyaları oyun QA kurulumundaki son sürümle aynı SHA-256 değerlerini verdi. Önceden bulunan 4.318 dosyanın tamamı kurulum ve geri alma sonrasında korundu. İşlem geçmişi dışında geri almadan sonra fazladan dosya kalmadı.
