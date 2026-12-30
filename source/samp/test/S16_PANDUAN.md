# S16 Kamera + spectate (23 Dis 2026)

Kamera yang server gerakkan sendiri (pemandangan masa log masuk, cutscene, intro) dan mod menonton: admin tonton pemain,
mati dalam DM lalu tonton orang lain, kamera terbang bebas. Tiada UI baru: semua ikut server.

Kod: teras `source/samp/core/camera.cpp`, `spectate.cpp`, `camera_target.cpp`, jambatan `source/samp/game_mobile/camera_gta.cpp` +
`spectate_gta.cpp`, pintu #139 (`CCamera::Process`) + #140 (`CCam::Process_FollowPed_SA`).

## Banding

| Benda | SA-MP PC | Client Android lama | Kita (S16) |
|---|---|---|---|
| InterpolateCameraPos / LookAt (82) | kamera meluncur licin, kekal di hujung | sama | sama |
| AttachCameraToObject (81) | kamera ikut objek setiap frame, tetikus pusing pandangan | tak berfungsi (kodnya kosong) | macam PC, seret skrin untuk pusing |
| TogglePlayerSpectating (124) | tiada sync badan, hanya sync penonton 212; HUD hilang; badan sendiri 20 m atas kamera | sama | sama; badan dibeku, tak nampak, tak kena apa-apa |
| Tonton pemain (126): biasa / tetap / sisi | ikut belakang / kamera berdiri dan berpusing ikut dia / di sisi | sama | sama |
| Tonton kenderaan (127) | belakang kereta | sama | sama |
| Dia mati, jauh atau keluar | kamera ke tempat kosong (50, 50, 50); keluar server = kau spawn | tempat kosong sahaja | macam PC |
| Dia naik kereta, skrip belum tukar | kereta dia boleh halang kamera | kereta dia boleh halang kamera | kereta dia tak halang kamera |
| Butang masa menonton (skrip `/spec` guna untuk tukar orang) | kekunci biasa | butang yang GTA sempat baca | tembak, bidik, lari, ketik lari dua kali = lompat, `F` / `ALT` / `2` di panel, kayu bedik |
| Berhenti menonton | terus spawn, atau pilih kelas kalau server minta | terus spawn | macam PC |
| Dia spawn semula semasa ditonton (ped diganti) | kamera boleh terbang ke langit sampai skrip panggil semula | sama | kamera terus ke badan baru kalau server buang + cipta dia dalam satu frame |
| Berhenti menonton 3-5 saat lepas mati (kill cam) | spawn, lepas tu GTA boleh pindahkan dia sekali lagi | sama | aliran mati GTA ditamatkan: satu spawn sahaja |
| Kamera server dalam saat yang sama dengan 124 | kadang ditindih pandangan kosong | kadang ditindih | kamera server dikekalkan |
| GetPlayerCameraTarget... (170 / 168) | objek + kenderaan 40 m, pemain 20 m | sama | sama |

Log telefon: `InterpolateCameraPos: (a) -> (b) in N ms`, `AttachCameraToObject N`, `camera no longer follows object N: sebab`,
`TogglePlayerSpectating 1`, `PlayerSpectatePlayer NAMA (id N), normal view`, `PlayerSpectateVehicle N, normal view`, `spectator
sync: first packet 212 sent, camera (x, y, z)`, `spectator sync: keys A -> B`, `spectated player N streamed out: no target`,
`spectating off: sebab`, `camera target: object A, vehicle B, player NAMA, RPC 168 sent`.

## Uji (`/s16`)

Berdiri di Grove Street (tempat spawn), taip `/s16`. Semua jalan sendiri (~88 saat). Paling bagus kalau MC_Walker ada (NPC di
laptop atau telefon kedua); kalau tiada, langkah 7 sampai 9 dilangkau.

| Langkah | Patut nampak |
|---|---|
| 1 | kamera meluncur tinggi dari barat ke timur sambil pandang kau, berhenti di timur |
| 2 | kamera balik belakang kau |
| 3 | kamera naik peti kayu yang bergerak ke timur. Seret skrin: pandangan masih boleh pusing |
| 4 | belakang kau semula |
| 5 | peti dan Sultan putih di utara: halakan kamera ke situ (tiada apa-apa di skrin, server yang cetak) |
| 7 | nampak MC_Walker dari belakang; radar + HUD hilang, badan kau tak nampak. **Kau cuba**: seret untuk pusing, tekan tembak, lari, `F` |
| 8 | kamera berdiri diam dan berpusing ikut MC_Walker |
| 9 | kamera rendah di sisi MC_Walker |
| 10 | belakang Sultan |
| 11 | Sultan hilang: kamera di langit kosong 2 saat (memang macam ni dalam SA-MP) |
| 12 | kau spawn semula, HUD + radar balik, boleh jalan |
| 13 | **kau cuba** (14 saat): kamera terbang, kayu bedik = gerak ke arah pandangan, seret = pandang |
| 14 | kau spawn semula |
| 15 | "kill cam": kau mati, 1 saat kemudian tonton MC_Walker 1.5 saat, lepas tu spawn **sekali sahaja**, nyawa penuh, tak dialih lagi |

Akhir: `[TEST S16] done`. Kalau pelik: kamera naik ke langit tanpa henti, kamera bergegar, badan kau nampak masa menonton,
butang hilang masa menonton, tak boleh jalan atau HUD tak balik lepas langkah 12 / 14, pandangan berpusing sendiri masa terbang.

Di server awam: pemandangan masa log masuk, cutscene, `/spec` admin, arena DM (mati lalu tonton orang lain), kamera bangunan /
perabot rumah.

## CI S16

- Ujian satu fasa: Actions > SA-MP test > Run workflow > phase = `s16` (4 minit); ujian penuh guna fail yang sama
  (`tools/net_test/phase/s16.client` + `s16.walker` + `s16.server`). Dua bot: Test_D menonton MC_Walker yang berjalan dan
  memandu. Server semak kedudukan kamera, keadaan 9, lima kekunci, sasaran kamera (Sultan + peti), kamera terbang.
- Tanpa server ("Offline checks"): `tools/spectate_check/spectate_check.cpp`, 93 semakan. Setiap turutan yang server boleh hantar
  (on / off dalam satu frame, mati masa menonton, menonton masa mati, dalam kereta, sebelum spawn pertama, pilih kelas, kamera
  skrip lain, objek dimusnahkan, orang keluar, putus sambungan) dan paket yang kita balas.
- Fuzz: benih baru `camera_moves`, `spectate_player`, `spectate_vehicle`, `spectate_quit`, `spectate_camera`.
- **Kamera GTA sebenar tanpa telefon**: `tools/gta_harness/run.sh <folder>` (workflow "GTA code", 1 minit) kompil source GTA
  dengan pintu kita + jambatan sebenar untuk Linux dan jalankan `camera_check.cpp`, 60 semakan: kamera 3.6 m belakang pemain
  yang berlari, 7.7 m belakang kereta 20 m/s, tak tembus dinding, pandangan tetap + sisi, kamera terbang 30 saat tak berpusing
  sendiri, seretan skrin, butang, keluar dari kereta, menonton masa mati, kill cam (aliran mati GTA sebenar), sinar sasaran
  kamera.

**CI f3ec07b lulus** (23 Dis): PAWN 51237909193 (amx 17623665488), SA-MP test penuh 51237909201 (job `fuzz` juga), satu fasa s16 dengan dua bot
51237907425, sama dengan pengesan memori 51238642085 (address) dan thread 51238645181, iOS 51237909209, unit gagal 0, Camera.cpp
bertampal, IPA 17623302677, dSYM 17621724895. Kod GTA sebenar (workflow "GTA code") 51237909264. Belum nampak di telefon.

## Fungsi S16 ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Gerakan kamera + ikut objek (`camera.cpp`, `camera_gta.cpp`, pintu #139) | siap (CI f3ec07b), tunggu uji akhir | belum build (kod + pintu sama) | belum (F6) |
| Spectate (`spectate.cpp`, `spectate_gta.cpp`, pintu #139 + #140) | siap (CI f3ec07b), tunggu uji akhir | belum build (kod + pintu sama) | belum (F6) |
| Sasaran kamera (`camera_target.cpp`, `camera_gta.cpp`) | siap (CI f3ec07b), tunggu uji akhir | belum build (kod sama) | belum (F6) |
