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

## A. Penting untuk main lawan orang (batch baru S9d / S9e / S9f / S9g / S9h)

| # | Item | Sekarang | SA-MP ori | Cadangan |
|---|---|---|---|---|
| A1 | Pemain lain tumbuk / pisau / kayu / katana kita | Ped dia tak menyerang (tiada task tumbuk GTA ikut KEY_FIRE; S5c buat senjata api sahaja). Kita tak cedera. | Ped dia tumbuk betul di skrin kita, rosak dikira di telefon mangsa (TakeDamage). | **Siap S9d (17 Dis)**: KEY_FIRE baru ditekan = CTaskSimpleFight pada ped dia (dikawal setiap frame), rosak lalu pintu #38. |
| A2 | Drive-by pemandu (SMG keluar tingkap masa memandu) | Belum hantar + belum papar (S8d = penumpang sahaja). | Ada (`OnPlayerWeaponShot` tak dipanggil untuk pemandu). | **Siap S9d (17 Dis)**: hantar LOOK_LEFT / RIGHT + FIRE dalam 200; papar animasi + peluru GTA sebenar. |
| A3 | Tembakan semula peluru orang lain macam PC | Kita lukis sendiri (jejak, darah, percikan, kaca, bunyi). Tiada: percikan air, kereta kosong yang ditembak orang tak rosak di skrin kita. | GTA tembak semula dari ped dia, titik kena dipaksa (hook). | **Siap S9e (17 Dis)**: pintu #40 dalam `CWeapon::FireInstantHit` buat garis macam hook PC (titik x 2 - asal), ped dia tembak peluru GTA sebenar (jejak, darah, tayar, rosak kenderaan, air, pelet). |
| A4 | Server lag compensation mati | Tembakan orang lain tak kena kita (server tak hantar 206). | Ped dia tembak sendiri, mangsa kira kena. | **Siap S9e (17 Dis)**: lag compensation 0 dari InitGame = setiap tembakan S5c / S8d jadi peluru GTA ke titik bidik dia, kena kita = TakeDamage. |
| A5 | Projektil pemain lain: roket, roket pencari haba, bom tangan, gas pemedih, molotov, satchel + detonator, flamethrower, spray, pemadam api | Tiada langsung (ped dia 0 peluru). | Ped dia tembak / baling betul, letupan + api kena kita. | **Siap S9f (17 Dis)**: `projectile_gta.cpp`, roket pada masa tembak animasi, task baling GTA ikut KEY_FIRE, satchel dia sahaja meletup (pintu #41), api / sembur `FireAreaEffect` setiap frame. |
| A6 | Senjata kenderaan pemain lain: Hunter, Hydra, Rustler, Seasparrow, Rhino, pancutan air bomba / SWAT | Tiada. | Ada (ikut kekunci dalam sync kenderaan). | **S9g** (S9f asal dipecah dua: A5 dulu) |
| A7 | Carjack: pemain lain rampas kereta yang kita pandu | Belum dibuat / disahkan di telefon mangsa (nota S6). | Dia tarik kita keluar, dia pandu. | **S9h** |

## B. Tetapan server (InitGame / RPC) yang dibaca tapi belum dipakai

| # | Item | Sekarang | SA-MP ori | Cadangan |
|---|---|---|---|---|
| B1 | `EnableZoneNames` | Dibaca, log sahaja. Nama kawasan GTA ikut asal. | Nama kawasan sorok, keluar hanya bila server hidupkan (client lama: skrip `enable_zone_names` lepas spawn). | **S9h** |
| B2 | `AllowInteriorWeapons(0)` | Dibaca, tak dipakai (client lama pun). | Senjata tak boleh guna dalam interior. | **S9h** |
| B3 | `DisableInteriorEnterExits` | Dibaca, log sahaja (client lama pun). | Penanda kuning masuk / keluar bangunan GTA hilang. | **S9h** |
| B4 | `EnableStuntBonusForAll / ForPlayer` (InitGame + RPC 104) | Log sahaja (client lama pun). | Bonus stunt GTA (wang wheelie, dua roda, lompatan stunt) ikut server. Server awam selalu matikan: wang yang naik sendiri boleh dikesan anti-cheat wang. | **S9h** |

Tak perlu buat: `LimitGlobalChatRadius` (server yang tapis chat), wang jatuh bila mati (`SetDeathDropAmount`) dan
instagib (tak berfungsi dalam 0.3.7).

## C. Kecil / visual

| # | Item | Sekarang | Cadangan |
|---|---|---|---|
| C1 | Ikon AFK (jeda) atas nametag pemain yang berhenti hantar sync | Belum. S19 cuma ada arahan `/nametagstatus`. | **S19** (sistem + arahan) |
| C2 | Kepala pemain lain ikut arah kamera dia (head move) | Belum. | **S20** bersama `/headmove` |
| C3 | Fail `chatlog.txt` (log chat SA-MP) | Belum. | **S19** bersama `/timestamp` |
| C4 | Payung terjun pemain lain (objek payung), muncung Hydra / turet Rhino, nitro + hidraulik pemain lain | Belum / belum disemak. | **S9g** |
| C5 | Pelayar server (senarai internet, kegemaran) | Launcher ada query server + medan IP:port. | Pilihan, tanya user. |

## D. Belum disahkan di telefon (masa uji akhir)

- S0: 4 daripada 14 fungsi single player yang dimatikan (kesan roda kenderaan).
- S3: reaksi AI ped pemain lain bila dilanggar.
- S5: pose gari, jetpack pemain lain, objek botol (model 1543 / 1486 / 1546 / 1485 mesti ada dalam data), pose bidik +
  kesan tembak pemain lain.
- S6-S8: kereta pemain lain licin + atas jalan, animasi naik / keluar, heli / kapal terbang / bot, keretapi.
- S9b + S9e: peluru orang lain = peluru GTA (jejak, darah, rosak kita + kenderaan; CI uji protokol sahaja, bukan
  grafik), lag compensation mati (perlu server `lagcompmode 0`).

Langkah uji penuh: `docs/SAMBUNG.md` langkah 0.

## E. Pembetulan senarai (dibuat 17 Dis)

- `SENARAI_SAMP.md` S19: baris paket 201 RCON + `/rcon` sebenarnya siap dalam S4 (lulus CI), kini ditanda.
- Item A-C ditambah sebagai baris baru dalam `SENARAI_SAMP.md` (S9, S19, S20).

## Susunan cadangan

1. ~~**S9c** kill feed (RPC 55; UI baru: demo gambar dulu)~~ siap 17 Dis (gaya A, `S9_PANDUAN.md`)
2. ~~**S9d** senjata pemain lain 1: A1 tumbuk, A2 drive-by pemandu~~ siap 17 Dis (`S9_PANDUAN.md` bahagian S9d).
   S9d asal (A1-A4) dipecah dua ikut peraturan user (kerja separuh-separuh): A3 + A4 jadi S9e.
3. ~~**S9e** senjata pemain lain 2: A3 tembakan semula macam PC + A4 lagcomp mati~~ siap 17 Dis (`S9_PANDUAN.md`
   bahagian S9e, pintu #40)
4. ~~**S9f** senjata pemain lain 3: A5 projektil~~ siap 17 Dis (`S9_PANDUAN.md` bahagian S9f, pintu #41). S9f asal
   (A5 + A6 + C4) dipecah dua ikut peraturan kerja separuh-separuh: A6 + C4 jadi S9g.
5. **S9g** senjata pemain lain 4: A6 senjata kenderaan, C4 (payung terjun, muncung Hydra, turet, nitro, hidraulik)
6. **S9h** kecil: B1-B4 tetapan server, A7 carjack
7. **S10-S20** ikut `docs/SAMP_FASA.md` (C1 + C3 dalam S19, C2 dalam S20)
