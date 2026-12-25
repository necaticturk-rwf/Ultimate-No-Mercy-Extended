# NMU Live HUD Phase 1 • Windows x64 yerel test sürümü

Bu kit **Ultimate No Mercy 0.87.0** için hazırlandı. GitHub Actions, Windows derleme araçlarını, kaynakları ve HUD dosyalarını paketler. Oynanabilir `Ultimate No Mercy.exe` kendi bilgisayarınızda derlenir. Kitteki `N64Recomp.exe` çeviri aracıdır. Gerçek ROM çevirisi, son bağlantı ve oyun içi testler sizin kurulumunuzda doğrulanmalıdır.

## 1. Hazırlık

1. Oyunu kapatın. Normalde kullandığınız oyun klasörüne hiçbir şey eklemeyin. Kayıtlarınızın ayrı yedeğini tutun.
2. [Actions çalıştırmaları](https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/actions/workflows/nmu-local-build.yml?query=branch%3Afeature%2Fnmu-live-hud) arasından başarılı olanı açın. GitHub'a giriş yaparak **Artifacts** bölümünde `NMU-Phase1-Windows-x64-Local-Build-Kit` paketini indirin. Tasarım önizleme paketi farklıdır.
3. Dış ZIP'in tamamını örneğin `D:\NMUKit` içine çıkarın. `Build-NMU.ps1`, `python`, `source.zip` ve araç arşivleri yan yana kalsın. İçteki ZIP'leri açmayın. Windows 10/11 x64 ve PowerShell 5.1 veya 7 yeterlidir. Yönetici yetkisi, Python kurulumu, Git veya Visual Studio gerekmez. Paketi açtıktan sonra çevrimdışı çalışabilirsiniz.
4. Mevcut oyunun boyutuna ek olarak en az 5 GiB boş alan ayırın. Çalışma klasörü yerel sabit diskte, kısa, boşluksuz, en fazla 40 karakter ve **henüz oluşturulmamış** olmalı. Üst klasör var olmalı. Git deposu, oyun klasörü, araç klasörü ve bulutla eşitlenen dizinlerin dışında bir yol seçin. Araç Git dizinleri ve bilinen OneDrive yolları için ek kontroller uygular.

## 2. Salt okunur ön kontrol

PowerShell'i açın. İlk üç satırda kendi yollarınızı kullanın. Oyun yolu, mevcut EXE'nin bulunduğu klasördür. Bu örnek tek işlem için betiği çalıştırır ve bilgisayarın kalıcı PowerShell politikasını değiştirmez.

```powershell
$kit = 'D:\NMUKit'
$oyun = 'D:\Oyunlar\Ultimate No Mercy'
$is = 'D:\NMU1'
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$kit\Build-NMU.ps1" -GameDir "$oyun" -CheckOnly
```

Kontrol, `assets\mods\nomercy_arcade.nrm` içindeki 0.87.0 sürüm bilgisini, SDL2, FFmpeg ve kit dosyalarını denetler. Kurulu oyunun kendi klasöründe, `roms` altında veya `%LOCALAPPDATA%\NoMercyRecompiled\wwf.nomercy.us.z64` yolunda kendi ROM'unuzu arar. Doğru sürüm **WWF No Mercy (USA) (Rev 1)**, 32 MiB, büyük uçlu SHA-1 `91CEE3D096F4A76644D8B35B9AEAD6448909ABD1`. Z64, N64 ve V64 dosyaları ile bunları içeren şifresiz ZIP desteklenir. Bayt sırası bellekte düzeltilir. Rev 0 ve önceden değiştirilmiş ROM kabul edilmez.

ROM başka yerdeyse aşağıdaki komutu kullanın ve derleme komutuna da aynı `-Rom` parametresini ekleyin.

```powershell
$rom = 'D:\ROMs\NoMercyRev1.z64'
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$kit\Build-NMU.ps1" -GameDir "$oyun" -Rom "$rom" -CheckOnly
```

## 3. Tam derleme

Ön kontrol başarılı olunca aynı PowerShell penceresinde çalıştırın.

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$kit\Build-NMU.ps1" -GameDir "$oyun" -WorkDir "$is" -Jobs 2
```

Bu komut çeviriyi de yapar. İlerleme için başka bir PowerShell penceresinde `Get-Content 'D:\NMU1\build.log' -Tail 15 -Wait` kullanabilirsiniz. Derleme süresi bilgisayara göre değişir. Bellek yetmezse yeni bir çalışma klasörü ve `-Jobs 1` kullanın.

Yalnızca çeviri dosyalarına ihtiyacınız varsa ayrı bir klasör seçerek aşağıdaki isteğe bağlı komutu çalıştırın. Tam derlemeden önce bunu çalıştırmanız gerekmez. Bu mod, mod ve FFmpeg denetimlerini atlar ve EXE oluşturmaz.

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$kit\Build-NMU.ps1" -GameDir "$oyun" -WorkDir 'D:\NMUFuncs' -GenerateOnly
```

Çeviri sonucu seçilen çalışma klasöründe `exe\WWFNoMercyRecomp\RecompiledFuncs` altında bulunur. Orijinal ROM'a yazılmaz. Geçici motor girdisi, üretilen C kodları, derleme günlükleri, test kopyası ve EXE bilgisayarınızda kalır. **Çalışma klasörünü, ROM'u veya bu çıktıları GitHub'a, başka bir bulut hizmetine ya da sohbete yüklemeyin.** Hata için yalnızca ilgili hata satırını kişisel yolları gizleyerek aktarın.

## 4. Test kopyasını açma ve geri dönüş

Derleme tamamlanınca `D:\NMU1\Test-NMU.cmd` dosyasını açın. Bu dosya çalışma dizinini `game` yapar ve oyunu oradan başlatır. Derleme aracı oyunu kendiliğinden başlatmaz.

| Konum | İşlem |
|---|---|
| Asıl oyun klasörü | Hiçbir dosyayı eklemeyin veya değiştirmeyin. |
| `build\Ultimate No Mercy.exe` | CMake çıktısı. Oyun için aşağıdaki tam kopyayı kullanın. |
| `game\Ultimate No Mercy.exe` | Yeni Windows EXE'si yalnızca test kopyasına konur. |
| `game\assets\nmu_hud\` | `nmu_hud_config.json`, `nmu_live_data.json`, yedi PNG ve iki font lisansı kitten gelir. |
| `game\portable.txt` | Ayarları ve kayıtları test klasöründe tutar. Eksikse oluşturulur. |
| `game\wwf.nomercy.us.z64` | Eksikse doğrulanan orijinal ROM'un yerel kopyası yazılır. |
| Kurulu modlar, güreşçiler, arenalar, oyun içeriği, DLL'ler ve klasördeki diğer ayarlar | Test klasörüne bağımsız kopyalanır. Bağlantı veya ortak kayıt kullanılmaz. |

Asıl oyununuz taşınabilir modda değilse AppData'daki kayıtlarınızın ve ayarlarınızın test kopyasında görünmemesi normaldir. AppData'dan ayar veya kayıt aktarılmaz. Geri dönmek için testi kapatıp asıl oyununuzu eski kısayolundan açın. Test klasörünü asıl oyunun üstüne kopyalamayın.

## 5. Maç kontrol listesi

- CPU vs. CPU maçı başlatın. Zil çaldıktan sonra F5'e bir kez basın. Panel açılırken maçın, sesin ve zamanın devam ettiğini gözleyin. F5'i basılı tutun, bırakıp yeniden basın. Her basışta yalnızca bir kez açılıp kapanmalı.
- Phase 1 yerel JSON kullanır. Katılımcıları veya sonuç geçmişini oyundan otomatik okumaz. Örnek solda KURT ANGLE için W W L W W, sağda CHRIS JERICHO için L W W L W gösterir. Başka bir maçta test kopyasındaki `nmu_live_data.json` içindeki iki `wrestler_name` ve `recent_results` alanını güncelleyip oyunu yeniden başlatın. Sıra soldan sağadır. W, L, D, NC veya null kullanılabilir.
- Pencere ve tam ekran modunda 720p, 1080p ve destekleniyorsa 1440p deneyin. Taşma, kırpılma, isim ve logo oranlarını inceleyin.
- OBS'de Oyun Yakalama kaynağını test EXE'sine bağlayın. Kısa kayıt alın ve kayıtta F5 değişimini kontrol edin.
- Aynı sahne ve grafik ayarlarında HUD kapalı ve açıkken 60'ar saniye FPS ve kare süresi ölçün. İlk açılıştaki takılmayı ayrıca kaydedin. Test yapısında mod yüklenirken çevrildiği için ilk açılış süresi değişebilir.
- Maç biterken HUD'ı açık bırakın. Sonuç ekranına geçişte ve sonraki maçın başlangıcında görünürlüğünü kontrol edin. Sonucu, çözünürlüğü ve gözlenen sorunları not edin.

## Sorun giderme ve derleme yöntemi

- Çeviri veya denetim hatasında komut durur. Yeni denemede boş bir yol adı seçin. Eksik dosyaları elle üretmeyin, denetimleri atlamayın. HUD görünmüyorsa iki JSON'u, PNG'leri ve oyun günlüğündeki `[nmu]` satırını kontrol edin.
- `PUBLISHING.md` ve `docs/DEVELOPING.md` özel girdileri açıklar. `build_exe.ps1` normalde yeni mod ve `tools/aot/aot.py` ister. Bu yerel yöntem standart yayımlama sürecini çalıştırmaz. Var olan 0.87.0 modunu yükleme anında çeviren CMake seçeneğini kullanır. `ARCADE_MOD_AOT`, `ARCADE_MOD_NATIVE` ve RSP karşılaştırma modu `ARCADE_AUDIO_TWIN` kapalıdır. `build_mod.ps1`, `deploy.ps1` veya `link_private.ps1` çalıştırılmaz.
- `six-engine/work/port/regen.py` özel `NoMercySix` ve blob derlemesine dayanır. Kit, `main.cpp` içindeki `six_engine_init` ile aynı FNV-1a ve `six_rompatch.h` tablosunu kullanır. `six_blob.h` ve `syms/dump.toml` doğrulanır. Ardından `N64Recomp`, `fix_*` adımları, `readd_hand_edits.py`, `audit_coresidency.py` ve `list_repaired_functions.py` çalışır. Denetimin `--six-engine` seçeneği, motorun sekiz işlevinin çağrıldığı dokuz adresi kaynak yamasında doğrular. Hatalı bölüm bağlantısında veya değişmiş adreslerde derleme durur.
- FFmpeg 8.1.3 başlıkları kaynaktan alınır. `avcodec-62.dll`, `avformat-62.dll`, `avutil-60.dll`, `swscale-9.dll` ve `swresample-6.dll` için bağlantı kitaplıkları kurulu DLL'lerin dışa aktardığı isimlerden oluşturulur. `NoMercyRecompiled` hedefi Release ve Direct3D 12 ile derlenir.
- Windows'ta yapılan otomatik kontroller sentetik girdilerle ve açık kaynak dosyalarıyla sınırlıdır. Bu kit, oyun içinde doğrulanmış bir sürüm veya dağıtım paketi değildir.
