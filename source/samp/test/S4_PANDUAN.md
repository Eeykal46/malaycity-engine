# Panduan uji S4: chat

Server ujian sama dengan S3 (laptop, **samp-server 0.3.7-R2**, WiFi sama, port 7777, NPC `MC_Walker` dengan
`maxnpc 1` + folder `npcmodes`). Gamemode `mc_test` kini fasa **S4**: konsol tulis `phase S4` dan pulau telefon
`MALAYCITY TEST S4` (panduan S2/S3 sebut S2/S3, itu sama sahaja).

Beri user **satu langkah setiap mesej** (tunggu dia kata siap).

Baru dalam S4:
- **Log chat gaya A** (pilihan user 13 Dis 20:33, SA-MP asal): kiri atas, bawah pulau, 9 baris, teks tebal bergaris
  hitam tanpa latar, mesej baru di bawah. Warna ikut server (`{RRGGBB}` dalam teks pun ikut). Nama pemain dalam warna
  pemain. **Ketik teks log = buka bar chat.**
- **Bar chat** (yang sedia ada, kini berfungsi): mesej biasa ke server (chat pemain), `/arahan` ke server, arahan
  client sendiri `/q` `/quit` `/save` `/savepos` `/rs` `/interior` `/rcon` (macam app lama).
- **Papan kekunci iPhone**: bar naik di atas papan kekunci, log chat pindah ke atas dan boleh diskrol (100 mesej
  terakhir) semasa menaip.
- **Gelembung chat** (`SetPlayerChatBubble`): teks atas nametag pemain lain, ikut jarak + masa dari server.
- Huruf cp1252 (é € © ü) betul dalam log chat. Gelembung buat masa ini huruf ASCII sahaja (lain jadi `?`).

Belum ada dalam batch ni: emoji MALAYCITY, `/pm` `/me` dan arahan server MALAYCITY (M1+), suara, ikon AFK.

## Uji S1 + S2 + S3 + S4 sekali (satu sesi server)

Ikut `S3_PANDUAN.md` "Uji S1 + S2 + S3 sekali" macam biasa. Lepas konsol `[TEST S3] done`, terus langkah 5-12 di
bawah (chat). Chat juga boleh dicuba bila-bila masa (contoh semasa skrin pilih kelas).

## Laptop

1. Tutup server kalau sedang jalan. Muat turun artifact **amx** dari run CI "PAWN" terbaru, dapat `amx.zip`. Salin
   `mc_test.amx` ke folder `gamemodes` (ganti yang lama). Folder `npcmodes` sama dengan S3: kalau dah salin dulu, biar.
2. Jalankan `samp-server.exe`. Konsol: `[TEST] MALAYCITY Engine test gamemode, phase S4`, kemudian NPC masuk
   (`[TEST S3] walker MC_Walker spawned (id 0), color 33CCFFFF`).

## iPhone

3. Pasang IPA baru, SA-MP Client **ON**, tekan **MAIN**. Kiri atas bawah pulau keluar log chat, contoh baris biru
   muda `[TEST S1] <nama kau> (id 1) joined, client ...`.
4. Kekal `CLASS 01`, tekan **SPAWN** (urutan S3 jalan sekali, biar). **Ketik teks log chat**: bar chat keluar +
   papan kekunci naik. Bar duduk atas papan kekunci, log chat pindah ke atas skrin.
5. Taip `hello`, tekan hantar (butang anak panah atau Return). Log: `<nama kau>: hello` (nama warna kau, teks putih).
   Konsol: `[TEST S4] OnPlayerText id 1: hello`.
6. Buka bar lagi, taip `/s4`, hantar. Hijau `[TEST S4] /s4 received: the chat test starts`, kemudian setiap 3 s:

   | Langkah | Telefon patut nampak |
   |---|---|
   | 1 | 3 baris: biru muda, merah, hijau (`this line is light blue` / `red` / `green`) |
   | 2 | satu baris: perkataan `blue` biru, `red` merah, `green` hijau, `white` putih |
   | 3 | mesej panjang 140 huruf jadi **2 baris**, tiada yang terpotong |
   | 4 | `cp1252 Café € 5 © über` (tiada tanda `?`) |
   | 5 | `MC_Walker: Hello! Is the S4 chat test working?` (nama biru; `MC_Runner` kalau S3 langkah 3 sedang jalan) |
   | 6 | teks putih `Hello! Is the S4 chat test working?` **atas nametag MC_Walker** selama 15 s (nampak sampai 60 m) |

   Akhir: hijau `[TEST S4] done: now type hello, then /nosuchcommand`. Konsol tulis setiap langkah `(phone: ...)`.
7. Taip `/nosuchcommand`: baris putih `SERVER: Unknown command.`
8. Arahan client (tak ke server, baris kelabu):
   - `/interior` → `Current Interior: 0`
   - `/save rumah cj` → `-> OnFoot position saved`. Fail `SAMP/savedpositions.txt` (app Files > MalayCity > SAMP):
     `AddPlayerClass(skin,x,y,z,sudut,0,0,0,0,0,0); // rumah cj`
   - `/rs rumah cj` → `-> OnFoot position saved`, fail `SAMP/rawpositions.txt`: `x,y,z,sudut ; rumah cj`
9. Semasa menaip: leret log chat ke atas/bawah (mesej lama). Ketik kawasan gelap di luar bar = bar tutup tanpa hantar.
   Butang anak panah atas / bawah dalam bar = mesej yang pernah kau hantar. Butang `/` = tambah `/` di kursor.
10. (Pilihan) `/rcon login <rcon_password dalam server.cfg>`: `SERVER: You are logged in as admin.` + konsol
    `[TEST S4] OnRconLoginAttempt ip ... success 1`.
11. Akhir sekali `/q`: telefon keluar server dan app tutup. Konsol: `[TEST S1] id 1 left, reason 1`.
12. Hantar: `log.txt` telefon (Files > MalayCity), gambar skrin (log chat, bar + papan kekunci, gelembung atas NPC,
    langkah 2 + 4), isi konsol laptop, `savedpositions.txt`.

## Baris log telefon yang dicari

- `chat: [33CCFF] [TEST S1] ... joined, client ...` = mesej server (RPC 93), warna dalam `[RRGGBB]`.
- `chat sent: hello` lepas tu `chat: <nama>: hello` = chat kau ke server dan balik (RPC 101 dua arah).
- `command sent: /s4` = arahan ke server (RPC 50). `chat: [FFFFFF] SERVER: Unknown command.` = arahan tak dikenali.
- `SetPlayerChatBubble: MC_Walker (id 0) "Hello! Is the S4 chat test working?" color FFFFFFFF, 60 m, 15000 ms`
  (RPC 59) dan `chat bubble drawn: "Hello! ..." at N m, screen X,Y` (3 kali pertama) = gelembung dilukis.
- `[MC-IOS] mcui: keyboard N% of the screen` = tinggi papan kekunci dihantar ke bar chat (0% bila tutup).
- `/save on foot model 106 pos ... -> SAMP/savedpositions.txt`, `/rs on foot ... -> SAMP/rawpositions.txt`.
- `/rcon sent (N bytes)` (isi tak dilog: kata laluan).
- `/quit: leaving the server and closing the app` + `[SAMP] /quit: closing the app`.

## Kalau pelik

- Papan kekunci tak naik bila ketik log: ketik kotak teks dalam bar. Hantar baris `keyboard` dari `log.txt` + gambar.
- Log chat tak nampak tapi `log.txt` ada baris `chat:`: masalah paparan mcui, hantar gambar skrin.
- Ketik log tak buka bar: log masih kosong (tiada teks untuk diketik), tunggu mesej server dulu.
- Kamera tak boleh diputar bila jari mula atas teks chat: memang begitu (teks chat = butang buka bar, macam app
  lama). Putar kamera di luar teks.
- Mesej sendiri tak keluar dalam log lepas hantar: cari `chat sent:` (telefon hantar) dan konsol `OnPlayerText`
  (server terima). Ada `chat sent:` tapi tiada `chat: <nama>:` = server tak hantar balik.
- Huruf jadi `?` dalam log chat (bukan gelembung): hantar gambar langkah 4 + baris `chat:` langkah 4.
- `/save` tulis `I can't open the savedpositions.txt file for append.`: hantar `log.txt` (baris `/save: cannot open`).
- Gelembung tak keluar: kau lebih 60 m dari NPC, NPC tak dalam strim (langkah S3 6), atau 15 s dah lepas. Cari
  `SetPlayerChatBubble:` dalam `log.txt`.

## Uji tanpa telefon (CI)

Workflow `SA-MP test` (`.github/workflows/samp_test.yml`), serentak dengan S3: bot `Test_D` taip lewat bar chat
(`samp_test ... say:<teks> cmd:/<arahan> wait:<saat>`, '_' = ruang): `hello from the CI bot`, `/s4`, `/interior`,
`/save CI test`, `/rs CI test`, `/nosuchcommand`, `/rcon login mcrcon4`, kemudian `/q` lepas urutan S3 habis.
Semakan `Test_D`: chat sendiri balik dari server, 3 warna langkah 1, kod warna, mesej panjang, cp1252 `Café € 5 ©
über`, chat dari MC_Walker, gelembung 60 m 15000 ms, `Current Interior: 0`, 2 kali `-> OnFoot position saved`,
`SERVER: Unknown command`, `/rcon sent`, `QUIT app`. Bot `MC_Walker` nampak chat Test_D. Server: OnPlayerText,
`/s4` diterima, langkah 6, done, OnRconLoginAttempt `success 1` (kata laluan rcon CI). Fail `/save` + `/rs` disemak
format (`AddPlayerClass(106,...); // CI test`, `x,y,z,sudut ; CI test`).

Susun atur log chat mcui disemak lawan demo A (`tools/demo/check_chat.py`), gelembung + nametag dari kod teras lawan
demo (`tools/nametag_check/check_bubble.py`).

## Fungsi S4 ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Teras chat (`source/samp/core/chat.cpp`: RPC 93/101/50/59, paket 201, arahan client, cp1252) | siap (CI) | belum build (kod sama) | belum build (kod sama) |
| Log chat gaya A + bar chat mcui (`source/ui/mcui`, `#ch` `#cb`) | siap (semak lawan demo), tunggu uji | belum (WebView) | belum (WebView2) |
| Papan kekunci + kawasan sentuh mcui (`MCUiOverlay.swift`) | siap (build iOS), tunggu uji | belum (lapisan Android) | belum (lapisan PC) |
| Gelembung chat (`nametags.cpp` `bubble_layout`, `game_mobile/nametags_gta.cpp`) | siap (semak lawan demo + build iOS), tunggu uji | belum build (kod sama) | belum (jambatan GTA PC F6) |
| `/save` `/rs` folder data + `/q` tutup app (`mc_samp_platform_data_path`, `mc_samp_platform_quit`) | siap (build iOS), tunggu uji | belum (lapisan Android) | belum (lapisan PC) |
