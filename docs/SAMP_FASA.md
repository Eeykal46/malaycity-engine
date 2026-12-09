# SA-MP: Pelan Fasa (MALAYCITY Engine)

Ditulis 9 Dis 2026 atas permintaan user: "fikir lebih dalam, check app lama kita dan kuzia15/SAMP-Mobile GTA-2.10,
bandingkan, buat list fasa, pastu nanti baru buat ikut fasa". **Belum ada kod SA-MP.** Kerja mula di S0 bila user
setuju dengan pelan ni. Peraturan asas: `docs/PELAN_FASA.md` ("Peraturan SA-MP", "Peraturan semua platform",
"Cara asingkan bug").

## 1. Perbandingan

| | App lama MALAYCITY (Android) | kuzia15/SAMP-Mobile, cawangan GTA-2.10 | MALAYCITY Engine (projek ni) |
|---|---|---|---|
| Sumber | `MALAYCITY_FULL/mobile/app/src/main/cpp/samp` (baca sahaja) | github.com/kuzia15/SAMP-Mobile (awam) | `mc/samp` (belum ada) |
| Asal kod | fork keturunan yang sama dengan kuzia15 (x1y2z NewLauncher), ditambah MALAYCITY | x1y2z NewLauncher 2_10 (Nov 2024) → v0.8.2 (Jan 2025) → fail SA-MP 2.10 (Jul 2026) → textdraw, render target (Sep 2026) | source GTA 2.10 sendiri (Almamu), SA-MP ditulis semula |
| Fail C++ (tanpa vendor) | 587 fail, ±70 000 baris | 557 fail, ±47 000 baris | - |
| Sama antara dua | 555 fail sama nama: 423 sama tepat, 132 diubah MALAYCITY; 32 fail MALAYCITY sahaja (`malaycity/*`) | 2 fail tiada dalam app lama (`Quaternion.cpp`, `opengl.cpp`) | - |
| Sambung ke GTA | **hook** `libGTASA.so`: 544 tempat (147 inline, 59 redirect, 35 PLT, 81 RET, 22 NOP, 200 tulis memori), 349 panggilan ikut alamat, 177 `ScriptCommand` | 379 tempat (ShadowHook/ARMHook) | **tiada hook**: panggil fungsi GTA ikut nama + pintu (`mc/pintu/*.patch`, satu baris) |
| RPC | 153: SA-MP 0.3.7 + MALAYCITY (CEF 240-248, ikon nametag 227, IFP 232-234, clothes, `Mc*`) | 122 (SA-MP 0.3.7) | sama dengan app lama (protokol server sama) |
| UI dalam game | HTML `assets/mcui/index.html` dalam WebView lutsinar (chat, dialog, senarai pemain, kill feed, menu ESC, peta, tetapan, Edit HUD, suara) + imgui sedikit | imgui (chat, dialog) + dialog Android | HTML mcui yang SAMA: WKWebView (iOS), WebView (Android), WebView2 (PC) |
| Bunyi luar game | BASS (pustaka tertutup) untuk audio stream + suara | BASS | OpenAL Soft game (`platform/kongsi/openal`) + dekoder sendiri |
| Platform | Android armv7 + arm64 | Android armv7 + arm64 | iOS dulu, kemudian Android armv7 + arm64 dan PC, kod SA-MP sama |
| Lesen | tiada (fork kod tanpa lesen) | tiada ("educational purposes only") | GPL-3: kod ditulis semula. RakNet: header beri pilihan GPL v2 "or later" → boleh dalam GPL-3 |

**Kesimpulan:**
- App lama = kod keturunan yang sama dengan kuzia15 (423 fail sama tepat) + pembaikan sync (audit Okt 2026: banding
  R5, saco, open.mp) + sistem MALAYCITY. App lama **rujukan utama** (lebih lengkap, dah diuji di server MALAYCITY).
  kuzia15 untuk semak pembaikan upstream baru (textdraw tekstur, render target, snapshot).
- Hampir semua "hook" app lama wujud sebab mereka tak ada source GTA. Kita ada, jadi setiap satu jadi:
  1. **panggilan biasa ikut nama** (349 alamat + 107 `getSym` + 177 `ScriptCommand` lewat `CRunningScript` dalam
     source): tiada pintu;
  2. **lapisan platform kita** (alih fail ke `SAMP/`, sentuhan, GL, bunyi, papan kekunci): tiada pintu;
  3. **pintu** (satu baris dalam salinan fungsi GTA) di tempat perangai GTA mesti berubah masa SA-MP. Anggaran
     **80-150 pintu**, ditambah sedikit demi sedikit ikut fasa, semua tersenarai dalam `mc/pintu/README.md`;
  4. **baiki crash binari asal**: semak satu-satu, banyak tak perlu.
- Data SA-MP dah ada dalam data launcher: `SAMP/` (main.scm, script.img, gta.dat, peds.ide, vehicles.ide,
  handling.cfg, WEAPON.dat, SAMP.ide, Text, fonts), `texdb/samp.img`, `texdb/SAMPCOL.img`, `texdb/samp/`.

## 2. Cara setiap fasa dibuat
1. Kod SA-MP dalam `mc/samp/core` (rangkaian, RakNet, RPC, pool; tiada kod GTA) dan `mc/samp/game_mobile`
   (jambatan: panggil GTA ikut nama). Kod platform (WebView, papan kekunci, mikrofon) lewat antara muka kecil dalam
   `platform/kongsi`, supaya Android armv7/arm64 dan PC guna kod SA-MP yang sama tepat.
2. Rujuk fail app lama yang sama fungsi, tulis semula tanpa hook. Semak kuzia15 kalau ada pembaikan lebih baru.
3. Pintu baru: satu baris, dalam `mc/pintu/README.md` (fail GTA, fungsi, sebab, fasa).
4. Log bertanda `[SAMP]`. Suis SA-MP ON/OFF untuk asingkan bug.
5. Setiap fasa: build iOS di CI, **panduan uji** satu langkah demi satu, dan **skrip PAWN uji**
   (`mc/samp/uji/sN_*.pwn`; CI compile jadi `.amx` supaya user tak perlu PC).
6. Tick dalam fail ni dan `PELAN_FASA.md` hanya selepas diuji di iPhone. Android dan PC diuji bila F5/F6 siap, guna
   fasa yang sama.

## 3. Fasa

### S0: Asas SA-MP (belum ada rangkaian)
- `mc/samp/core`, `mc/samp/game_mobile`, CMake (iOS; struktur sedia untuk Android/PC).
- Suis SA-MP ON/OFF + server ujian (host:port) dalam mod pembangun launcher. Pemain biasa: sentiasa ON.
- Mod SA-MP masa muat: lapisan fail kita alih `mainV1.scm` → `SAMP/main.scm`, `SCRIPTV1.IMG` → `SAMP/script.img`,
  `DATA/GTA.DAT`, `PEDS.IDE`, `VEHICLES.IDE`, `HANDLING.CFG`, `WEAPON.DAT` → `SAMP/` (macam `NvFOpen` app lama). Tanpa pintu.
- Pintu pertama: proses SA-MP setiap frame, lukis 2D, `MainMenuScreen::Update` → terus mula game (tanpa menu GTA),
  halang "Start Game" bila SA-MP.
- Matikan benda single player ikut `patches.cpp` app lama (misi, radio ambien, garaj, geng, heli, pickup dari fail,
  simpanan bila jeda, kesan tayar, dll): pintu `if (mc_samp()) return;`.
- `ScriptCommand` (opcode SCM) dalam `game_mobile` lewat `CRunningScript` source.
- CI compile skrip PAWN uji.
- **Uji:** SA-MP ON → game terus masuk dunia SA-MP (tiada menu, tiada misi). OFF → GTA biasa.

### S1: Sambung
- RakNet SA-MP (dari app lama, pilihan lesen GPL) dalam `mc/samp/core/raknet`.
- Jabat tangan 0.3.7: kunci auth, ClientJoin (nama, versi, kata laluan), InitGame, ConnectionRejected, putus/sambung
  semula. Server dari launcher (`mc_launcher_*`) atau server ujian.
- iOS ke latar belakang lama → sambung semula bila kembali.
- **Uji + PAWN:** OnPlayerConnect/Disconnect cetak di konsol server; mesej server nampak dalam log `[SAMP]`.

### S2: Spawn
- RequestClass, RequestSpawn, SetSpawnInfo, Spawn, butang spawn.
- RPC asas pemain tempatan: SetPlayerPos/Skin/Health/Armour/Interior/FacingAngle, CameraBehind, Controllable,
  wang, masa dan cuaca dunia.
- Pintu data: `CWorld::Players[2]` → 1004 (macam app lama). Semak kesan pada kod GTA lain.
- **Uji + PAWN:** AddPlayerClass, OnPlayerRequestClass, OnPlayerSpawn tukar kedudukan/skin/health.

### S3: Jalan kaki (sync)
- Onfoot sync hantar + terima: kekunci, kedudukan, kelajuan, health/armour, senjata dipegang, special action.
- Pemain lain: WorldPlayerAdd/Remove, CPlayerPed untuk setiap pemain, interpolasi, nametag + bar health.
- Input pemain lain: app lama hook 55 fungsi `CPad`. Kita kaji `CPad` mobile dalam source dulu, pilih cara paling
  sedikit pintu (pintu dalam `CPad::Get*`, atau satu titik dalam lapisan sentuhan). **Risiko terbesar fasa SA-MP.**
- **Uji:** 2 pemain (iPhone + app Android lama) jalan, lari, lompat, tumbuk. PAWN: /pos, /tp, /skin.

### S4: Chat
- Chat, ClientMessage, ServerCommand, arahan tempatan (/q, /save, /interior).
- UI: bar chat mcui (HTML) dalam WKWebView lutsinar atas game (macam McUi Android: sentuhan terus ke game kecuali
  kawasan panas), papan kekunci telefon.
- **Uji + PAWN:** OnPlayerText (ulang), OnPlayerCommandText (/test), warna `{RRGGBB}`.

### S5: CEF + log masuk server MALAYCITY
- RPC 240-248: cipta/buang browser, emit event, JS event ke server, navigate, touchable, bring to front, lekat ke
  objek. Setiap browser = WKWebView. `McClientCheck` (server kenal client MALAYCITY).
- Server MALAYCITY kick pemain tanpa CEF, jadi fasa ni **perlu sebelum main di server sebenar**.
- **Uji:** daftar + log masuk di server MALAYCITY (login.html).

### S6: Kenderaan
- WorldVehicleAdd/Remove, masuk/keluar, sync pemandu/penumpang/tak berpemandu/trailer, kerosakan, tayar, plat,
  komponen, paintjob, VehicleParamsEx (enjin, lampu, pintu), SetVehiclePos/Health/Velocity, PutPlayerInVehicle.
- **Uji + PAWN:** /v [model], /fix, /flip, 2 pemain dalam satu kereta.

### S7: Senjata + kerosakan
- Bullet sync, aim sync, GiveDamage/TakeDamage, beri/buang senjata, peluru, skill, mati (WorldPlayerDeath), kill
  feed, fall damage MALAYCITY.
- **Uji + PAWN:** /w [id], tembak antara 2 pemain, OnPlayerDeath, OnPlayerTakeDamage.

### S8: Dialog + senarai pemain
- ShowPlayerDialog (msgbox, input, password, list, tablist, tablist header) → dialog mcui gaya Pulau Dinamik;
  DialogResponse. Skor/ping, senarai pemain mcui.
- **Uji + PAWN:** setiap jenis dialog + OnDialogResponse.

### S9: TextDraw + GameText
- Show/hide/string, pilih + klik, model preview (render target), GameText, widescreen.
- **Uji + PAWN:** textdraw pelbagai gaya, SelectTextDraw.

### S10: Objek + bangunan
- Create/Destroy/Move/Stop/Pos/Rot, material + material text, lekat ke pemain/kenderaan, RemoveBuilding, objek
  0.3.7 (`SAMP.ide`, `samp.img`, `SAMPCOL.img`), EditObject/SelectObject/EditAttachedObject (UI mcui), had objek.
- **Uji + PAWN:** map kecil, edit objek, objek dilekat.

### S11: Dunia
- Pickup, checkpoint biasa + race, ikon peta, gang zone (+ flash), label 3D, chat bubble, ShowNameTags, warna pemain.
- **Uji + PAWN** untuk setiap satu.

### S12: Kamera, animasi, bunyi, lain-lain
- Kamera (Pos, LookAt, Interpolate, lekat ke objek), spectate, ApplyAnimation/Clear, special action (jetpack, dance),
  PlaySound, **audio stream** URL (MP3/OGG, dekoder sendiri atas OpenAL; app lama guna BASS), letupan, graviti,
  world bounds, mabuk, wanted, gaya lawan, menu GTA, actor.
- **Uji + PAWN.**

### M1: UI MALAYCITY penuh (mcui)
- Pulau notifikasi, menu ESC (gaya B2 cyber), peta, Tetapan Game (Display, Graphics, Audio, Controls; FPS
  30/60/90/120), Edit HUD, gaya radar.

### M2: Sistem plugin MALAYCITY
- Clothes + tattoo, ikon nametag (RPC 227, 16 slot), walk style, suara ped, IFP swap (232-234), crime report, nama
  kedai, matikan perlanggaran kenderaan jauh, toggle camera target.

### M3: Voice chat
- SampVoice (`voice_new`) atas OpenAL kita + opus, mikrofon (izin iOS), butang mic, tetapan suara. Tetapan "Voice"
  launcher dihidupkan bila fasa ni lulus.

### M4: Prestasi + visual
- Had (`mc_limits`), jarak LOD (`mc_dfflod`, `mc_distlod`), modloader, `mc_txdimg`, UV anim, air, crash fix GTA
  yang berkaitan SA-MP.

### M5: Lain-lain
- First person (tetapan launcher dihidupkan), emoji chat, cinema (video), AFK bila menu.

## 4. Urutan dan keperluan
- S0 → S1 → S2 → S3 → S4 (asas, ikut arahan user) → S5 (perlu untuk server MALAYCITY sebenar) → S6..S12 → M1..M5.
- S1-S4 diuji di **server ujian** dengan skrip PAWN kecil (server MALAYCITY kick pemain tanpa CEF sebelum S5).
- Risiko utama: input pemain lain (S3), saiz `CWorld::Players` (S2), WKWebView atas game (S4: sentuhan, prestasi),
  sambungan bila iOS gantung app (S1).
