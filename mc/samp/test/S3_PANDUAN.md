# Panduan uji S3: jalan kaki + pemain lain

Server ujian sama dengan S1/S2 (laptop, **samp-server 0.3.7-R2**, WiFi sama, port 7777). Baru dalam S3: satu **NPC**
bernama `MC_Walker` (pemain palsu server, `samp-npc.exe`) jalan ulang-alik di jalan depan rumah CJ. Telefon patut
nampak dia sebagai pemain lain: muncul, berjalan, berlari, blip di radar. Lepas spawn **CLASS 01** (Grove) skrip
jalankan **langkah S3 1-12 sendiri setiap 5 saat**; konsol laptop tulis `[TEST S3] step N: ... (phone: ...)`.

Beri user **satu langkah setiap mesej** (tunggu dia kata siap).

Belum ada dalam batch ni: **nametag + bar nyawa** atas kepala (tunggu user pilih gaya demo A/B/C), pemain lain lompat /
tunduk / pegang senjata (S5, S9), kenderaan (S6), chat (S4). Langkah nama / pasukan / nametag (3-4) cuma nampak dalam
log telefon buat masa ni.

## Laptop

1. Tutup server kalau sedang jalan. Muat turun artifact **amx** dari run CI "PAWN" terbaru, dapat `amx.zip`. Dalamnya:
   `mc_test.amx` dan folder `npcmodes` (`mc_walk.amx` + `recordings\mc_walk.rec`). Salin `mc_test.amx` ke folder
   `gamemodes` server (ganti yang lama). Salin folder `npcmodes` ke folder server (gabung dengan folder `npcmodes`
   sedia ada; fail lain dalamnya biar).
2. Buka `server.cfg`, tambah satu baris `maxnpc 1` (kalau sudah ada `maxnpc 0`, tukar jadi `1`). Baris lain kekal
   (`gamemode0 mc_test 1`, `port 7777`, `query 1`). Pastikan `samp-npc.exe` ada sebelah `samp-server.exe` (memang ada
   dalam zip samp-server 0.3.7).
3. Jalankan `samp-server.exe`. Konsol:
   - `[TEST] MALAYCITY Engine test gamemode, phase S3`
   - `[TEST S3] ConnectNPC MC_Walker (npcmodes/mc_walk.amx + npcmodes/recordings/mc_walk.rec)`
   - beberapa saat kemudian baris `[npc:join] MC_Walker ...`, `[TEST S3] walker MC_Walker joined (id 0, NPC)`,
     `[TEST S3] walker MC_Walker spawned (id 0), color 33CCFFFF`.

## iPhone

4. Pasang IPA baru, SA-MP Client **ON**, tekan **MAIN**. Skrin muat → skrin pilih kelas (sama macam S2). Pulau
   `CONNECTED · MALAYCITY TEST S3`, lepas tu `CLASS 01 / 03 · SKIN 106`. Telefon kini **id 1** (NPC id 0).
5. **Jangan tekan `>`.** Kekal `CLASS 01`, tekan **SPAWN**. Watak baju hijau di depan rumah CJ. Konsol:
   `[TEST S3] test sequence started: step 1 in 5 s`.
   - Di jalan depan rumah: **pemain lain** (baju hijau, skin 106) jalan perlahan ke timur ~15 s, berhenti, pusing,
     **lari** balik ke barat, berhenti, ulang (satu pusingan ~25 s).
   - Radar: blip **biru** ikut dia.
   - Kalau kau jalan jauh dia hilang (luar jarak strim server), datang balik dia muncul semula.
6. Jangan tekan apa-apa, tengok telefon. Setiap 5 s (ikut konsol):

   | Langkah | Telefon patut nampak |
   |---|---|
   | 1 | siang (jam 12). Konsol tulis kedudukan NPC + `streamed for you 1` |
   | 2 | blip NPC jadi **merah** |
   | 3 | (log sahaja) pasukan NPC 5 + nama jadi `MC_Runner` |
   | 4 | (log sahaja) nama balik `MC_Walker` + nametag NPC disorok untuk kau |
   | 5 | nametag ditunjuk semula (log) + NPC jadi **Ballas baju ungu** (102) |
   | 6 | NPC + blip **hilang** (kau dihantar ke dunia maya 1) |
   | 7 | NPC **muncul semula** baju ungu (dunia maya 0) |
   | 8 | blip NPC **hilang** (warna alfa 0), NPC masih nampak |
   | 9 | blip **biru** balik + NPC baju hijau semula |
   | 10 | konsol: kedudukan kau + `money N` (= wang di HUD) + `drunk 0`. **Sekarang jalan + lari keliling** |
   | 11-12 | konsol ikut kedudukan kau (nombor berubah bila kau bergerak) |

   Lepas langkah 12 konsol: `[TEST S3] done: id 1, all S3 steps sent by the server`.
7. Jalan dekat NPC dan langgar dia: dia tak cedera (cedera + mati pemain lain ikut server = S9) dan patut kekal ikut
   laluan rakaman. Kalau dia jatuh, lari atau mengelak, tulis dalam laporan (reaksi AI GTA yang belum ditutup).
8. Hantar: `log.txt` telefon (Files > MalayCity), rakaman skrin atau gambar (NPC jalan, NPC lari, blip merah, baju
   ungu), isi konsol laptop.

## Baris log telefon yang dicari

- `StreamIn: MC_Walker (id 0) skin 106 at (...)` = server hantar NPC ke telefon; ped dicipta (kalau
  `(ped NOT created)`: skin gagal dimuat).
- `on-foot sync from MC_Walker (id 0): pos (...)` = paket 207 NPC sampai.
- `on-foot sync: first packet sent, pos (...), rate N ms` = telefon mula hantar kedudukan sendiri (sekali).
- `stats: money N, drunk level 0 (packet 205)` = paket wang + mabuk (sekali).
- `SetPlayerColor: MC_Walker (id 0) FF3355FF`, `SetPlayerTeam: ... team 5`, `SetPlayerName: id 0 "MC_Walker" ->
  "MC_Runner"`, `ShowPlayerNameTagForPlayer: ... hidden` / `shown`, `SetPlayerSkin id 0 skin 102: other player`,
  `StreamOut: MC_Walker (id 0), N on-foot syncs received` (langkah 6) dan `StreamIn: MC_Walker` kali kedua (langkah 7).
  Server 0.3.7 tak hantar dunia maya ke client (RPC 48 untuk 0.3.DL sahaja): kesannya cuma StreamOut / StreamIn.
- `MarkersSync: N players, M blips outside stream` (2 kali pertama sahaja) = blip pemain luar strim (paket 208).

## Kalau pelik

- Konsol `[TEST S3] maxnpc 0: no NPC walker`: `server.cfg` belum ada `maxnpc 1` (langkah 2), server mesti dimula
  semula.
- Konsol tiada `[npc:join]`: `samp-npc.exe` tiada, atau `server.cfg` ada baris `bind` (NPC sambung ke 127.0.0.1;
  buang baris `bind`). Folder salah: mesti `npcmodes\mc_walk.amx` dan `npcmodes\recordings\mc_walk.rec`.
- NPC masuk tapi tak bergerak (konsol langkah 1 kedudukan sama setiap kali): fail `.rec` tak dijumpai NPC; semak nama
  folder `recordings`.
- Telefon tunggu NPC (`[TEST S3] waiting for the walker ...` 6 kali): langkah 1-9 dilangkau, langkah 10-12 tetap uji
  sync telefon.
- NPC melompat-lompat ke depan (bukan jalan licin): ped ketinggalan lebih 4 m lalu dipindah terus. Hantar rakaman
  skrin + log (baris `StreamIn` / `on-foot sync from`).
- NPC berdiri tapi meluncur / menghadap salah arah: hantar rakaman skrin (arah dari quaternion sync).
- Konsol langkah 10-12 kedudukan tak berubah walaupun kau jalan: sync telefon tak sampai; cari `on-foot sync: first
  packet sent` dalam `log.txt`.

## Uji tanpa telefon (CI)

Workflow `SA-MP test` (`.github/workflows/samp_test.yml`) lepas S1 + S2: bot `MC_Walker` (`samp_test ... bot_spawn
walk`, game palsu jalan bulatan 3 m, ganti NPC) dan bot `Test_D` (`bot_spawn`, CLASS 01 = urutan S3). Semakan
`Test_D`: StreamIn + sync on-foot MC_Walker, ped palsu dicipta + bergerak, warna FF3355FF, pasukan 5, nama MC_Runner
dan balik, nametag sorok + tunjuk, skin 102 (pemain lain), dunia maya 1 → StreamOut → 0 → StreamIn kali kedua, blip
alfa 0, skin 106, sync + stats sendiri dihantar. Server: walker dikenal, urutan S3 habis, langkah 10 `money 500`
(wang game palsu, bukti paket 205 sampai).

## Fungsi S3 ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Teras S3 (`mc/samp/core/remote_players.cpp`, hantar 207/205 dalam `local_player.cpp`) | siap (CI) | belum build (kod sama) | belum build (kod sama) |
| Ped pemain lain + blip + sync sendiri (`mc/samp/game_mobile/remote_gta.cpp`) | siap (semak arm64 + build iOS), tunggu uji | belum build (kod sama) | belum (jambatan GTA PC F6) |
| Nametag + bar nyawa | belum (tunggu pilihan gaya A/B/C) | belum | belum |
