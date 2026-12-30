# Panduan uji S0: Asas SA-MP (tiada server)

S0 tak sambung ke mana-mana server. Yang diuji: suis SA-MP, game terus masuk dunia SA-MP, fail `SAMP/`, single player
dimatikan, pintu GTA, `ScriptCommand`, UI mcui. Skrip PAWN tak dipakai lagi (`mc_test.pwn` untuk S1).

Platform: **iOS** sahaja buat masa ni (Android dan PC belum ada build; kod SA-MP sama, `docs/SENARAI_SAMP.md`).

## Langkah

1. **Pasang IPA baru.** GitHub > Actions > iOS > run paling atas (hijau) > Artifacts > `MalayCity-ipa`. Pasang dengan
   ESign macam biasa.
2. **Semak suis.** Buka app > ikon gear (Settings) > tab **Game Files** > baris **SA-MP Client** mesti **ON** (merah).
3. **Uji SA-MP ON.** Tekan MAIN. Yang patut jadi:
   - Tiada menu utama GTA dan tiada butang Start Game: skrin muat GTA terus ke dunia.
   - Tiada cutscene intro single player, tiada misi.
   - Atas tengah skrin: `MALAYCITY SA-MP S0 - tiada server lagi - ScriptCommand OK`.
   - Kad MALAYCITY "Menyambung ke server..." dengan tulisan `S0 · tiada server lagi` (UI mcui). Kad ni memang kekal
     sebab S0 belum ada rangkaian.
   - Butang sentuh game masih boleh ditekan walaupun kad tu ada (sentuhan lalu ke game). Cuba jalan sikit.
   - Tempat pemain/kamera ikut skrip `SAMP/main.scm` (sama dengan app Android lama sebelum sambung).
4. **Uji Start Game dihalang.** Buka menu jeda GTA > tekan **Start Game**: tiada apa jadi (game tak mula semula).
   Tekan Resume.
5. **Uji simpanan jeda dihalang.** Tekan butang Home iPhone (app ke belakang), tunggu 5 saat, buka app semula.
6. **Hantar log.** Tutup app (leret ke atas). Buka app **Files** > On My iPhone > MALAYCITY > `log.txt`, hantar ke sini.
7. **Uji SA-MP OFF.** Buka app > Settings > Game Files > **SA-MP Client** OFF > MAIN. Yang patut jadi: menu utama GTA
   keluar macam dulu, Start Game boleh main single player, tiada tulisan SA-MP dan tiada kad MALAYCITY.
8. Pusing suis balik ke **ON** lepas uji.

## Baris log yang dicari (langkah 6)

```
[SAMP] SA-MP client MALAYCITY phase S0: switch ON, player name "..."
[MC-IOS] mcui: transparent WebView installed ...
[SAMP] samp texture database: loaded
[SAMP] archive TEXDB\SAMP.IMG added (slot ...)
[SAMP] archive TEXDB\SAMPCOL.IMG added (slot ...)
[SAMP] main menu: start SA-MP game directly (StartGameScreen::OnNewGameCheck, like the old client)
[SAMP] file data/script/mainV1.scm -> SAMP/main.scm        (dan gta.dat, peds.ide, vehicles.ide, handling.cfg, weapon.dat)
[SAMP] single player disabled: CGangs::Initialise         (dan fungsi lain, sekali setiap satu)
[SAMP] SA-MP world started (first frame of CGame::Process): full map unlocked ...
[SAMP] ScriptCommand 00A0 get_char_coordinates: (...) -> SAME
[SAMP] mcui ready (transparent WebView), sending state: no server
[SAMP] Start Game blocked ...                              (langkah 4)
[SAMP] pause save blocked ...                              (langkah 5)
```

Kalau apa-apa tak sama (contoh skrin hitam, crash, `TIADA`, `BEZA`), hantar log + gambar skrin. Untuk tahu bug SA-MP
atau GTA: ulang dengan suis OFF. Jadi juga bila OFF = bug GTA/port; jadi bila ON sahaja = bug SA-MP
(`docs/PELAN_FASA.md` "Cara asingkan bug").

## Keputusan uji iPhone (9 Dis 2026)

- 14:36: SA-MP ON crash masa muat `SAMP/peds.ide` (stor model ped GTA 278 penuh). Dibaiki: had stor model
  (`source/doors/mc_model_limits.h`).
- 16:11 (ON) + 16:13 (OFF): **lulus**. User: "semua dah ok, cuma ui tu saja bertindih masuk dalam map". Log: fail `SAMP/`
  dialih, 10 daripada 14 fungsi single player dimatikan (4 lagi kesan roda kenderaan, belum ada kenderaan),
  `ScriptCommand ... SAMA`, mcui sedia, simpanan jeda dihalang. Start Game (langkah 4) tak dicuba.
- Dua masalah dibaiki selepas uji tu (tunggu uji bersama build seterusnya):
  1. Kad mcui bertindih dengan menu jeda / peta GTA: lapisan mcui kini disorok bila menu GTA terbuka.
  2. Mod SA-MP guna cache muat GTA mod OFF (`models/MINFO.BIN`, `CINFO.BIN`), jadi ~1550 model SA-MP dalam `samp.img`
     tak didaftar (~1000 baris `Too many objects without modelinfo structures`). Kini ON guna cache sendiri
     (`mc_cache/samp_minfo.bin`, `samp_cinfo.bin`) dan cache dibuang bila fail data berubah.

## Uji pembaikan (build selepas 9 Dis 16:15)

1. Pasang IPA baru, SA-MP **ON**, tekan MAIN. Kali pertama muat lambat sikit (cache dibina semula sekali).
2. Dalam game, buka menu jeda GTA (peta). Kad MALAYCITY patut **hilang**. Tekan Resume: kad keluar balik.
3. Tutup app, buka lagi, MAIN sekali lagi (SA-MP ON). Muat patut laju macam biasa.
4. Hantar `log.txt`.

Baris log yang dicari:

```
GTA load cache (SA-MP ON, ...): data stamp not present yet (... files), 0 cache files removed, GTA rebuilds ...   (kali pertama)
file read MODELS\MINFO.BIN (cache SA-MP: mc_cache/samp_minfo.bin) -> MISSING                                 (kali pertama)
file write MODELS\MINFO.BIN (cache SA-MP: mc_cache/samp_minfo.bin) -> Documents/ (fopen)
[SAMP] GTA menu opened: mcui hidden
[SAMP] GTA menu closed: mcui shown
GTA load cache (SA-MP ON, ...): data stamp unchanged (... files), cache kept                                  (kali kedua)
file read MODELS\MINFO.BIN (cache SA-MP: mc_cache/samp_minfo.bin) -> mc_cache/samp_minfo.bin                 (kali kedua)
```

Baris `Too many objects without modelinfo structures` patut tiada (atau jauh kurang). Mod OFF pun bina cache sendiri
semula sekali (`cache muat GTA (SA-MP OFF, ...)`).
