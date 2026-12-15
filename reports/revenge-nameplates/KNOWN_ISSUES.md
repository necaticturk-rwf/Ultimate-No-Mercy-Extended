# Ön sürüm sınırları · 0.1.1

- **Açık P0** · Bildirilen yeşil bloklar Wine karşılaştırmasında tekrarlanmadı. Tam ekran yolu güçlü adaydır. Fiziksel GPU, kaynak medya ve kesin hedef belirlenemedi. [İki tanı çalıştırması](../../docs/REVENGE_NAMEPLATES.md) gerekir. Oyun EXE’si ve video çözücüsü aynı kaldı.
- **Havoc** · Kırmızı levha özgün 64×64 dokuda bulunur. Kaldırılmadı.
- **Yükseltme** · Yalnızca yayımlanmış v0.1.0 ve doğrulanabilen işlem geçmişi desteklenir. Eski importer ile yeni güncellemeyi geri almayın. Eksik veya değiştirilmiş bir dosyayı atlamak için doğrulamayı devre dışı bırakmayın.

- **PARTIAL** · Altı özgün grafik bileşimi desteklenir. No Mercy yazı tipi, özgün metin satırları ve zamanlayıcısı kullanılır. Her satır gerçek köşelerinden ölçülür. Gösteriye göre 198 veya 200 birimlik kullanılabilir genişliğe sığdırılır. Giriş erken kesilirse Revenge’in son solma hareketi tamamlanmayabilir. Kaynak oyunun tüm kareleriyle karşılaştırma yapılmadı.
- **REQUIRES USER TEST** · Windows ekran kartları, giriş atlama, farklı takım ve refakatçi birleşimleri ile gerçek ECW içeriği için REGRESSION.md listesini kullanın. Önizleme yazısız tek karedir.
- **Sürüm bağı** · Yalnızca resmî Windows x64 taşınabilir 0.87.0 hedeflenir. Yeniden derlenmiş oyunlar, başka bellek düzenleri ve giriş listesini değiştiren ek modlar doğrulanmadı. Beklenmeyen çizim düzeninde özgün komutlar korunur.
- **Dosyalar** · Eksik veya bozuk doku ve profil WWF sunumuna döner. Yükleyicinin ihtiyaç duyduğu DLL ve NRM birlikte kurulmalıdır. Birini elle silmek mod yükleme hatasına yol açabilir. Mod yüklemesinde sorun varsa oyunu kapatıp importer ile geri alın.
- **Atama** · Grafik arayüz kalıcı numaralı 23 yerleşik arenayı listeler. Dış arena tanımında isteğe bağlı nameplate alanı okunur. Özel PNG, ECW ve Saturday Night isimlikleri henüz desteklenmez.
- **Wine ve v0.1.1** · Aynı yükseltilmiş kopyada tanı açık iki Nitro denemesinde video kaydı ilk girişte durdu ve oyun otomatik çıkışta zaman aşımına uğradı. Başka bir kopyada aynı dağıtım dosyalarıyla iki deneme normal kapandı. Bu durumun Windows’taki yeşil kareyle ilişkisi belirlenmedi. [Ayrıntılar](REGRESSION.md).
- **Wine ve v0.1.0** · Önceki sürümle bir SuperBrawl denemesinde oyun maça geçti ancak QA zamanlayıcısı kapatma isteği verdikten sonra süreç açık kaldı. Bunun grafik eklentisinden mi, QA sürücüsünden mi, yoksa Wine ortamından mı kaynaklandığı belirlenmedi. Aynı modla ayrı kopyada tekrarlandığında normal kapandı. Windows’ta normal çıkış ve yeniden açılış da kontrol edilmelidir.
