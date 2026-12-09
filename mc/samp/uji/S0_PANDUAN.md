# Panduan uji S0: Asas SA-MP (tiada server)

S0 tak sambung ke mana-mana server. Yang diuji: suis SA-MP, game terus masuk dunia SA-MP, fail `SAMP/`, single player
dimatikan, pintu GTA, `ScriptCommand`, UI mcui. Skrip PAWN tak dipakai lagi (`mc_uji.pwn` untuk S1).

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
[SAMP] client SA-MP MALAYCITY fasa S0: suis ON, nama pemain "..."
[MC-IOS] mcui: WebView lutsinar dipasang ...
[SAMP] pangkalan tekstur samp: dimuat
[SAMP] arkib TEXDB\SAMP.IMG ditambah (slot ...)
[SAMP] arkib TEXDB\SAMPCOL.IMG ditambah (slot ...)
[SAMP] menu utama: terus mula game SA-MP (StartGameScreen::OnNewGameCheck, macam client lama)
[SAMP] fail data/script/mainV1.scm -> SAMP/main.scm        (dan gta.dat, peds.ide, vehicles.ide, handling.cfg, weapon.dat)
[SAMP] single player dimatikan: CGangs::Initialise         (dan fungsi lain, sekali setiap satu)
[SAMP] dunia SA-MP mula (frame pertama CGame::Process): peta dibuka penuh ...
[SAMP] ScriptCommand 00A0 get_char_coordinates: (...) -> SAMA
[SAMP] mcui sedia (WebView lutsinar), hantar keadaan: belum sambung
[SAMP] Start Game dihalang ...                             (langkah 4)
[SAMP] simpanan jeda dihalang ...                          (langkah 5)
```

Kalau apa-apa tak sama (contoh skrin hitam, crash, `TIADA`, `BEZA`), hantar log + gambar skrin. Untuk tahu bug SA-MP
atau GTA: ulang dengan suis OFF. Jadi juga bila OFF = bug GTA/port; jadi bila ON sahaja = bug SA-MP
(`docs/PELAN_FASA.md` "Cara asingkan bug").
