# SA-MP: yang tertinggal dari fasa S0-S9b (semakan 17 Dis 2026)

User minta (17 Dis 11:13): semak semua fasa dari awal lawan SA-MP ori, simpan senarai untuk sambung. Fail ni senarai
kerja tu. Bila satu item siap: tukar status di sini + baris dalam `docs/SENARAI_SAMP.md`, catat dalam `SAMBUNG.md`.

Disemak: `docs/SENARAI_SAMP.md` (semua 154 RPC + 12 paket ada baris), panduan `mc/samp/test/S0-S9_PANDUAN.md`, kod
`mc/samp/core` + `mc/samp/game_mobile`, client lama (`MALAYCITY_FULL`, baca sahaja), sumber GTA.

## Ringkasan

- **Protokol S0-S9b lengkap**: semua RPC + paket fasa ni siap dan lulus CI (kecuali RPC 55 kill feed = S9c, memang
  batch seterusnya). Server nampak client kita macam client SA-MP biasa.
- **Yang tertinggal = sistem dalam game**: pemain lain menyerang kita (tumbuk, roket, senjata kenderaan), beberapa
  tetapan server dari InitGame, dan beberapa visual kecil. Senarai A-C.
- **S1-S9b belum diuji telefon** (keputusan user 16 Dis: uji sekali di hujung). Benda yang perlu disahkan: senarai D.

## A. Penting untuk main lawan orang (batch baru S9d / S9e / S9f)

| # | Item | Sekarang | SA-MP ori | Cadangan |
|---|---|---|---|---|
| A1 | Pemain lain tumbuk / pisau / kayu / katana kita | Ped dia tak menyerang (tiada task tumbuk GTA ikut KEY_FIRE; S5c buat senjata api sahaja). Kita tak cedera. | Ped dia tumbuk betul di skrin kita, rosak dikira di telefon mangsa (TakeDamage). | **S9d**: KEY_FIRE tanpa senjata api = task tumbuk GTA pada ped dia. Rosak lalu pintu #38 yang sedia ada. |
| A2 | Drive-by pemandu (SMG keluar tingkap masa memandu) | Belum hantar + belum papar (S8d = penumpang sahaja). | Ada (`OnPlayerWeaponShot` tak dipanggil untuk pemandu). | **S9d** |
| A3 | Tembakan semula peluru orang lain macam PC | Kita lukis sendiri (jejak, darah, percikan, kaca, bunyi). Tiada: percikan air, kereta kosong yang ditembak orang tak rosak di skrin kita. | GTA tembak semula dari ped dia, titik kena dipaksa (hook). | **S9d**: satu pintu dalam `CWeapon::FireInstantHit` (paksa titik kena), ped dia tembak peluru GTA sebenar. |
| A4 | Server lag compensation mati | Tembakan orang lain tak kena kita (server tak hantar 206). | Ped dia tembak sendiri, mangsa kira kena. | **S9d**, lepas A3 (guna laluan tembakan sebenar yang sama). |
| A5 | Projektil pemain lain: roket, roket pencari haba, bom tangan, gas pemedih, molotov, satchel + detonator, flamethrower, spray, pemadam api | Tiada langsung (ped dia 0 peluru). | Ped dia tembak / baling betul, letupan + api kena kita. | **S9e** |
| A6 | Senjata kenderaan pemain lain: Hunter, Hydra, Rustler, Seasparrow, Rhino, pancutan air bomba / SWAT | Tiada. | Ada (ikut kekunci dalam sync kenderaan). | **S9e** |
| A7 | Carjack: pemain lain rampas kereta yang kita pandu | Belum dibuat / disahkan di telefon mangsa (nota S6). | Dia tarik kita keluar, dia pandu. | **S9f** |

## B. Tetapan server (InitGame / RPC) yang dibaca tapi belum dipakai

| # | Item | Sekarang | SA-MP ori | Cadangan |
|---|---|---|---|---|
| B1 | `EnableZoneNames` | Dibaca, log sahaja. Nama kawasan GTA ikut asal. | Nama kawasan sorok, keluar hanya bila server hidupkan (client lama: skrip `enable_zone_names` lepas spawn). | **S9f** |
| B2 | `AllowInteriorWeapons(0)` | Dibaca, tak dipakai (client lama pun). | Senjata tak boleh guna dalam interior. | **S9f** |
| B3 | `DisableInteriorEnterExits` | Dibaca, log sahaja (client lama pun). | Penanda kuning masuk / keluar bangunan GTA hilang. | **S9f** |
| B4 | `EnableStuntBonusForAll / ForPlayer` (InitGame + RPC 104) | Log sahaja (client lama pun). | Bonus stunt GTA (wang wheelie, dua roda, lompatan stunt) ikut server. Server awam selalu matikan: wang yang naik sendiri boleh dikesan anti-cheat wang. | **S9f** |

Tak perlu buat: `LimitGlobalChatRadius` (server yang tapis chat), wang jatuh bila mati (`SetDeathDropAmount`) dan
instagib (tak berfungsi dalam 0.3.7).

## C. Kecil / visual

| # | Item | Sekarang | Cadangan |
|---|---|---|---|
| C1 | Ikon AFK (jeda) atas nametag pemain yang berhenti hantar sync | Belum. S19 cuma ada arahan `/nametagstatus`. | **S19** (sistem + arahan) |
| C2 | Kepala pemain lain ikut arah kamera dia (head move) | Belum. | **S20** bersama `/headmove` |
| C3 | Fail `chatlog.txt` (log chat SA-MP) | Belum. | **S19** bersama `/timestamp` |
| C4 | Payung terjun pemain lain (objek payung), muncung Hydra / turet Rhino, nitro + hidraulik pemain lain | Belum / belum disemak. | **S9e** |
| C5 | Pelayar server (senarai internet, kegemaran) | Launcher ada query server + medan IP:port. | Pilihan, tanya user. |

## D. Belum disahkan di telefon (masa uji akhir)

- S0: 4 daripada 14 fungsi single player yang dimatikan (kesan roda kenderaan).
- S3: reaksi AI ped pemain lain bila dilanggar.
- S5: pose gari, jetpack pemain lain, objek botol (model 1543 / 1486 / 1546 / 1485 mesti ada dalam data), pose bidik +
  kesan tembak pemain lain.
- S6-S8: kereta pemain lain licin + atas jalan, animasi naik / keluar, heli / kapal terbang / bot, keretapi.
- S9b: jejak + darah + rosak kita dari peluru orang lain (CI uji protokol sahaja, bukan grafik).

Langkah uji penuh: `docs/SAMBUNG.md` langkah 0.

## E. Pembetulan senarai (dibuat 17 Dis)

- `SENARAI_SAMP.md` S19: baris paket 201 RCON + `/rcon` sebenarnya siap dalam S4 (lulus CI), kini ditanda.
- Item A-C ditambah sebagai baris baru dalam `SENARAI_SAMP.md` (S9, S19, S20).

## Susunan cadangan

1. ~~**S9c** kill feed (RPC 55; UI baru: demo gambar dulu)~~ siap 17 Dis (gaya A, `S9_PANDUAN.md`)
2. **S9d** senjata pemain lain 1: A1 tumbuk, A2 drive-by pemandu, A3 tembakan semula + A4 lagcomp mati
3. **S9e** senjata pemain lain 2: A5 projektil, A6 senjata kenderaan, C4
4. **S9f** kecil: B1-B4 tetapan server, A7 carjack
5. **S10-S20** ikut `docs/SAMP_FASA.md` (C1 + C3 dalam S19, C2 dalam S20)
