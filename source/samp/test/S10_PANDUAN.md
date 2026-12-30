# Panduan uji S10: dialog + senarai pemain

Keputusan user 16 Dis: uji telefon sekali di hujung (server SA-MP awam besar); panduan ni untuk ujian akhir + rujukan.
Server ujian laptop (`mc_test`): konsol `phase S10`, notis masuk `CONNECTED · MALAYCITY TEST S10`.

## S10: dialog SA-MP + senarai pemain (17 Dis 2026)

UI dipilih user dari demo (`tools/demo/demo_dialog.py`, gambar dialog_A.png .. dialog_E.png): **gaya B "bingkai
launcher"** untuk dialog dan senarai pemain (23:10). Lepas tu (23:22) butang tetapan game / susun HUD / suara dibuang
dari senarai pemain (tinggal carian + X), dan (23:23) pulau notifikasi **tidak lagi tunjuk bilangan pemain**: pulau
keluar untuk notifikasi sahaja (sambungan, wang, wanted, "Car jacked!" ...). Senarai pemain dibuka dengan butang **TAB**
panel kekunci; bilangan ada dalam cip `N ONLINE` di kepala senarai.

| Benda | R5 (PC) | Client Android lama | Kita (S10) |
|---|---|---|---|
| ShowPlayerDialog (RPC 61) | 6 gaya: MSGBOX, INPUT, LIST, PASSWORD, TABLIST, TABLIST_HEADERS; kod warna `{RRGGBB}`, `\n`, `\t` | sama (mcui gaya A, Java sandaran) | sama, mcui gaya B. Teks maks 4096, tajuk / butang sampai 255. Gaya tak dikenali = kotak mesej (macam client lama) |
| Tutup dialog dari server | `ShowPlayerDialog(playerid, -1, ...)` / HidePlayerDialog | sama | sama (log `dialog N hidden by the server`) |
| Jawapan (RPC 62) | butang 1 / 0, item, teks | sama, teks maks 128 | ikut open.mp docs "Dialog Styles": kotak mesej = item -1 teks kosong; input / kata laluan = item -1 + teks ditaip (butang kanan pun hantar teks); senarai = item dipilih + teks item **tanpa kod warna**; TABLIST = lajur pertama; TABLIST_HEADERS = baris pertama tajuk (bukan item). Teras kira teks item dari teks dialog asal (tepat ikut server). Teks input maks 128 |
| Kata laluan | tidak dicetak | - | log tulis `text hidden (password, N chars)`, kata laluan tak pernah masuk log |
| Senarai pemain | TAB: pemain sendiri dulu, pemain lain ikut id, **NPC tak dipapar**, skor + ping (RPC 155 setiap 3 s) | NPC dipapar dengan tag BOT | ikut R5: NPC tak dipapar (bilangan pun tanpa NPC) |
| Ketik pemain (RPC 23) | klik baris = OnPlayerClickPlayer sumber 0 | sama | sama (diri sendiri pun boleh, NPC tidak) |

- Butang Kembali Android = butang kanan (macam ESC di PC). Ketik baris yang sudah dipilih sekali lagi = butang kiri
  (macam klik dua kali di PC).
- iPhone: dialog input / kata laluan: **ketik kotak input** untuk keluarkan papan kekunci (iOS tak benarkan papan
  kekunci keluar sendiri). Bila papan kekunci keluar, dialog naik ke atas (dipadatkan, 2 baris teks pertama masih
  nampak).
- Dialog terbuka masa putus sambungan / gmx = ditutup (server mula semula tak tunggu jawapan lama).
- Log telefon: `ShowDialog: id N, style S NAMA, title "...", buttons "..." / "...", text N chars, N items/lines`,
  `DialogResponse: dialog N (GAYA), button B, item I, text "..." (N bytes), RPC 62 sent`, `ShowDialog id -1: dialog N
  hidden by the server`, `ClickPlayer: NAMA (id N) tapped in the player list, source 0 (scoreboard), RPC 23 sent`.

### Uji (`/s10`, lepas S9k)

Boleh dengan telefon seorang (NPC laptop tak perlu buat apa-apa). Taip `/s10`. Hijau `[TEST S10] /s10 received: the
dialog + player list test starts`. Setiap langkah tunggu jawapan kau sampai 30 s (tak jawab = langkah seterusnya).

| Langkah | Telefon patut nampak | Kau buat |
|---|---|---|
| 1 | dialog `S10 MESSAGE` (bingkai merah sudut potong): `Line one`, baris kedua biru selepas jarak tab | tekan **OK** |
| 2 | dialog input `S10 INPUT` | ketik kotak, taip `hello MALAYCITY`, tekan **SEND** |
| 3 | senarai 4 item, `Item B` merah | pilih **Item B**, tekan **PICK** |
| 4 | dialog kata laluan (titik-titik, butang mata tunjuk teks) | taip `secret12`, tekan **QUIT** (butang kanan) |
| 5 | jadual 3 lajur (Deagle / Sawnoff merah / Pistol) | pilih **Sawnoff**, tekan **BUY** |
| 6 | jadual dengan tajuk lajur VEHICLE / PRICE (mono kecil) | pilih **Sultan**, tekan **BUY** |
| 7 | dialog `S10 HIDE` | **jangan tekan apa-apa**: server tutup sendiri lepas 3 s |
| 8 | dialog hilang sendiri | - |
| 9 | mesej `step 9` | tekan **TAB**, ketik nama kau sendiri (NPC MC_Walker tak ada dalam senarai, macam SA-MP PC) |

Setiap jawapan: mesej hijau `[TEST S10] dialog N answered: button B, item I, text "..."`. Langkah 9: hijau `[TEST S10]
you tapped NAMA (id N) in the player list (source 0)`. Akhir: hijau `[TEST S10] done`.

Konsol laptop patut tunjuk (id kau ganti N):
- `[TEST S10] OnDialogResponse id N: dialog 1001, response 1, listitem -1, inputtext "" (0)`
- `... dialog 1002, response 1, listitem -1, inputtext "hello MALAYCITY" (15)`
- `... dialog 1003, response 1, listitem 1, inputtext "Item B" (6)` (tanpa `{FF2E4D}`)
- `... dialog 1004, response 0, listitem -1, inputtext "secret12" (8)`
- `... dialog 1005, response 1, listitem 1, inputtext "Sawnoff" (7)`
- `... dialog 1006, response 1, listitem 1, inputtext "Sultan" (6)`
- **tiada** baris untuk dialog 1007
- `[TEST S10] OnPlayerClickPlayer: NAMA (id N) clicked NAMA (id N), source 0`

Ujian akhir server awam: dialog daftar / log masuk (kata laluan), menu senarai (kedai, teleport, kerja), jadual
bertajuk; kod warna dalam tajuk / teks; tekan TAB = senarai pemain penuh (tanpa bot NPC) dengan skor + ping yang
berubah; ketik pemain (server yang guna OnPlayerClickPlayer, contoh buka profil / PM).

Kalau pelik: dialog tak keluar (log tiada `ShowDialog:`, hantar log); jawapan tak sampai server (log `DialogResponse ...
ignored` = sebab tertulis, hantar log); item senarai salah (banding `item I` dengan baris yang kau pilih, hantar gambar +
log); senarai pemain kosong (`Loading...` lama = RPC 155 tak dijawab, hantar log).

### CI

Test_D taip `/s10`: bot jawab setiap dialog macam mcui (`dlg:<butang>:<item>:<teks>` = `dlg_resp` [id, butang, item,
teks]), teras hantar RPC 62; server open.mp cetak OnDialogResponse dengan teks tepat (Item B / Sawnoff / Sultan tanpa
kod warna, secret12 dengan butang 0). JSON "UI dlg" dengan `\n` + `\t` disemak. Dialog 1007 disorok server (`UI
dlg_hide`), jawapan basi bot untuk 1007 diabaikan teras (server tiada OnDialogResponse 1007). Bot ketik MC_Walker
(`click:MC_Walker` = `sb_click`): RPC 23, server OnPlayerClickPlayer sumber 0. Ujian unit sementara (/tmp) dengan RakNet
sebenar: 6 gaya, sorok, gaya tak dikenali, id salah, potong 128, putus sambungan, klik NPC / diri sendiri / id luar.
Rupa mcui: `tools/demo/check_dialog.py` (mcui sebenar = demo B, beza piksel 0.000).

### Fungsi S10 ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Dialog SA-MP 6 gaya + jawapan + sorok (`dialogs.cpp`, mcui `#dl` gaya B) | siap (CI 11c71b8), tunggu uji akhir | belum build (kod sama, mcui sama) | belum (UI PC F6) |
| Senarai pemain gaya B tanpa NPC + ketik pemain RPC 23 (`network.cpp`, `dialogs.cpp`, mcui `#sb`) | siap (CI 11c71b8), tunggu uji akhir | belum build (kod sama) | belum (F6) |
| Pulau notifikasi tanpa bilangan pemain (mcui `island()`) | siap (CI 11c71b8), tunggu uji akhir | belum build (mcui sama) | belum (F6) |
