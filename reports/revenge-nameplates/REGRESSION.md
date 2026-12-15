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
