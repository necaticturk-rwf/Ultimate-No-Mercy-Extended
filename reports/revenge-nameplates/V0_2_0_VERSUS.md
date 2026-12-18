# Revenge Broadcast Graphics v0.2.0

Altı VS ön planı, mevcut Revenge giriş profillerinin dokularıyla hazırlanan No Mercy uyarlamalarıdır. Kaynak Revenge’in eşdeğer bir VS ekranı yoktur. Testler Ultimate No Mercy 0.87.0 Windows x64 EXE’siyle özel Wine kopyalarında yapıldı. Ekran görüntüleri ve oyun verileri dağıtıma dahil edilmez.

| Arena | Teke tek VS uyarlaması |
|---|---|
| Monday Nitro | İki logo, metal başlık şeridi ve turuncu isim alanları |
| Halloween Havoc | İki özgün figür ve kırmızı vurgu |
| Bash at the Beach | Aynalı palmiyeler ve yeşil vurgu |
| Souled Out | İki rozet, dokulu isim alanları ve altın vurgu |
| SuperBrawl | İki SuperBrawl amblemi ve turuncu vurgu |
| Starrcade | İki özgün logo ve mavi vurgu |

## Çizim

0.87.0’da ekran 25, satır türü 0x21, `draw_vs_card_title_row` üzerinden mevcut VS kartını kullanır. v0.2.0, bu satırın grafik komutlarını `queue_frame_draw_passes` girişinde doğrular. VS arka planı ve model çizimleri ayrı kalır. `arena_vs_ptrs`, `arena_vs_a`, `arena_vs_b` ve `effects_and_vs` oyunun mevcut düzenini beslemeye devam eder. Boyutları ve sırası tanınan ön plan komutları yönlendirilir. Hazırlık komutları yeniden yürütülür. Oyun, kendi metin, VS işareti ve kemer çizimine geri döner.

İsim kutuları solda x=62…219, sağda x=261…418. Özgün adlar orta kenarlara x=216 ve x=264’te hizalanır. Her adın 150 birimlik alanı vardır. Başlık y=160…182 arasındadır. Geçişte mevcut ön planın alfa değeri kullanılır. Kod giriş tamponlarından ayrı iki VS tamponu kullanır. Teke tek dışındaki doğrulanmamış menü düzenleri özgün grafikle devam eder.

## Yükseltme

Yayımlanmış v0.1.1 dosya çiftini ve son tamamlanmış kurulumu denetler. v0.1.0 üzerinden yükseltilmiş kurulumda önceki işlem zinciri korunur. Yalnızca DLL ve NRM yedeklenip değiştirilir. Oyunun EXE’si, mevcut arena atamaları ve profilleri aynı kalır. Bkz. [Türkçe kurulum kılavuzu](../../docs/REVENGE_NAMEPLATES.md).

v0.1.1’de incelenen fiziksel Windows Titantron bildirimi ayrı bir açık konudur. Bu sürümün VS kodu video çözümlemesine bağlanmaz.

## Oyun içi doğrulama

Resmî 0.87.0 Windows EXE’si Wine altında çalıştırıldı. Test kopyalarında arena seçim menüsü otomatik sürüldü. Çizim listesi ve gerçek ekran kareleri birlikte kontrol edildi. The Rock ve Triple H her arenada seçildi. Tablodaki süreler kaydedilen görüntülerin oyun içi zaman damgalarıdır.

| Arena | İncelenen VS karesi | VS sonrası |
|---|---:|---|
| Monday Nitro | 100,7 sn | İki giriş |
| Halloween Havoc | 87,4 sn | İki giriş |
| Bash at the Beach | 77,0 sn | İki giriş |
| Souled Out | 99,4 sn | İki giriş |
| SuperBrawl | 96,6 sn | İki giriş |
| Starrcade | 95,2 sn | İki giriş ve maça geçiş |
| RAW IS WAR | 102,2 sn | Özgün WWF ön planı ve iki giriş |

Altı WCW karesinde iki model, arena arka planı, Single Match başlığı, VS işareti ve iki ad görüldü. Nitro’nun 112,0 saniyelik ayrı karesinde Hollywood Hogan ve Taka Michinoku adları yan kutulara sığdı. Etkin maç türü ve oyuncu adları, oyunun özgün oluşturucularından geldi. Bu çalışma fiziksel Windows GPU testi içermedi.

## Dağıtım doğrulaması

[Windows x64 derlemesi](https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/actions/runs/50242011730) başarılı. Derleme commit’i `1d99f51a35fb5921f88122d563eedf8fc92255f3`. [Ön sürüm](https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/releases/tag/revenge-broadcast-graphics-v0.2.0-1d99f51a35fb).

İndirilen ZIP için 25 dosya, x64 yürütülebilirler, NRM sürümü ve gömülü DLL/NRM özetleri kontrol edildi. ZIP SHA-256 değeri `c92f9e4ca64e5bf7ff6efdc2d9a8c41aa864d0be1082e9a96c9831ad2b018530`.

Özel kopyada yayımlanan importer ile grafik arayüzden yükseltme ve geri alma geçti. Geri dönüşte önceki DLL, NRM, altı doku ve altı profil özeti eşleşti. Mevcut CLI regresyonunda v0.1.0 → v0.1.1 → v0.2.0 zinciri, atama koruma, düzenlenmiş dosyanın reddi ve kısmi işlem kurtarma geçti.
