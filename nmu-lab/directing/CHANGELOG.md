# NMU Directing — değişiklik günlüğü

Hepsi `claude/peaceful-einstein-p3z5tg` dalında. Komutların tam biçimi ve kuralları: `NMU_DIRECTING_REFERENCE.md`.

| Sürüm | Tarih | Commit / ön sürüm | Ne değişti | Oyun içi durum |
|---|---|---|---|---|
| M4R2 (eklenti 0.5.0) | 2026-12-18 | `nmu-directing-m4r2` | **Yeni komut yok.** BELT kemer baytını da yazar: kemer oyunun girişinde görünür, sahne bitince bayt eski hâline döner. Kapanış adımında (0x2E) son poz tutulur: alan beyaz kapanışta kalkmaz. ANIM: sahne animasyonları 1–60 (taunt 18 vb.), bitiş 2–9 (n kez, son karede kal) ve −1…−9 (n kez, sonra kendiliğinden geri ver), gecikme −1 (zincir). Demo: iki oyun girişi (isim etiketi; Austin balonsuz), beklemesiz tırmanma (2122 bitiş −1), takipli yürüyüş, Stunner + 2171 zinciri, bir kez taunt (ANIM 18). Referans §2.7 hazır tarifler. `check.py`: zincir, tekrar, kapanış ve giriş kemer baytı denetimleri | **Denenmedi** |
| M4R (eklenti 0.4.0, değişmedi) | 2026-12-18 | `b266aa3`, `nmu-directing-m4r` | **Yeni komut yok.** Yeni demo: oyunun kendi girişi → düz koridor (FOLLOW) → apron kesmesi → oyunun ringe tırmanma dosyası (ANIM 2122) → promo; farklı seyirci tepkileri; Stunner; Austin −9 ile kalkar; Rock segment sonuna kadar yerde; köşenin önünde taunt. Sessiz duraklama `5Bnn0000` (R43). Aynı karede çalışan adımların tuzakları (R44). Hareket sonrası kuralları (R45–R48). Süre düzeltmesi: 30 kare ≈ 1 sn (R18, R38). Seyirci sesi kataloğu (§2.6). Yeni segment yazma süreci (§1). `check.py`: demoda `{"wait"}` yasağı, kamera kesmesindeki yer değişimleri, kemer ve MOVE mesafesi denetimleri | Test edildi (2026-12-18): giriş, tırmanma, Stunner, sessiz duraklama çalıştı; girişte kemer yok, tırmanış sonrası donma, Austin'in adı balonda, çömelik kalma, üç taunt, Rock kapanışta kalktı → M4R2 |
| M4 (0.4.0) | 2026-12-17 | `6cf479e`, `nmu-directing-m4` | ANIM, MOVE, BELT; Stunner demosu; seyirci tepkisi testi (69–88) | Komutlar kayıtta çalıştı (2026-12-18); itirazlar koreografi → M4R |
| M3.1 (0.3.1) | 2026-12-17 | `d41d2b2`, `nmu-directing-m3-1` | CROWD, MIX; sessiz beklemeler | **Doğrulandı** |
| M3 (0.3.0) | 2026-12-17 | `8cb4016`, `nmu-directing-m3` | MUSIC; yönetilen giriş; promo kesintisi | Olumlu (yalnız ses dengesi → M3.1) |
| M2 (0.2.0) | 2026-12-17 | `5df54e4`, `nmu-directing-m2` | WALK, TURN, GLIDE, ORBIT, FOLLOW | **Doğrulandı** |
| M1.2b | 2026-12-17 | `409e7e7`, `nmu-directing-m1-2` | Yalnız demo JSON'u: konuşmacı/dinleyici, balon kadrajı | M2 testinde sorun yok |
| M1.2 | 2026-12-17 | `90f3831` | 33° lens, ayna x | **Doğrulandı** |
| M1.1 | 2026-12-17 | `e24ebfa`, `nmu-directing-m1-1` | Derlenmiş kanca yerleri | Kancalar çalıştı; kamera yanlış → M1.2 |
| M1 | 2026-12-16 | `92400f6`, `nmu-directing-m1` | POS, FACE, CAM | Kancalar çalışmadı → M1.1 |
