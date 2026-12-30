# S18 Aktor + menu server (23 Dis 2026)

**Aktor** (CreateActor) = orang yang server letak dalam dunia: penjaga kedai, orang duduk, mayat, penari kelab.
**Menu server** (CreateMenu) = senarai pilihan lama SA-MP: kedai kereta, teleport, senjata. Rupa menu = gaya **B** pilihan kau
(bingkai launcher, sama keluarga dengan dialog S10).

Kod: teras `source/samp/core/actors.cpp`, `menus.cpp`, jambatan `source/samp/game_mobile/actor_gta.cpp`, mcui `#mn` dalam
`source/ui/mcui/index.html`, pintu baru #145 (`CPed::IsPointerValid`: GTA anggap ped nombor 140 ke atas tak sah walaupun kolamnya 240).
Rosak aktor lewat pintu #38 yang sedia ada, aktor kebal dipulihkan lewat pintu #46.

## Banding

| Benda | SA-MP PC | Client Android lama | Kita (S18) |
|---|---|---|---|
| Aktor berdiri | ped GTA tanpa akal: tak lari, tak lawan, tembakan kepala tak bunuh terus | sama | macam PC |
| Aktor kebal (lalai dalam 0.3.7) | peluru, api, letupan, pukulan tak jadi; orang tak boleh tolak dia, kereta boleh anjak sikit | 5 kebal GTA sahaja, boleh ditolak | macam PC, dan kereta pun tak boleh anjak: dia tepat di tempat server |
| Tembak / tumbuk aktor biasa | server terima rosak penuh GTA (Colt 45 = 25, Desert Eagle = 140 setiap peluru), nyawa hanya server yang tukar | rosak didarab 0.33 (server terima satu pertiga) | macam PC |
| SetActorHealth 0 | dia jatuh mati, kepala tak pecah | nombor ditulis sahaja | macam PC. Nyawa baru lepas mati tak hidupkan dia (PC sama) |
| Animasi aktor | berulang sampai server henti; pustaka SEX ditolak | sama | sama, dan animasi terakhir diingat kalau aktor lewat dicipta |
| Lantai belum ada (kawasan jauh, objek peta server) | dia jatuh tembus | dia jatuh tembus | digantung di tempatnya sampai lantai ada; kalau terjatuh dulu, diletak balik |
| Terlalu ramai orang di satu tempat | kolam GTA 240 orang | aktor yang tak muat hilang terus | kolam 240 orang; aktor yang tak muat menunggu, muncul bila ada tempat |
| GetPlayerTargetActor, GetPlayerCameraTargetActor | ada | ada | ada |
| Rupa menu | teks GTA di tempat yang skrip tentukan | panel mcui di tengah skrin | panel gaya B di kiri atas. Kedudukan + lebar dari skrip tak dipakai |
| Pilih dalam menu | anak panah + Space, keluar = Enter | ketik, ketik lagi | ketik = tanda, ketik lagi atau SELECT = pilih, EXIT = keluar |
| Jalan semasa menu terbuka | boleh (kalau skrip tak bekukan) | tak boleh: menu ambil semua sentuhan | boleh: panel sahaja yang ambil sentuhan, joystick + kamera bebas |
| Baris dimatikan (DisableMenuRow) | kelabu | kelabu | kelabu, tak boleh ditanda |
| Menu dimatikan (DisableMenu) | baca + keluar sahaja | baca + keluar sahaja | sama, tiada butang SELECT |
| Warna `~r~` `~g~` dalam teks menu | ada | dibuang, satu warna | ada (dicerahkan sikit supaya nampak atas panel gelap) |
| Skrip hantar lebih 12 baris | semua baris hilang | 12 baris pertama | macam PC |

Log telefon: `ShowActor: id N skin N at (...) angle N, health N, invulnerable`, `HideActor: id N, N left`,
`ApplyActorAnimation actor N ...`, `SetActorPos / SetActorFacingAngle / SetActorHealth: id N ...`,
`GiveDamage to actor N: 25.00, weapon 24, body part 3 (RPC 177 sent)`, `actor N: no ground below (...) yet, kept in place`,
`actor N: fell 1.2 m before its floor was there, put back`, `InitMenu: menu N "Tajuk", 2 columns, 6 rows`, `ShowMenu: menu N`,
`menu N: row 2 "Sultan" picked, RPC 132 sent`, `menu N: exit, RPC 140 sent`, `HideMenu: menu N, menu N hidden`.

## Uji (`/s18`)

Taip `/s18` (~50 saat + masa kau pilih menu; setiap menu tunggu paling lama 60 saat).

| Langkah | Patut nampak |
|---|---|
| 1 | lima orang di depan (utara): pengawal silang tangan, lelaki baju hijau membelakangkan kau, penari, orang duduk, mayat |
| 2 | lelaki hijau pusing sendiri menghadap kau; pengawal pindah dekat sikit |
| 3 | **kau cuba** (kau dapat Colt 45): tembak lelaki hijau 3 kali, chat tulis nyawa dia turun 25 setiap peluru (yang ke-4 = mati). Tembak + langgar pengawal: tak jadi apa, tak bergerak |
| 4 | lelaki hijau jatuh mati, kepala masih ada |
| 5 | penari berhenti, berdiri biasa |
| 6 | semua hilang |
| 7 | semua balik; dua yang mati terbaring |
| 8 | menu kedai dua lajur, kau dibekukan. Ketik satu kereta, ketik lagi atau SELECT. `Rhino` kelabu |
| 9 | menu 12 baris: skrol ke bawah, **cuba jalan dan pusing kamera** sementara menu terbuka, lepas tu EXIT |
| 10 | menu baca sahaja, tiada SELECT; hilang sendiri 4 saat |
| 11 | tiada menu |

Akhir: `[TEST S18] done`. Kalau pelik: aktor tenggelam / terapung, aktor berjalan sendiri, kepala pecah, menu tak hilang lepas pilih,
sentuhan di luar panel tak sampai ke game, log chat bertindih dengan panel.

Di server awam: penjaga kedai / bank, NPC di spawn, menu teleport atau menu senjata gaya lama.

## CI S18

- Ujian satu fasa: Actions > SA-MP test > Run workflow > phase = `s18`; ujian penuh guna fail yang sama
  (`tools/net_test/phase/s18.client` + `s18.server`). Bot: tembak aktor 3 kali, kunci sasaran, pandang penari, pilih `Sultan`, cuba
  baris mati (ditolak), keluar menu 12 baris.
- Tanpa server ("Offline checks"): `tools/actor_check` (setiap RPC 171 sampai 178 dan 76 sampai 78 dengan data pendek, id luar had,
  nombor NaN, bait sampah selepas penamat, 1000 aktor, menu ditukar semasa jari menekan).
- Fuzz: benih `actors`, `menus`, `angles` dalam `tools/fuzz_check` (job sahaja: phase = `fuzz`, 6 minit). CI jumpa satu: arah aktor `-1.6e32` darjah sampai terus ke game.
  Sekarang setiap arah dari server (pemain, kenderaan, aktor, pemain lain) dibuang pusingan penuhnya dulu; ini juga betulkan skrip yang
  tambah sudut tanpa henti (GTA potong arah pada 1432 darjah, lepas tu orang tu pandang arah lain).
- Workflow "GTA code": `tools/gta_harness/actor_check.cpp` 49 semakan atas kod ped GTA **sebenar** (`CWorld::Process`): berdiri 10 saat tak
  bergerak, pusing, animasi berulang, rosak dari kita / orang lain / letupan, mati dengan kepala, ditolak 1 saat, lantai lewat,
  kolam 240 ped penuh. Sejak hari ni tiga ujian di situ bermula dengan ingatan berisi sampah, supaya data yang tak dimuatkan
  gagal setiap kali.
- UI: `tools/demo/check_menu.py` 26 semakan (sentuh, skrol, warna, 4 saiz skrin, banding dengan gambar demo B),
  `tools/fuzz_check/check_ui.py` (setiap mesej UI dari ujian fuzz dalam halaman sebenar).

**CI 88a4f9b lulus** (23 Dis): PAWN 51287771286 (amx 17641734090), SA-MP test penuh 51296745003 (job `fuzz` 51301495789), satu fasa s18 51296789041,
sama dengan pengesan memori 51296761525 (address) dan thread 51296775029, kod GTA sebenar (workflow "GTA code") 51296792718. iOS 51287771267, unit gagal 0,
IPA 17643598925, dSYM 17642864266 (iOS + PAWN dari f5b067b: kod telefon sama, 88a4f9b hanya tukar semakan ujian). Belum tengok di telefon.

## Fungsi S18 ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Aktor (`actors.cpp`, `actor_gta.cpp`, pintu #145 + #38 + #46) | siap (CI 88a4f9b), tunggu uji akhir | belum build (kod + pintu sama) | belum (F6) |
| Menu server (`menus.cpp`, mcui `#mn`) | siap (CI 88a4f9b), tunggu uji akhir | belum build (kod + mcui sama) | belum (F6: perlu papan kekunci anak panah / Space / Enter) |
