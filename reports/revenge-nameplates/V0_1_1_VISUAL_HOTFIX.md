# Revenge Nameplates v0.1.1 · Görsel inceleme

**BUILD VERIFIED** · [Windows x64](https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/actions/runs/49522900572) · [v0.1.1](https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/releases/tag/revenge-nameplates-v0.1.1-6ea1293cf45f) · [Windows x64 ZIP](https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/releases/download/revenge-nameplates-v0.1.1-6ea1293cf45f/Ultimate-No-Mercy-Revenge-Nameplate-Hotfix-v0.1.1-Windows-x64.zip)

Paket SHA-256 `7b1067e32ef2ab9c6a36b94f518f74a80b4ba38c758ff2cc7d784e3d984f7ea5`. Derleme kodu `6ea1293cf45f9b1fa7fa5c10ba40fff11403f512`. [Dağıtım ve geri dönüş testleri](REGRESSION.md).

Windows x64 taşınabilir 0.87.0, PR [#6](https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/pull/6). Başlangıç 5eaa870800ff79dd24eb845d0282a8cf2ada6269. Karşılaştırma sürümü d4090d75b8a7dd5b42dd6a81b0f81479a5513718. Testler özel kopyalarda yapıldı. Oyun görselleri ve ROM verileri depoya eklenmedi.

## Windows bulguları ve kanıt düzeyi

Dört görüntüde tam ekranı dolduran yeşil, mavi ve siyah bloklar, Nitro’da sağa ve üst kenara taşan TRIPLE H, Havoc figürünün üzerindeki kırmızı alan ve Starrcade’de farklı merkezlerde duran iki satır görüldü. Önceki tek satır testleri bu durumları kapsamıyordu.

**SOURCE VERIFIED · CONVERSION VERIFIED** — [Adres ve banka tablosu](ROM_ANALYSIS.md), [altı profil ve SHA-256 özetleri](NAMEPLATE_DATABASE.json). Özel Revenge USA ve No Mercy USA Rev 1 kopyaları yeniden doğrulandı. Altı kaynak doku ve yazısız önizleme özeti değişmedi. Kaynak incelemesi ROM çizim yordamı ve gerçek dokulara dayanır. Orijinal konsoldan eşzamanlı görüntü kaydı yoktur.

**IN-GAME VERIFIED · sınırlı** — Resmî oyun EXE’si Wine altında çalıştırıldı. Aşağıdaki gözlemler ekran kaydı, komut listesi ve maç durumundan gelir. Donanım ve hız ölçümü olarak kullanılamaz.

## Nitro ve çok satırlı yazı

No Mercy `draw_entrance_caption_texts` (0x80107D84) partner satırını önce, ana adı sonra, koşula bağlı lakabı veya unvanı en son hazırlar. Her resim ayrı `DE000000 000F3748` çağrısı ve bir veya daha fazla 17 komutluk şerit kullanır. v0.1.0 ilk çağrıyı geçip sonraki DE’de duruyordu. Yalnızca ilk grubun X konumuna sabit 4/5 oranı uygulanıyor, ana ad stok merkezinde kalıyordu. Sabit oran genişliği ve yüksekliği birlikte sınırlamıyordu.

Gerçek Triple H + Stephanie komutları, 480 × 240 düzleminde çeyrek piksel birimleri. Deneme kopyasında Nitro profili normal maçın 7 numaralı alanına açıkça atandı. Gerçek 10 numaralı Nitro girişinde ayrıca refakatçisiz Triple H ile The Rock kaydedildi.

| Satır | Önce, sol üst – sağ alt | Sonra | Görsel sonuç |
|---|---|---|---|
| WITH STEPHANIE MCMAHON | 600,788 – 1560,832 | 564,816 – 1356,852 | Alt satır içeride |
| TRIPLE H | 636,716 – 1524,780 | 564,747 – 1356,804 | Üst kenardan ayrıldı |

Turuncu alan x=135…345 ve y=184…216. Güvenli iç alan x=141…339 ve y=186…214. Her iki merkez x=240. 253 yerleşik çift satır örneği otomatik sınır denetiminden geçti. Önizleme katmanları aynı kaldı. İsimler ve yazı paleti No Mercy’den gelir. `caption.h` her satırın tüm XY köşelerini ölçer, görsel sıraya dizer, şeritlerin birleşimlerini ortak dönüşümle korur. Kısa satırlar büyütülmez. Üç satırlı sentetik örnek şampiyonluk düzenini kapsar. Her unvanın gerçek maç testi henüz tamamlanmadı.

## Gösteriler

| ID | ROM banka / parça | Kaynak ve hedefte kontrol edilenler | Yerel görüntü |
|---:|---|---|---|
| 10 | 3F / 18,19,20 | 64×64 logo, 256×16 metal şerit, 128×32 turuncu iç alan. Sıralı çizim ve solma | Triple H, The Rock, ayrıca eşlik satırıyla profil testi |
| 11 | 47 / 22 | Tek 64×64, dönme ve sağdan giriş. Dikdörtgen dokunun parçası | Triple H ve hareket eden figür |
| 12 | 3D / 48 iki kez | 16×64 yan parçalar, sol parça aynalı, metin yükselir | Triple H, The Rock, pano ayrı test edildi |
| 14 | 43 / 22,23 | 128×32 şerit, 64×64 rozet, solda boşluk ve solma | Hollywood Hogan, The Rock. Açık fonda kontrast sınırlı |
| 15 | 45 / 10 | 128×32 amblem döner ve düşer. Yazı bağımsız zıplar | Taka Michinoku, 16:9 |
| 16 | 41 / 24 iki kez | Önce 16×16 karodan geniş gölge, sonra 64×64 logo | Stone Cold / Steve Austin ve The Rock, 16:9 |

**Havoc** — ROM 0x41FF4 (0x80095884), kayıt 0x755A8, banka araması 0x422BC, TLUT ve resim yükleme 0x4273C, dörtgen 0x42998. Listede sıfır sonlandırıcıdan önce yalnızca parça 22 var. CI4 üst nibble önce okununca kırmızı bölgede 441 piksel, palet girdisi 14, RGBA5551 0x98C9, alfa biti 1 bulunuyor. Figür ve levha aynı dörtgenle dönüyor. Bu yolda levhayı kapatan ikinci bir grafik veya levhanın paletini değiştiren yazma bulunmadı. Kaynak levha korundu. Tüm olası kaynak oyun durumları ayrı ayrı oynanmadı.

**Starrcade** — 0x755C0 ve 0x42604. İlk katman x=0…480, y=176…224, üstten alta renk geçişi ve yarım alfa. Asıl logonun hedef alanı 72×48. Gri-mavi gölge, saydamlık ve sıra korundu. Yazı merkezleri düzeltildi. Kısa Austin girişinde t=81…97 arasında doğal beyaz geçiş, ilk denemede eski çerçevenin geri gelmesine neden oluyordu. Son sürüm yazı sonundaki E7’den sonra gelen E7, FCFFFFFF FFFDF6FB ve FA dizisini tanıyıp geçişi olduğu gibi bırakıyor. Tekrar kaydında t=85’te iki satır ve 46 durum komutu korundu.

## Titantron · PARTIAL · REQUIRES USER TEST

Ekranın tamamını kaplayan karede arena geometrisi veya pano sınırı görünmüyor. Görünüm tam ekran giriş yoluyla tutarlı. Nitro ile Havoc’ta dinamik sahne panosu bulunmuyor. Yalnız görüntüden bozuk karenin kesin arenası, medya dosyası, çizim hedefi ve çözücüsü çıkarılamıyor. Aynı anda alınmış Windows kaydı olmadan sorunu belirli bir mod, önbellek veya piksel biçimine bağlayamayız.

A, B, C ve D ayrı oyun klasörleri. 4:3, tam ekran giriş ve pano açık, aynı 0.87.0, Triple H 0x0101 ve The Rock 0x0001. Her arenada zaman damgası yerine aynı görsel içerik arandı. Yanıp sönen oyuncu istemi için üst 1/9 çıkarıldı. Boş olmayan RGB karelerinin SHA-256 değerleri karşılaştırıldı. Bu bir örnekleme testidir, tek karelik arızayı dışlamaz.

| Kurulum | Nitro 10 | Bash 12 |
|---|---|---|
| A · resmî oyun, isimlik yok | START ve Rock klibi normal | Aynı iki giriş normal |
| B · önceki ECW importer tabanı | Örneklerde bozulma yok | Örneklerde bozulma yok |
| C · yayımlanan v0.1.0 | Örneklerde bozulma yok | Örneklerde bozulma yok |
| D · v0.1.1 adayı | Örneklerde bozulma yok | Örneklerde bozulma yok |

Her arenada dört kurulumda ortak beş farklı görüntü bulundu. Her ikisinde START özeti `d17c7840ad436f95…`, Rock yakın planı `b46615eb85918b73…`. Bu karşılaştırma ilk yerel adayla yapıldı. Sonraki değişiklikler ilk yazı karesini, beyaz geçişi ve tanı sınıflandırmasını kapsadı. B aynı EXE ile önceki importer paketini kullanıyor. Kişisel ECW içerikleri bu karşılaştırmada yoktu. B, kullanıcının kurulumunun birebir kopyası değildir.

### İki ayrı video yolu

- `mod/src/media.c` ve `files.c` içindeki liste, dosya okuma ve taşıyıcı değişimi denetlendi. Sıra 0x80133C28, yarım sözcük indisi 0x80133C20. Bekleyen okuma, taşıyıcı paletinin ilk 32 baytını doğrular. Özel dosya, port ve içerik paketi yolları hazır CI8 bekleyebilir. Bunlar için doğrulanmamış bir ikinci genişletme eklenmedi.
- Tam ekran yolunda `lifted.cpp` içindeki `draw_scene_front_layer`, `draw_full_screen_picture_blend` ve `draw_picture_over_screen` iki resim ve seviyeyi kullanır. 64×64 CI4 için 16 renk ve tek parça, CI8 için 256 renk ve 16 satırlık dört bant vardır. CI8 yüklemesindeki FD68003F, etkin renk tablosuyla indeks olarak işlenir. Tam ekran yolu panonun dönüştürmesini gerektirmez.
- `tron_panels.h`, `tron_panels_all.h`, `tron.c::video_pass` ve `media_tron_frame`. Bash’in kulübe altındaki dört parçalı panosu, görüntü hedefi 0x806C0000, çift tampon 0x806E8100 / 0x806EA000. CI4 önceki 16 rengi korur, 16…255 arasını sıfırlar ve +48’den +528’e sondan başlayarak her baytı üst ve alt nibble sırasıyla açar. 64×32 CI8 başına 2048 bayt. Tam ekran kapalı ve pano açık deneme de yapıldı.
- Yerel ROM’dan bağımsız hesaplanan 32 bit sözcük özetleri, çalışan oyunda 0x48E9 için ham CI4 `d8a4508f` ve genişletilmiş pano CI8 `e58b2280` ile eşleşti. 0x48ED iki yolda da CI8 `c58248ac`. Bu özetler yalnızca aktarım tanısı içindir.
- `arcade_media.cpp` önce titantron ve video dosyalarını, sonra video.bin’i arar. WM2000 Triple H 0x03A7 ile 64×64 video.bin CPU’da açıldı. Bash’te A ve güncellenmiş kopyada geçici 320×180 H.264 MP4 kullanıldı. Günlük D3D11VA seçimini ve ardından CPU’ya geçişi kaydetti. Deneme deseni panoda, yerel klip tam ekranda göründü. Kesintisiz fiziksel donanım çözümleme testi yapılmadı.
- `arcade_media_decode.cpp` donanım karesini gerektiğinde geri okur ve FFmpeg ile YUV’u RGBA’ya çevirir. CPU satırı 4×genişlik. Yerel D3D12 ekran yolunda `arcade_view.cpp::texture_of` blok veya karo satır uzunluğu, boyut, TLUT modu, palet ve piksel içeriğiyle önbelleği ayırır. `native_video_half` seçili pano hedefindeki iki yarıyı yerel video dokusuyla değiştirir. RT64 varsayımları bu özel okuyucunun kanıtı sayılmadı. GPU kopyalama ve senkronizasyonu fiziksel Windows’ta yakalanmadı.

### Müdahale sınırı

`build_hook.py` yalnızca 0x80002730 girişine bağlanır. `runtime.cpp` arena tablosunu, giriş adımını, iki ön listeyi, 0x8000 sınırını, DF sonunu ve imzayı kontrol eder. Gözlenen BSS başlangıcı 0x813CC3F0. 0x5000 bayt iki eşit parçadır. Her birinde 0xC00 komut ve en çok 6288 bayt veri vardır. Özel yazıcı sınırlıdır. Ön liste sırası kullanılır. Sahne, video hedefleri veya isim dosyaları değiştirilmez.

Yeni çağrı kendi grafiklerini çizer, E7 ile eşzamanlar, yerel çerçevenin üçgenler dışındaki durum komutlarını yeniden yürütür. Böylece özgün karıştırıcı, ana renk ve alfa, köşeler, TLUT, karo ve doku yüklemeleri tekrar uygulanır. Ortam rengi, OtherMode, hedef ve kırpma değişmez. Dönüş WWF resmini ikinci kez çizmeden özgün metin başlangıcınadır. İlk yüklemede yalnızca köşe çağrıları mevcutsa sadece yazı taşınır. Bilinmeyen yapılar özgün bırakılır. Testlerde video adımlarında değişen ön liste özeti görülmedi. Bu gözlem GPU belleğinin tamamının kanıtı değildir.

### Windows doğrulaması

[Kurulum, geri alma ve iki tanı modu](../../docs/REVENGE_NAMEPLATES.md). Dosyaları veya ayarları yeniden aktarmayın. Gözlem sırasında eklenti yüklüdür ancak komut yazmaz. İki koşulda da hata varsa stok kontrolü ayrıca gerekir. Etkin modla sınırlıysa ilk ayrışan adım ve tamponlara bakılmalıdır. Loglar görüntü veya klasör yolu içermez. Deneyimli kullanıcılar `python tools/romimport/native/test_plate_trace.py --nitro-pair plates-....log` ile yalnızca Nitro çift satır denemesini kontrol edebilir.

Dağıtım dosyası `Ultimate-No-Mercy-Revenge-Nameplate-Hotfix-v0.1.1-Windows-x64.zip`. Derleme sonucu ve dağıtım denetimleri [test raporunda](REGRESSION.md) takip edilir.
