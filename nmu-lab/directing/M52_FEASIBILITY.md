# M5.2 — Manager Entrance & Attire Control: fizibilite raporu (kod yazılmadı, onay bekliyor)

Tarih: 2026-12-20 · Eklenti 0.7.0 değişmedi · **Hepsi KAYNAK okumasıdır (`lifted.cpp`, `arcade_stories.cpp`, `storyc.py`); oyunda hiçbir şey denenmedi.**

## 1. Ortak engel: JSON'a yeni anahtar eklenemez
Hikâye JSON'unu oyunun kurulu exe'si derler (`arcade_stories.cpp`, günlükte `[stories] … -> N bytes`). Bu depodan exe yeniden derlenemez (`PUBLISHING.md`).
Derleyici `manager` / `attire` / `costume` anahtarı tanımaz; kadro kodunu da yalnız Superstar numarası (< 0x1000) ya da rol (0x8000+) olarak kabul eder.
Sonuç: iki özellik de, diğer bütün NMU komutları gibi, `raw` bloklarıyla taşınıp **yeni bir eklenti sürümü** (aday 0.8.0, yeni ZIP) tarafından yorumlanmalıdır. JSON-only yol yok.

## 2. Native Manager Entrance (KAYNAK)
- Oyunun menajerli girişi **vardır**: giriş etiketi çizilirken (`draw_scene_front_layer`) `match_type & 1` ve `entrance_partner_count == -1` ise ad satırının altına **"with <slot + 2'deki adam>"** satırı basılır (`with_text_texture(entrant_superstar_name(slot + 2))`; `draw_entrance_caption_texts` bunu ad altında küçük satır çizer, üstündeki unvan/lakap satırı ayrı mantıktır, yani şampiyonluk satırı ile aynı anda çizilmesi kaynak açısından **mümkün görünüyor**, kanıtlanmadı).
- Menajeri girişte yürüten native yol: ön uç `slot_teammate_is_set_partner` (func_80109A34) ve `place_all_men_for_ring_intros` (tek maçta slot + 2 "set partner" için evre −10) — yani kurulu "Accompanied by" adamı yarışçıyla birlikte çıkar, tag partneri sayılmaz (`match_type 1`, `&` yazısı yok).
- Hikâye sahnesindeki `entrance` (`start_scene_entrance`, func_8010CFA8) **yalnız slot 0 (ve 0x400 bayrağıyla 1)** doldurur, `match_type` 1 (tek) ya da 2 (tag = `tag entrance`) yapar; slot 2'yi ve `entrance_partner_count`'u hiç kurmaz. Bu yüzden `entrance` menajer göstermez, `tag entrance` ise menajeri **tag partneri** yapar ("&" etiketi) — isteğinizin tersi.
- Gereken: giriş adımından önce çalışan yeni bir `MANAGER` bloğu: slot 2'ye menajerin Superstar'ını/kostümünü yazmak, set-partner işaretini ve `entrance_partner_count = −1`'i kurmak, adım bitince eski değerleri geri vermek. Menajerin modelinin sahne slotu 2'de yüklü olması gerekir (sahne adamları kadro sırasıyla slot 0–3'e yüklenir): menajer sahnenin **3. kadro üyesi** olmalı; sahnede 2 kişi varken araya bir dolgu aktör gerekebilir. **Bilinmeyenler (kodda henüz doğrulanmadı):** set-partner bayrağının tam yeri, `reset_entrance_sequence`'in `entrance_partner_count`'u nasıl sıfırladığı, menajerin sahne girişinde Titantron/kamera akışındaki davranışı, bitiş sonrası menajerin sahnede bağımsız kalması.

## 3. Attire / kostüm (KAYNAK)
- Oyunda kostüm 0–3 **yerel**dir: kadro kodunun 12–13. bitleri → `entrant_costumes` → `match_slot_costumes` → model (Attire 1–4 = kostüm 0–3). `start_scene_entrance` giriş sırasında kostümü kadro kelimesinden okur.
- JSON'dan verilemez (bkz. §1). Eklenti, sahne adamlarının kostümünü model yüklenmeden önce üzerine yazmalıdır. Sahne adamları kadro kurulduktan sonra **kare başına bir model** yüklenir (`lifted.cpp` ≈ 76038, `run_slot_load_step`), bu pencerede `entrant_costumes` / sahne kostüm kelimeleri (0x80133C96) değiştirilebilir. **Bilinmeyenler:** bu pencereyi tutacak, derlenmiş yeri olan bir kanca (M1.1'deki "derlenmiş yer" kısıtı) ve sahne başında komutun nereden okunacağı (komut sahne betiğinde; betik 0x80125CF8'e yüklenir, kadro kurulumuna göre önce mi sonra mı yüklendiği doğrulanmadı).
- Alternatif (model yeniden kurma, `build_slot_model(slot, id, costume)`) M4.5'te çökme geçmişi olduğundan **önerilmez**.
- Sahne içinde `place` değişince aynı aktörler kalır (kostüm korunur); farklı sahne düğümünde kadro yeniden kurulur, komut o sahnede tekrar yazılmalıdır. Kayıt/roster'a yazma yok (yalnız sahne belleği).
- 4–7. ek aktörlerde `EXTRA` zaten `kostüm 0–3` alır (0.6.0+); yeni geliştirme gerekmez.

## 4. T3 (şampiyon + menajer + kemer + attire)
Kaynakta başlık (unvan) satırı ve "with" satırı ayrı çizilir; M4.6 unvan satırını zaten ekliyor. Aynı anda gösterim **mümkün görünüyor ama yalnız oyunda doğrulanabilir**. Desteklenmezse M4.6 sistemi bozulmaz; sınırlama raporlanır.

## 5. Öneri ve risk
İki ayrı eklenti bloğu (aday komut adları `ATTIRE`, `MANAGER`), hepsi 0.8.0'da; aşamalı teşhis yaklaşımı (M4.5 dersi): önce günlük satırı + denetim, sonra etki. Statik testler `check.py`/host testine eklenir; T0 M4.6 regresyonu, T1–T3 demoları. **Risk orta–yüksek:** iki yeni kanca oyunun yükleme ve giriş yoluna giriyor; M4.5'te benzer yollar çökmeye yol açtı. Kapsam: yalnız bu iki özellik, SOUND/yeni mekân/6–8 karakter yok; onaylı SD75-S01 ve 0.7.0 davranışlarına dokunulmaz.

**Karar sizin:** bu mimari değişiklikle (yeni eklenti sürümü + iki yeni kanca) ilerleyeyim mi? İsterseniz yalnız birini (önerim: önce ATTIRE, çünkü daha az bilinmeyen var) başlatabilirim.
