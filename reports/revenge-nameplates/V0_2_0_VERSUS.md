# Revenge Broadcast Graphics v0.2.0

Altı VS ön planı, mevcut Revenge giriş profillerinin dokularıyla hazırlanan No Mercy uyarlamalarıdır. Kaynak Revenge’in eşdeğer bir VS ekranı yoktur. Testler Ultimate No Mercy 0.87.0 Windows x64 EXE’siyle özel Wine kopyalarında yapılıyor. Ekran görüntüleri ve oyun verileri dağıtıma dahil edilmez.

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
