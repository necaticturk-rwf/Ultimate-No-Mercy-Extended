# Ön sürüm sınırları

- **PARTIAL** · Altı özgün grafik bileşimi desteklenir. No Mercy yazı tipi, özgün metin satırları ve zamanlayıcısı kullanılır. Tek satır yatayda 192 birimlik alana oturtulur. Giriş erken kesilirse Revenge’in son solma hareketi tamamlanmayabilir. Kaynak oyunun tüm kareleriyle karşılaştırma yapılmadı.
- **REQUIRES USER TEST** · Windows ekran kartları, art arda maçlar, atlama, takım ve refakatçi girişleri ile gerçek ECW içeriği için REGRESSION.md listesini kullanın. Önizleme yazısız tek karedir.
- **Sürüm bağı** · Yalnızca resmî Windows x64 taşınabilir 0.87.0 hedeflenir. Yeniden derlenmiş oyunlar, başka bellek düzenleri ve giriş listesini değiştiren ek modlar doğrulanmadı. Beklenmeyen çizim düzeninde özgün komutlar korunur.
- **Dosyalar** · Eksik veya bozuk doku ve profil WWF sunumuna döner. Yükleyicinin ihtiyaç duyduğu DLL ve NRM birlikte kurulmalıdır. Birini elle silmek mod yükleme hatasına yol açabilir. Mod yüklemesinde sorun varsa oyunu kapatıp importer ile geri alın.
- **Atama** · Grafik arayüz kalıcı numaralı 23 yerleşik arenayı listeler. Dış arena tanımında isteğe bağlı nameplate alanı okunur. Özel PNG, ECW ve Saturday Night isimlikleri henüz desteklenmez.
- **Wine otomatik kapanış kontrolü** · Yayımlanan modla bir SuperBrawl denemesinde oyun maça geçti ancak QA zamanlayıcısı kapatma isteği verdikten sonra süreç açık kaldı. Bunun grafik eklentisinden mi, QA sürücüsünden mi, yoksa Wine ortamından mı kaynaklandığı belirlenmedi. Aynı modla ayrı kopyada tekrarlandığında normal kapandı. Windows’ta normal çıkış ve yeniden açılış da kontrol edilmelidir.
