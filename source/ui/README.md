# source/ui: UI HTML (semua platform)

`launcher/`: launcher tema CYBER (skrin pertama app; `platform/ios/launcher/README.md` ada senarai jambatan `MCNative`).
`mcui/`: UI dalam game, di bawah ni. Satu salinan sahaja untuk iOS, Android dan PC.

`mcui/index.html`: UI HTML dalam game dari app Android MALAYCITY lama (`MALAYCITY_FULL/mobile/app/src/main/assets/mcui`,
disalin 9 Dis 2026, kemudian ditambah untuk client ni). Chat, dialog, senarai pemain, kill feed,
menu ESC, peta, tetapan, Edit HUD, suara, kad menyambung. Dibuka dalam WebView lutsinar atas game (SA-MP OFF: untuk skrin muat sahaja):

| Platform | Lapisan | Status |
|---|---|---|
| iOS | `platform/ios/platform/MCUiOverlay.swift` (WKWebView) | S0: siap (kad menyambung) |
| Android 32/64 | `platform/android/.../game/UiOverlay.java` (WebView) | siap ditulis (F5, 27 Dis) |
| PC | `platform/pc/cpp/mc_pc_ui.cpp` + `platform/pc/webview` (WebView2) | kod siap (P3, 31 Dis) |

Dalam bundle/APK, `mcui/` duduk sebelah `launcher/` (`assets/mcui`, `assets/launcher`): mcui guna fon
`../launcher/media/fonts/share-tech-mono-latin-400-normal.woff2` dan `../launcher/media/logo.png`.

**PC** (`html.pc`: WebView2, atau `?pc=1` dalam pelayar) memuat dua fail lagi: `mcui/pc.css` = susun atur 1 "KLASIK SA-MP" dengan radar atas kiri (pilihan user 31 Dis 2026: chat di sebelah
radar, kotak taip di bawahnya, TAB kotak tengah, kill feed di bawah HUD; tiada butang sentuh), dan `mcui/pc.js` = papan kekunci dan penunjuk tetikus. Halaman PC sentiasa setinggi ~760 piksel.
Semak: `tools/demo/check_pc.py` (kekunci), `tools/layout_check` (semua bentuk skrin PC, termasuk radar dan HUD GTA).

Jambatan (sama semua platform):
- JS -> native: `window.mcNative.send(ev, json)`, `setModal(bool)`, `setHot(x, y, w, h)` (pecahan skrin: kawasan yang
  ambil sentuhan), `setHots(json)`, `showIme()`. `send` sampai ke `mc_ui_receive()` (`source/samp/include/mc_samp.h`), diproses thread game.
  PC sahaja: `setPointer(bool)` (penunjuk tetikus diperlukan walaupun tiada panel terbuka), `takeKeys(bool)` (kotak carian senarai pemain memegang papan kekunci).
- native -> JS: `MC.recv(ev, data)` lewat `mc_ui_send(ev, json)` (disediakan platform).
- Android sahaja: `edges` {l, r, t, b} (takuk, pecahan skrin), `kbh` (tinggi papan kekunci), dan `MC.back()` untuk butang Back
  (`true` = panel ditutup, `false` = tiada panel, tekan jadi ESC game). PC: `MC.back()` untuk ESC, `MC.key('chat' | 'players')` untuk T dan TAB.
- Skrin muat (`mcui/loading.js`, "cip M", pilihan user 27 Dis 2026: tiada tulisan, tiada butang): `ld` `{p: 0..1, to: 0..1, in: saat,
  samp: 0|1}` = bahagian masa muatan yang dah lalu, tanda besar GTA yang seterusnya dan jangkaan saat sampai ke situ (cahaya terus bergerak di antaranya),
  `{wait: 1}` = siap, tunggu server (paling lama 6 saat; `conn` 1 atau `cst` warn/err menutupnya), `{off: 1}` = siap. Dihantar oleh
  `platform/shared/loading/mc_loading.cpp`. Selagi ia terbuka, sentuhan dan Back tak sampai ke game. Semak: `tools/demo/check_loading.py`,
  rakam video: `tools/demo/film_loading.py`.
- mcui hantar `ready` bila siap dimuat; SA-MP balas dengan keadaan sekarang (`conn`, dan `cst` kalau belum bersambung).
- Notis = pulau atas tengah (`#isl`) gaya launcher (salinan `#island.cb` launcher), **semua English**; notis lain, chat
  lain (arahan user 10 Dis 2026). Status sambungan: `cst` `{k: spin|ok|warn|err, t: teks, s: nama server}` (`ok` =
  notis sekejap "Connected · nama"); kad tengah `#cn` tak dipapar lagi. Semak rupa: `tools/demo/check_notices.py`.
- Skrin pilih kelas SA-MP (S2, user pilih demo A2 gaya launcher 10 Dis 2026): native `spawn` `{v: 1, c: kelas 1..n,
  n: bilangan kelas, s: skin atau -1}` / `{v: 0}`. Info kelas dalam pulau (`CLASS 02 / 03 · SKIN 280`), butang gaya A
  `<` `SPAWN` `>` tengah bawah (`#spw`, kawasan sentuh `setHot` = baris butang). Butang → `sp_prev`, `sp_spawn`,
  `sp_next`. Spawn ditolak: `note_srv` `err` "Spawn denied". Semak rupa: `tools/demo/check_spawn.py`.

Fon: `f/tektur900y.ttf` (Tektur Black, Y dibetulkan, lesen OFL: `source/ui/launcher/media/fonts/
OFL_Tektur.txt`). `gtaweap3.ttf` (fon ikon senjata SA-MP, untuk kill feed) **tak masuk repo**: fail game/SA-MP.
Kill feed S9c: teras (`source/samp/core/kill_feed.cpp`) baca fon dari folder data (`SAMP/fonts/gtaweap3.ttf`, atau
`gtaweap3.ttf` di akar folder data, atau `mcui/f/gtaweap3.ttf` kalau build sendiri bundle fail tu), hantar base64
`wfont` sekali lepas `ready`; mcui muat dengan `FontFace('McWeap')` dan jawab `wfont_ok` / `wfont_err`. Tiada fon:
nama senjata pendek. Kill feed: `kill` {k, kc, v, vc, r, me} atau {e:1} (baris kosong); tiada notifikasi pulau
(user 17 Dis 2026). Semak rupa: `tools/demo/check_killfeed.py <folder> [gtaweap3.ttf]`.
