# source/samp: client SA-MP MALAYCITY

Sama untuk semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC). Pelan fasa: `docs/SAMP_FASA.md`. Senarai item
+ status setiap platform: `docs/SENARAI_SAMP.md`. Peraturan: `docs/PELAN_FASA.md` ("Peraturan SA-MP").

| Folder | Isi | Kod GTA? |
|---|---|---|
| `include/mc_samp.h` | Antara muka untuk lapisan platform: suis ON/OFF, alih fail `SAMP/`, log `[SAMP]`, jambatan UI mcui | tidak |
| `core/` | Teras: keadaan suis, log, senarai fail `SAMP/`, baris gilir mesej UI (`samp_core`); rangkaian SA-MP 0.3.7 + RPC S1 (`network`); pemain sendiri S2 (`local_player`); jambatan ke game `game.h`; cari server WiFi (`lan_search`); teks cp1252 → JSON (`text`) | **tidak** |
| `vendor/` | RakNet 2.x edisi RakSAMP (jabat tangan, kunci auth, penyulitan 0.3.7) + `compat/` (lihat `vendor/README.md`) | tidak |
| `game_mobile/` | Jambatan ke GTA: fungsi pintu (`source/doors/mc_doors.h`), `ScriptCommand` lewat `CRunningScript`, `game.h` untuk pemain sendiri + kamera (`player_gta.cpp`). Panggil GTA ikut nama, tanpa alamat | ya |
| `test/` | Panduan uji setiap fasa (`S0_PANDUAN.md`, ...) + skrip PAWN gamemode ujian (`mc_test.pwn`, compile di CI) | - |

## Aliran S0 (tiada server)

1. Launcher: suis **SA-MP Client** (tab Game Files) -> `mc_launcher_save(..., samp)` -> `mc_samp_setup()`.
2. Fail: `NvAPKOpen` (iOS `SDL_ios.cpp`) tanya `mc_samp_redirect_file()`: `mainV1.scm` -> `SAMP/main.scm`, `SCRIPTV1.IMG`
   -> `SAMP/script.img`, `DATA/GTA.DAT`, `PEDS.IDE`, `VEHICLES.IDE`, `HANDLING.CFG`, `WEAPON.DAT` -> `SAMP/`. Fail lain
   dari folder data dulu (`mc_samp_data_first()`), macam client lama yang baca folder `files/` sahaja.
3. `CGame::InitialiseRenderWare` -> pangkalan tekstur `samp`; `CStreaming::InitImageList` -> `TEXDB\SAMP.IMG`,
   `SAMPCOL.IMG`.
4. Menu utama -> `StartGameScreen::OnNewGameCheck()` terus (tiada tekan Start Game). 14 fungsi single player pulang
   terus.
5. Frame pertama `CGame::Process`: peta dibuka penuh, uji `ScriptCommand` (00A0 `get_char_coordinates`), mesej UI.
6. `Render2dStuff`: teks status `MALAYCITY SA-MP S0 - tiada server lagi - ScriptCommand OK`.
7. UI mcui (WebView lutsinar): kad "Menyambung ke server..." dengan `S0 · tiada server lagi`.

## Aliran S1 (sambung, server ujian di laptop)

1. iOS `main()`: `mc_samp_server_lan(7777, versi)` bila SA-MP ON (server MALAYCITY sebenar, `mc_samp_server`, belum).
2. `lan_search.cpp` (thread latar): query SA-MP `'i'` unicast ke setiap alamat subnet WiFi (bukan siaran: iOS perlukan
   entitlement multicast untuk siaran), ulang setiap 3 s sampai server jawab.
3. `network_process()` (pintu setiap frame): `Connect` → `ID_AUTH_KEY` (`gen_auth_key`) →
   `ID_CONNECTION_REQUEST_ACCEPTED` → RPC ClientJoin (netgame 4057, gpci sama client lama) → InitGame → tersambung.
   Putus = sambung semula setiap 1 s; ditolak / ban / kick = berhenti.
4. RPC S1: InitGame, ConnectionRejected, ServerJoin/Quit, GameModeRestart, TimerUpdate, WorldTime, ClientCheck (jawab 0),
   skor & ping (minta setiap 3 s bila papan skor terbuka).
5. `game_mobile/doors.cpp`: jam dunia ditahan pada jam server (`CClock::SetGameClock` setiap frame), cuaca InitGame
   (`CWeather::ForceWeatherNow`), teks status atas skrin.
6. mcui: notis sambungan dalam pulau (`cst`, English, gaya launcher; 10 Dis 2026 ganti kad `cnh`), `conn`, pulau
   `count`, papan skor `players`, `net` bila putus.
7. Uji tanpa telefon: `tools/net_test/samp_test.cpp` (Linux, client tanpa GTA + game palsu `fake_game.cpp`:
   `samp_test <host|lan> <port> <nama> <saat> [semakan] [bot]`).

## Aliran S2 (pilih kelas, spawn)

1. Tak tersambung (cari server, menyambung, gmx, putus): `local_player_process()` → `game::loading_screen()` setiap frame
   (client lama ProcessLoadingScreen): kamera tetap atas Los Santos, ped disimpan + dibekukan, HUD + butang kawalan
   sorok.
2. InitGame → `local_player_connected()` → `game::class_selection()`; frame seterusnya skrin pilih kelas mcui (`spawn`)
   + RequestClass (128). Jawapan: info spawn + skin kelas. Butang mcui `sp_prev` / `sp_next` (RequestClass) /
   `sp_spawn` (RequestSpawn 129). Jawapan 1 (atau 2 = SpawnPlayer server) → `game::spawn()` + RPC Spawn (52).
3. Lepas spawn: mati dikesan (health 0 / animasi mati) → RPC 53 → aliran mati GTA (`WASTED`, hidup semula di tempat
   spawn: `CRestart::OverrideNextRestart`) → spawn semula, atau skrin pilih kelas kalau ForceClassSelection (74).
   Interior berubah → RPC 118.
4. RPC skrip pemain sendiri: 12, 13, 19, 153, 156, 15, 14, 66, kamera 157, 158, 162. `local_player.cpp` baca paket,
   `player_gta.cpp` buat kerja dalam GTA (badan opcode skrip yang client lama guna, dipanggil terus).


## ScriptCommand

```cpp
float x, y, z;
mc_samp_script(&mc_script_get_char_coordinates, CPools::GetPedRef(ped), &x, &y, &z);
```

Huruf parameter: `i` int, `f` float, `v` pembolehubah (masuk + keluar, lewat `Locals` skrip), `s` teks, `z` penamat.
Opcode baru: tambah `extern const McScript` dalam `game_mobile/script.h` dengan nombor dari `Code/Control/commands.h`.
Thread game sahaja.
