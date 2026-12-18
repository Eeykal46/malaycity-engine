# Panduan uji S12: objek

Keputusan user 16 Dis: uji telefon sekali di hujung (server SA-MP awam besar); panduan ni untuk ujian akhir + rujukan.
Server ujian laptop (`mc_test`): konsol `phase S12a`, notis masuk `CONNECTED · MALAYCITY TEST S12a`.

S12 dipecah dua (kerja separuh-separuh): **S12a** cipta / letak / putar / buang / gerak / henti objek + model objek
0.3.7 + had game macam R5 (18 Dis, bahagian ni); **S12b** bahan + teks bahan (84 + dalam CreateObject),
RemoveBuildingForPlayer (43), objek dilekat (CreateObject ke kenderaan / objek, 75, 113), surfing objek, jarak lukis +
kamera tembus (belum).

## S12a: objek server (18 Dis 2026)

| Benda | R5 / SA-MP PC | Client Android lama | Kita (S12a) |
|---|---|---|---|
| CreateObject (44) | `create_object` + `put_object_at` (kedudukan tepat), tunggu model dimuat | sama, model dimuat oleh streaming GTA | sama macam client lama, GTA dipanggil ikut nama (badan CREATE_OBJECT: `CObject::Create`, MISSION_OBJECT, LOD = `SetupBigBuilding`, `CWorld::Add`), tanpa ClearSpaceForMissionEntity (kenderaan / pemain server berdekatan tak dibuang) |
| Model tiada maklumat | tanda soal 18631 | 18631 | 18631. Model ped / kenderaan pun 18631 (bukan model objek) |
| SetObjectPosition / Rotation (45, 46) | TeleportTo / SET_OBJECT_ROTATION | sama | sama; semasa bergerak gerakan diteruskan dari tempat / putaran baru |
| DestroyObject (47) | DELETE_OBJECT | sama | sama |
| MoveObject (99) | garis lurus ikut laju m/s, putaran slerp ikut baki jarak, RotX/Y/Z -1000 = tak pusing | sama + 19 Nov: henti dulu, letak di kedudukan semasa server | sama; kedudukan dikira dari masa sejak mula (tiada hanyut) |
| StopObject (122) | berhenti di tempat sekarang | sama | sama |
| Had game | objek 3000, matriks 6000, nod sektor, bangunan, dummy, kenderaan 710, ped 240, task, event | (ColModel sahaja dalam kita sebelum ni) | sama macam R5 (pintu #23 + pintu baru #43) |

- Objek 0.3.7 (18631-19999, contoh dinding 19353): `samp.img` + `SAMPCOL.img` + `SAMP.ide` dah dimuat sejak S0
  (pintu #7, #22, #23). S12a cuma cipta objek dengan model tu: telefon sahkan nampak + kolisi masa uji akhir.
- Model dimuat bila dekat (streaming GTA), macam client lama. R5 PC tunggu model siap masa cipta (tersentak bila
  server cipta ratusan objek). Objek jauh mungkin muncul sekejap lepas kau dekat.
- Pemain berdiri atas objek bergerak: laju objek ditetapkan setiap frame macam client lama supaya GTA bawa pemain
  sekali (disahkan di telefon). Laju pusingan tak ditetapkan: objek berpusing tak pusingkan pemain.
- Belum (S12b): bahan / teks bahan (papan tanda, warna), objek dilekat ke kenderaan / objek / pemain, RemoveBuilding,
  jarak lukis CreateObject (kini jarak model GTA), kamera tembus (NoCameraCol), surfing objek dalam sync. Log telefon
  tulis `not applied yet: ...` bila CreateObject ada benda ni.
- Log telefon: `CreateObject: id N, model M at (x, y, z), rot (rx, ry, rz) (K objects)`, `... question mark 18631
  instead (like SA-MP)`, `SetObjectPosition: ...`, `SetObjectRotation: ...`, `MoveObject: id N from (...) to (...) at
  S m/s (T s)`, `MoveObject: id N reached (...)`, `StopObject: id N stopped at (...)`, `DestroyObject: id N (K objects
  left)`, `objects: K removed (disconnect / gmx)`, `pool Objects 350 -> 3000 ...` + `matrices 900 -> 6000 ...` masa
  game mula. Setiap jenis dilog 60 kali sahaja setiap sambungan (server peta besar cipta ribuan objek).

### Uji (`/s12a`, lepas S11d)

Telefon seorang cukup. Berdiri di tempat lapang (contoh tempat spawn). Taip `/s12a`. Hijau `[TEST S12A] /s12a received:
the object test starts`. Satu langkah setiap ~3 s. Tengok sahaja (rakam skrin lagi bagus).

| Langkah | Telefon patut nampak |
|---|---|
| 1 | tong sampah 4 m di timur, dinding SA-MP (19353) 5 m di utara, dua tanda soal (?) di depan |
| 2 | tong pindah 2 m ke utara terus, pusing 45 darjah |
| 3 | tong gelongsor 4 m ke utara, licin, 2 s |
| 4 | tong naik 2 m sambil pusing ke 90, 2 s |
| 5-6 | tong mula gelongsor ke timur, berhenti selepas ~4 m |
| 7 | dinding baring (rot x 90) |
| 8 | tong kedua (objek global) di barat naik 3 m, 2 s |
| 9 | semua hilang |

Akhir: hijau `[TEST S12A] done`. Konsol laptop: `[TEST S12A] OnPlayerObjectMoved: ...` **2 kali** (langkah 3 + 4;
langkah 5 dihenti = tiada) dan `[TEST S12A] OnObjectMoved: ...` sekali (langkah 8), kemudian `[TEST S12A] done`.

Pilihan: masa langkah 3 / 4, naik atas tong (lompat) sebelum dia bergerak: kau patut dibawa sekali.

Ujian akhir server awam: peta objek (rumah, jalan tambahan, dinding), lif / pintu bergerak (MoveObject), banyak objek
dekat spawn (had 3000), objek SA-MP 0.3.7 (18631+), tiada crash bila server cipta / buang objek berulang (streamer).

Kalau pelik: objek tiada langsung (log `CreateObject:` ada = hantar log + gambar; log `GTA object pool full` = had
penuh), objek salah arah / rata (hantar gambar + log rot), objek bergerak tersentak / terlalu laju (rakaman skrin),
crash (`crash.txt`, `mc/samp/test/CRASH_PANDUAN.md`).

### CI

Test_D taip `/s12a`: semua RPC sampai teras; game palsu log `FAKE object_create model M id N pos ..., up z U, heading H`
(heading dikira dari paksi forward GTA), `FAKE object_place ...` (letak / henti / sampai; semasa bergerak tak dilog),
`FAKE object_destroy ...`. Model palsu: ped 0-311 + kenderaan 400-611 bukan objek, 20000+ dan 19999 tiada maklumat.
Server: OnPlayerObjectMoved tepat 2, OnObjectMoved tepat 1. Ujian unit sementara (/tmp) matematik putaran: 5000 putaran
rawak darjah → paksi → kuaternion → paksi sama, paksi ortonormal, slerp 0 / 0.5 / 1 + laluan terpendek 350 → 10.
**CI dfad9de lulus kali pertama** (18 Dis 18:13): PAWN 50269362679, SA-MP test 50269362580 (5 bot 0 gagal, server
218/218), iOS 50269362983 (unit gagal 0). Dilihat dalam log: open.mp beri id client objek pemain 1-4 dan objek global 5
(tak bertindih); MovePlayerObject tanpa putaran = open.mp hantar putaran sekarang sebagai sasaran (bukan -1000), jadi log
`turning to (0.0, 0.0, 45.0)` walaupun objek tak pusing; dinding rot x 90 = paksi forward tegak (heading log palsu tak
tentu, CI semak up z sahaja).

### Fungsi S12a ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Objek cipta / letak / putar / buang / gerak / henti (teras `objects.cpp`, jambatan `object_gta.cpp`) | siap (CI dfad9de), tunggu uji akhir | belum build (kod sama, jambatan game_mobile sama) | belum (F6) |
| Had game macam R5 (pintu #23 + #43) | siap (CI dfad9de), tunggu uji akhir | belum build (pintu sama) | belum (F6) |
