# mc/samp: client SA-MP MALAYCITY

Sama untuk semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC). Pelan fasa: `docs/SAMP_FASA.md`. Senarai item
+ status setiap platform: `docs/SENARAI_SAMP.md`. Peraturan: `docs/PELAN_FASA.md` ("Peraturan SA-MP").

| Folder | Isi | Kod GTA? |
|---|---|---|
| `include/mc_samp.h` | Antara muka untuk lapisan platform: suis ON/OFF, alih fail `SAMP/`, log `[SAMP]`, jambatan UI mcui | tidak |
| `core/` | Teras: keadaan suis, log, senarai fail `SAMP/`, baris gilir mesej UI. Nanti: RakNet, RPC, pool pemain/kenderaan | **tidak** |
| `game_mobile/` | Jambatan ke GTA: fungsi pintu (`mc/pintu/mc_pintu.h`), `ScriptCommand` lewat `CRunningScript`. Panggil GTA ikut nama, tanpa alamat | ya |
| `uji/` | Panduan uji setiap fasa (`S0_PANDUAN.md`, ...) + skrip PAWN gamemode ujian (`mc_uji.pwn`, compile di CI) | - |

## Aliran S0 (tiada server)

1. Launcher: suis **SA-MP Client** (tab Game Files) -> `mc_launcher_simpan(..., samp)` -> `mc_samp_sedia()`.
2. Fail: `NvAPKOpen` (iOS `SDL_ios.cpp`) tanya `mc_samp_alih_fail()`: `mainV1.scm` -> `SAMP/main.scm`, `SCRIPTV1.IMG`
   -> `SAMP/script.img`, `DATA/GTA.DAT`, `PEDS.IDE`, `VEHICLES.IDE`, `HANDLING.CFG`, `WEAPON.DAT` -> `SAMP/`. Fail lain
   dari folder data dulu (`mc_samp_data_dulu()`), macam client lama yang baca folder `files/` sahaja.
3. `CGame::InitialiseRenderWare` -> pangkalan tekstur `samp`; `CStreaming::InitImageList` -> `TEXDB\SAMP.IMG`,
   `SAMPCOL.IMG`.
4. Menu utama -> `StartGameScreen::OnNewGameCheck()` terus (tiada tekan Start Game). 14 fungsi single player pulang
   terus.
5. Frame pertama `CGame::Process`: peta dibuka penuh, uji `ScriptCommand` (00A0 `get_char_coordinates`), mesej UI.
6. `Render2dStuff`: teks status `MALAYCITY SA-MP S0 - tiada server lagi - ScriptCommand OK`.
7. UI mcui (WebView lutsinar): kad "Menyambung ke server..." dengan `S0 · tiada server lagi`.

## ScriptCommand

```cpp
float x, y, z;
mc_samp_skrip(&mc_skrip_get_char_coordinates, CPools::GetPedRef(ped), &x, &y, &z);
```

Huruf parameter: `i` int, `f` float, `v` pembolehubah (masuk + keluar, lewat `Locals` skrip), `s` teks, `z` penamat.
Opcode baru: tambah `extern const McSkrip` dalam `game_mobile/skrip.h` dengan nombor dari `Code/Control/commands.h`.
Thread game sahaja.
