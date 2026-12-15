# v0.1.1 · Windows x64 görsel düzeltme

[İnceleme ve A/B sonuçları](V0_1_1_VISUAL_HOTFIX.md). Önceki 0.1.0 kayıtları aşağıda tarihsel karşılaştırma için saklanır.

| Sınama | Sonuç |
|---|---|
| Gerçek özel ROM’lar | Altı TEX, önizlemeler, üç bayt sırası ve ZIP geçti |
| Nitelik ve yerleşim | Altı gösteride oyun kareleri incelendi. Triple H ve Stephanie için 253 yerleşik satır çifti sınır testini geçti |
| C++ komut testi | 1–3 satır, altı yerleşim, şeritlerin birleşmesi, geçişin korunması ve tanınmayan yapıların reddi |
| Oyun içi iz | Gerçek Nitro’da refakatçisiz Story denemesi ve Bash MP4 koşusunda 420’şer video örneğinin ön liste özetleri değişmedi. Ana maç aşaması görüldü |
| Normal maç | Nitro profilinin 7 numaralı arenaya atanmış denemesinde Triple H ve Stephanie iki satırla göründü. Bu özel koşuda zaman sınırı ikinci girişte doldu |
| 16:9 | Starrcade, Steve Austin ve ardından The Rock. Erken beyaz geçiş tekrarı, iki giriş ve maça geçiş. 192 değiştirilmiş ve 2 yalnızca yazı içeren komut listesi |
| 4:3 | Nitro ve Bash ortak kare özetleri, Havoc hareketi, Souled Out uzun ad. Bazı kısa kayıtlar ikinci girişte sona erdi |
| WWF ve WM2000 | Atama olmayan 7 ve 13 numaralı arenalarda özgün komutlar korundu. WM2000’de 194 özgün yazı örneği ve maç başlangıcı |
| Taşınabilir güncelleme | Gerçek v0.1.0 CLI ile kurulum ve atama, güncelleme, ikinci yüklemenin reddi, değiştirilmiş dokular, atama, mod ve yedek denetimi, yarım işlem kurtarma ve geri dönüş geçti |
| Koruma | 189 güreşçi ve yedi ECW arena dizini dahil temsili dosyaların özetleri korundu. Gerçek kişisel içerik kullanılmadı. Açık oyunla iki işlem de reddedildi |

Kaynak ağacında `test_caption.cpp`, `test_nameplates.py` ve `test_plate_trace.py` tekrar çalıştırılabilir. Fiziksel Windows, kişisel medya, ECW geçişleri ve farklı takım / unvan kombinasyonları ayrıca sınanmalı. Derleme ve indirilen paket için güncel sonuç PR #6’daki bu raporun son sürümündedir.

---

## 0.1.0 arşivi

# Entrance regression evidence

## Local Windows x64 tests

Cross-compiled with LLVM-MinGW 20251104 and ran the Windows PE programs in an isolated Wine prefix. The game was the official 0.87.0 Windows release with first-run No Mercy USA Rev 1 and Revenge USA content. QA used virtual display, software rendering, the native frame capture path and accelerated game time. This setup does not measure physical Windows GPU performance or wall-clock animation accuracy.

| Level | Observed result |
|---|---|
| SOURCE VERIFIED | Both private release files read and hashed. Entrance functions, scene and file banks, per-show layout and target numbers traced. |
| CONVERSION VERIFIED | Real ROM CLI tests passed. Three byte orders and a ZIP gave the same six TEX and decoded preview hashes. No Mercy in place of Revenge, a one-byte mutation, truncation and synthetic input were rejected. |
| BUILD VERIFIED | Local x64 GUI, CLI, DLL and NRM built. A Win32 smoke test selected the three tabs, checked six visible rows and no checked box, then returned to the roster. |
| IN-GAME VERIFIED | THE ROCK entered all six shows, with unique show layers, readable dynamic names and no second WWF plate seen in the sampled frames. Observed a second entrant and transition to the ring. RAW and SmackDown kept native branding. |
| IN-GAME VERIFIED | Nitro tested at 4:3 and with 16:9 picture shape. A missing layers.tex restored the WWF frame. A Souled Out override on Nitro and Starrcade opt-in on an external test arena based on Nitro were visible. |
| IN-GAME VERIFIED | HOLLYWOOD HOGAN in RAW retained the original presentation. A Nitro override on RAW and an automatic Halloween Havoc assignment both fit his long name after the width correction. The process guard refused changes while the game ran. |
| IN-GAME VERIFIED | Regular QA scrolled through the arena selection page and loaded a SmackDown singles match. Both original entrances including STEVE AUSTIN’s second line and the transition to play were visible. |
| PARTIAL | No frame-accurate source playback comparison. The first six-show pass preceded a horizontal text-fit adjustment. Selected cases were repeated after that change. Restarts between arena runs. |

## Automated driver

Run `python tools/romimport/native/test_nameplates.py <ri_cli.exe>` for the ROM-free suite. Add `--rom <Revenge.z64> --game <portable folder>` locally to test conversion. Use `--wine` for a cross-built PE driver. The test copies compatibility files into a new temporary fixture, never installing into the source folder. No private inputs go to CI.

The suite checked one profile, all six, duplicate ID rejection, repeated installation, preservation of installed rows, missing and malformed files, duplicate JSON keys, explicit overrides, forced WWF, reversal, reinstallation, interrupted publishing, path rejection and refusal to move a user-edited file. Original file hashes matched after rollback, including 189 synthetic wrestler files, seven synthetic arena definitions, custom content, music and video sentinels, settings, controls, saves, stories, mod list and select_pages.json. These are preservation markers. No personal installation, ECW roster or full ECW arena data was used. Stock wrestler/arena import routines are outside this installation path.

## Windows kullanıcı kontrolü · REQUIRES USER TEST

1. Yedek oyun kopyasında etkin girişlerle altı gösteriyi sırayla deneyin. Aynı adı, gösteriye özgü çerçeveyi, çift logo bulunmadığını ve ringe geçişte temizlenmeyi kontrol edin.
2. Oyunu kapatmadan Nitro → RAW → Halloween Havoc → Starrcade geçişlerini yapın. Birinci girişi başta, ikinciyi ortada atlayın. Sonraki maçta eski doku kalmamalı.
3. Takım, menajer, refakatçi, kemer, lakap, uzun ve özel karakterli adlar için iki satırın taşmadığını kontrol edin. Kendi ECW güreşçinizi WCW arenasında ve WCW güreşçinizi WWF arenasında deneyin.
4. 4:3 ve 16:9 kullanın. SuperBrawl düşüşü, Havoc dönüşü ve Starrcade saydamlığına bakın. Müzik, video ve kamerayı kontrol edin.
5. Bir arenaya farklı isimlik atayın. Oyunu yeniden açın. WWF’ye dönün ve işlemleri geri alın. Önceki seçim geri gelmeli. Eklenti kurulumu geri alındığında özgün girişler çalışmalı.
6. Güreşçi ve arena sayılarını, ECW ve WM2000 arena seçimlerini, kayıtları, hikâyeleri, özel içerikleri ve kontrolcüleri önceki kopyayla karşılaştırın.

## Published build · 2026-12-15

[PR #6](https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/pull/6) · [Windows x64 run 49463175501](https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/actions/runs/49463175501) · [Preview release](https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/releases/tag/revenge-nameplates-v0.1.0-d4090d75b8a7)

**BUILD VERIFIED** at d4090d75b8a7dd5b42dd6a81b0f81479a5513718. Windows 2022 passed the original reader, polish recovery, roster scan, missing-source and synthetic nameplate tests. Downloaded both the Actions artifact and release ZIP. The archive checksums match their respective publication records and all 23 payloads agree exactly. Checked PE32+ x64 machines, nested NRM contents, sidecar hashes in both importer binaries, profile catalog, documentation and license allowlist. The public release CLI passed the complete private test suite above. Its GUI passed the three-tab Win32 smoke test.

**IN-GAME VERIFIED** in additional local runs. A Regular singles match selected Halloween Havoc via the live arena page. STEVE AUSTIN retained the secondary STONE COLD line. A virtual Start input during Nitro Rumble step 3 moved to step 30 and the match started with no stale caption. A four-controller Lumberjack tag setup reached steps 3, 9, 15, 21 and then play. Scripted input cut the entrances short. Further attempts did not yield a reliable capture of paired captions. These checks do not establish full team, late-skip or manager support.

### Release ZIP installed into an isolated game copy

Installed all six from the downloaded release CLI. Checked the two published mod files and twelve local profile files against the installation manifest. No manual override was present. Each run started a new game process with the equivalent of the existing entrance Rumble scenarios, qa_mode 2, qa_arena set to target + 1, qa_w1 1 and qa_rr_first 261. Checked native frame captures and the state CSV. Each row below reached both entrance steps 5 and 11, then mode −2 and match_state 2. No bad_mtx, bad_owner or bad_frame counter increased.

| Arena | First entrant | Second entrant | Observation |
|---|---|---|---|
| 10 | THE ROCK | HOLLYWOOD HOGAN | Nitro metal strip and orange background, long name fits |
| 11 | THE ROCK | HOLLYWOOD HOGAN | Halloween Havoc mark and sliding title |
| 12 | THE ROCK | HOLLYWOOD HOGAN | Two palms flank the text |
| 14 | THE ROCK | HOLLYWOOD HOGAN | Souled Out logo and gold band |
| 15 | THE ROCK | HOLLYWOOD HOGAN | SuperBrawl wordmark flips and drops, text bounces separately |
| 16 | THE ROCK | HOLLYWOOD HOGAN | Starrcade logo and shaded transparent band |

One timed SuperBrawl run entered play but stalled after the automatic quit request under Wine. A repeat from a separate game copy with the same released mod reached play and returned normally. A final incomplete screenshot at shutdown was excluded. All six have successful runs with normal returns. The cause of the earlier shutdown stall is unknown.

Rollback with the release CLI moved exactly the 14 files back to transaction backup. All backup hashes matched. Restarted in Monday Nitro. The hook did not load, both original WWF captions returned, the match started and the process exited normally. This post-release evidence supplements the earlier regression notes inside the ZIP.
