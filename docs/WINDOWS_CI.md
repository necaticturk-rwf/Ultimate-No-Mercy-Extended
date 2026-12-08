# Windows x64 GitHub Actions

`.github/workflows/windows-x64.yml` iki Windows x64 hedefi sunar.

- **`checks`** GitHub’ın `windows-2022` runner’ında sentetik Saturday Night testlerini çalıştırır. `Ultimate No Mercy Importer.exe`,
  `ri_cli.exe`, kullanım belgesi ve lisanslar tek `Ultimate-No-Mercy-Importer-Windows-x64` artifact ZIP’inde bulunur.
  ROM veya özel derleme girdisi gerekmez. Importer kodu `feature/saturday-night-roster` veya `main` dalında değiştiğinde tetiklenir.
- **`portable`** özel bir GitHub deposunda `self-hosted, Windows, X64, unm-release` etiketli yetkili Windows runner’ında
  çalışır. `checks` başarılı olduktan sonra oyun ve mod derlenir. Paket denetimi `RESULT: CLEAN` sonucunu verirse
  indirilebilir Windows x64 ZIP’i ve SHA-256 dosyası Actions artifact’i olarak yüklenir.

## Özel paket derlemesi

Runner, güvenilen geliştirme dalını derleyen ve aşağıdaki dosyalara yerel erişimi olan özel bir derleme makinesidir.
PowerShell 7 ve Git for Windows, runner’da kullanılabilir olmalıdır. Upstream CMake ve FFmpeg betikleri için runner’ın
çalışma ve geçici dosya dizinlerinde kısa, boşluksuz yollar kullanılır. Oyuncu, hazırlanan paketi ZIP’ten çıkarıp EXE’yi
doğrudan çalıştırır.

Runner’ın `UNM_PRIVATE` değişkeni, v0.87.0 için hazırlanmış yetkili girdilerin bulunduğu dizini gösterir.
Upstream’in `private` yerleşimi esas alınır.

| `UNM_PRIVATE` altındaki giriş | Kullanımı |
| --- | --- |
| `roms/WWF No Mercy (USA) (Rev 1).z64` ve hazırlıkta kullanılan diğer yerel ROM/patch dosyaları | İlk açılış planını doğrulama ve paket denetimi |
| `generated/exe/WWFNoMercyRecomp/RecompiledFuncs/` | Bu sürümün düzeltilmiş ana oyun çevirisi |
| `release-inputs/v0.87.0/mod/src/` | `tools/layout/private_links.txt` içinde `mod/src` için listelenen, oyuncu yapılandırmasıyla üretilmiş başlıklar |
| `release-inputs/v0.87.0/mod/build/content.bin`, `release-inputs/v0.87.0/mod/build/wmport.bin` | Başlıklarla eşleşen plan girdileri |
| `generated/mod/src/`, `editor/data/{aliases,builtin_roster}.json` | Upstream paket denetiminde kullanılan geliştirici başlıkları ve varsayılan roster verileri |

Temiz klonda bu girdilerin üretim zinciri henüz tamamlanmadı. ROM ve ham oyun varlıkları özel runner’da kalır.
`setup-windows.ps1` sürümü sabitlenmiş LLVM-MinGW, Zig, CMake, Ninja, SDL2, DirectX-Headers, NASM, Meson ve NumPy’yi
doğrulanmış arşivlerle hazırlar. Workflow Python 3.10 x64’ü kurar. `build-portable.ps1` izole bir kaynak dizininde
RecompModTool ve FFmpeg/dav1d’yi derler, ardından `build_mod.ps1`, `build_exe.ps1` ve `make_package.ps1` çalıştırır.

| Üretilebilen girdi | Kullanılan kaynak ve doğrulama |
| --- | --- |
| RSP audio C++ | Derleme, hazır girdi yoksa vendored RSPRecomp ve `rsp/nomercy_audio.toml` ile doğrulanmış Rev 1 ROM’undan üretir. |
| Six-engine ROM | `make_six_rom.py`, ilk açılışla aynı yama tablosunu uygular. Rev 1 ile yerel testte çıktı `8bf16957…` oldu, tarihsel paket girdisinin SHA-1 değeri `6b4ff404…`. Depodaki CIC checksum yordamı da tarihsel değeri üretmedi. Paket için incelenmiş `generated/six-engine/NoMercySix/nomercy.z64` girdisi gerekiyor. |
| `db.pkl` ve six-engine sembolleri | Hazır veritabanı yoksa `six-engine/work/db.py`, symbol TOML ve düzeltilmiş C çevirisinden üretir. Mod yama üreticisi, taşıma ağacı yoksa depodaki `rwblob` sembollerini kullanır. |
| `mod_aot` | `build_exe.ps1`, oluşturulan NRM ve six-engine ROM ile yeniden üretir. |
| SDL2 ve FFmpeg | SDL2 dağıtımı SHA-256 ile doğrulanır. FFmpeg/dav1d depodaki kaynaklarla Windows x64 için derlenir. |

N64Recomp yapılandırması ve post-regen düzeltme araçları depoda. Ana oyun çevirisi için v0.87.0’ın six-engine
taşıma girdileri, düzeltme zinciri ve runtime denetimi birlikte doğrulanmalıdır. `six-engine/work/port/regen.py`
güncel checkout’ta taşınmamış özel taşıma dizinine başvurur. Mod başlıklarının bir bölümü `mod/gen` ve
`ri_cli` üreticileriyle çıkarılabilir. Nihai paket için eşleşen oyuncu başlıkları ve içerik paketlerinin upstream
plan denetimini geçmesi gerekir. Editor verileri ve geliştirici referans başlıkları da paketleyicinin yerel girdileridir.

`build_test.ps1` oyun içi QA için test blob’u üretir. `deploy.ps1` geliştiricinin kurulu oyun dizinine yazar. Paket
workflow’u bu iki adımı çağırmaz. Windows oyun testi için ayrı bir taşınabilir kopya kullanılır.

Yüklenen artifact iki dosya içerir. Bunlar `Ultimate-No-Mercy-Extended-Windows-x64.zip` ve onun `.sha256` dosyasıdır.
Paket planı, denetim raporu ve geçici derleme girdileri runner’da kalır. Başkasına dağıtım, ilgili üçüncü taraf lisanslarının
ve GPL-3.0 karşılık gelen kaynak yükümlülüklerinin incelenmesini gerektirir. Kaynak commit’i Actions iş özetinde yer alır.
