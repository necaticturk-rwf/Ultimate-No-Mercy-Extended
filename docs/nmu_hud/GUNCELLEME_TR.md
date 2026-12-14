# NMU Live HUD Phase 1.1 • Windows güncelleme kılavuzu

Bu paket, Phase 1 kitiyle başarıyla derlenmiş `C:\NMU1` test ortamı içindir. Mevcut HUD çizimi, renkleri, ölçüleri ve logo yerleşimi korunur. İlk paket yeni oyun kodu veya grafik içermediğinden çalışan kurulumda EXE'nin tarihi değişmeyebilir.

## Normal kullanım

1. Test oyununu kapatın. [GitHub Actions](https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/actions/workflows/nmu-local-build.yml?query=branch%3Afeature%2Fnmu-live-hud) üzerinde `feature/nmu-live-hud` dalının başarılı çalıştırmasından **NMU-Phase1.1-Windows-x64-Update** ZIP'ini indirin. Kaynak olarak yalnızca bu depoyu kullanın. İsterseniz ZIP'i açmadan önce `Get-FileHash .\NMU-Phase1.1-Windows-x64-Update.zip -Algorithm SHA256` sonucunu Actions'ın artifact özetiyle karşılaştırın.
2. ZIP'in tamamını örneğin `C:\NMUUpdate` gibi ayrı, yeni bir klasöre çıkarın. `python`, `update.pyz` ve komut dosyalarını bir arada bırakın. Paketi oyunun, kaynakların veya `C:\NMU1` klasörünün üstüne açmayın.
3. **Update-NMU.cmd** dosyasına çift tıklayın. Sonuç mesajını okuyun. İlk çalıştırmada güncelleyici yedek alır ve mevcut kurulumu kaydeder. Aynı paketi tekrar çalıştırmak, değişiklik yoksa yeni yedek veya derleme oluşturmaz.
4. Başarı mesajından sonra her zamanki **`C:\NMU1\Test-NMU.cmd`** ile oyunu açın ve bir maçta F5'i deneyin. Asıl oyun klasörünüzde işlem yapmayın.

Güncelleyici çevrimdışı çalışır. Yönetici izni, Python kurulumu, ROM yükleme veya geliştirme ortamını yeniden açma gerekmez. Çalışma klasörünü taşımayın. CMake, kurulumun ilk yolunu önbellekte tutar.

### İsteğe bağlı seçenekler

Önce yalnızca kontrol etmek isterseniz paketin klasöründe PowerShell açıp aşağıdaki komutu çalıştırın. Bu kip yedek veya durum dosyası yazmaz.

```powershell
.\Update-NMU.cmd -CheckOnly
```

Başka bir çalışma dizini kullanıyorsanız örnekteki yolu değiştirin. `-Jobs` varsayılan olarak 2'dir.

```powershell
.\Update-NMU.cmd -WorkDir 'D:\NMU1' -Jobs 2
.\Rollback-NMU.cmd -WorkDir 'D:\NMU1'
```

İkinci komut yalnızca geri dönmek istediğinizde kullanılır. PowerShell ile doğrudan kullanım için `powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Update-NMU.ps1 -CheckOnly` çalıştırabilirsiniz. Bu seçenek yalnızca açılan PowerShell işlemini etkiler.

## Hangi değişiklik ne yapar?

| Değişiklik | Sonuç |
|---|---|
| Yalnızca araçlar veya belgeler | Kurulum kaydı güncellenir. EXE aynı kalır. |
| HUD PNG veya JSON dosyaları | Değişen dosyalar test kopyasına aktarılır. Derleyici ve Ninja çalışmaz. Oyunu yeniden açın. |
| C/C++ kaynağı veya başlığı | Sadece değişen dosyalar yazılır. Ninja, etkilenen kaynakları derleyip gerekirse EXE'yi yeniden bağlar. Ortak başlık değişirse birden fazla dosyanın derlenmesi normaldir. |
| Yeni kaynak veya CMake listesi | Mevcut derleme klasörü yeniden yapılandırılır. Çeviri yeniden üretilmez. |
| Eksik veya uyumsuz özel girdi, motor, araç ya da önbellek | Güncelleme durur. Ayrı klasörde tam derleme yapın. |

Kendi maç bilgilerinizi ve tercihlerinizi test klasöründeki `game\assets\nmu_hud\nmu_live_data.json` ve `nmu_hud_config.json` dosyalarında tutun. Yerel değişiklikler varsayılan olarak korunur. Paketteki grafik ve JSON varsayılanlarını özellikle geri getirmek için önce `.\Update-NMU.cmd -CheckOnly -UsePackageAssets`, ardından `.\Update-NMU.cmd -UsePackageAssets` çalıştırın. Bu seçenek özelleştirdiğiniz HUD dosyalarının üzerine yazar ve önce yedek alır. Kaynak ağacındaki elle değiştirilmiş sürümlerin üzerine yazılmaz.

## Yedek ve geri alma

- Her işlem öncesinde test EXE'si ve değişecek dosyalar `C:\NMU1\.nmu\backups\<işlem>\before\` altında bağımsız kopyalar halinde saklanır. Derleme yapıldıysa aynı işlem klasöründe `build.log` bulunur. Yer açarken geri dönmek istediğiniz yedekleri koruyun.
- Hata halinde araç önceki kaynakları, HUD dosyalarını, EXE'leri ve kurulum kaydını otomatik geri yüklemeyi dener. Ninja'nın ara dosyaları önbellekte kalır. Bir sonraki derlemede gerekenler yeniden üretilir.
- Başarılı bir güncellemeden sonra sorun fark ederseniz oyunu kapatıp **Rollback-NMU.cmd** dosyasına çift tıklayın. Bu işlem bir adım geri alır. Kesinti olduysa önce yarım kalan işlemi kurtarır. Aynı dosyayı sonradan düzenlediyseniz normal geri alma bunu fark eder ve durur. Kendi düzenlemenizi ayrı bir yere kaydetmeden dosyayı değiştirmeyin.
- Elektrik kesintisinden sonra `.nmu\pending.json` varsa oyunu açmadan geri alma komutunu çalıştırın. Yarım kalan işlemden sonra elle yaptığınız değişiklikler bu kurtarma sırasında geri alınabilir. Kayıt, güreşçi, arena ve normal oyun ayarları güncelleme listesine girmez.

## Uyumluluk ve tam derleme

Phase 1 kiti (`c708994`) ürettiği çevirinin özetini kaydetmiyordu. Bu nedenle ilk çalıştırmayı kendi doğruladığınız oyun ortamında yapın. Araç temiz USA Rev 1 ROM'unu, altı kişilik motorla eşleşen yerel kopyayı, çeviri dosyalarının yapısını, mod sürümünü, CMake yollarını ve araçların SHA-256 değerlerini denetler. İlk kabul edilen yerel çevirinin ve DLL'lerin parmak izini `.nmu\state.json` dosyasına kaydeder. Sonraki çalıştırmalarda bu kayıtla da karşılaştırır. Paket sadece izin verilen uygulama kaynaklarını, CMake listesini ve HUD dosyalarını taşır. `RecompiledFuncs`, ROM ve kullanıcı verileri pakete girmez.

Tam derleme gerekirse aynı Actions çalıştırmasındaki **NMU-Phase1-Windows-x64-Local-Build-Kit** paketini ayrı bir klasöre çıkarın. O klasörde PowerShell açın. Aşağıdaki örnek, çalışan test oyununu salt okunur girdi olarak kullanır. Hedef `C:\NMU2` henüz mevcut olmamalıdır.

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Build-NMU.ps1 -GameDir 'C:\NMU1\game' -WorkDir 'C:\NMU2' -Jobs 2
```

Yeni kopyayı `C:\NMU2\Test-NMU.cmd` ile deneyin. Önceki kopya yerinde kalır. Tam derleme HUD'ın paket varsayılanlarını kurar. Özel JSON tercihlerinizi gerektiğinde yeni test kopyasına aktarın. Sonraki güncellemelerde `-WorkDir C:\NMU2` kullanın. ROM yolu ve tam kurulum için [tam derleme kılavuzuna](https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/blob/feature/nmu-live-hud/docs/nmu_hud/WINDOWS_YEREL_DERLEME.md) bakın.

Çalışma klasörünüzü, yedekleri, çeviri dosyalarını veya ROM'u paylaşmayın. Bir sorun çıkarsa yalnızca hata satırını kişisel yolları gizleyerek iletin.
