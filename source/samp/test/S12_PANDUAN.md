# Panduan uji S12: objek

Keputusan user 16 Dis: uji telefon sekali di hujung (server SA-MP awam besar); panduan ni untuk ujian akhir + rujukan.
Server ujian laptop (`mc_test`): konsol `phase S12a`, notis masuk `CONNECTED · MALAYCITY TEST S12a`.

S12 dipecah (kerja separuh-separuh): **S12a** cipta / letak / putar / buang / gerak / henti objek + model objek
0.3.7 + had game macam R5 (18 Dis); **S12b** objek dilekat ke kenderaan / objek / pemain (CreateObject, 75) + surfing
objek (18 Dis); **S12c** objek dilekat pada tulang pemain (113 SetPlayerAttachedObject, 18 Dis); **S12d** bahan
(tekstur + warna, 84 + dalam CreateObject) + warna objek tulang (18 Dis, CI 458754f); **S12e** teks bahan (18 Dis, CI
001dd04); **S12f** RemoveBuildingForPlayer (43), jarak lukis + kamera tembus (19 Dis, CI 37d406c). **S12 habis.**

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
- Masa S12a belum (sekarang siap): bahan / teks bahan (S12d / S12e), objek dilekat + surfing objek (S12b),
  RemoveBuilding + jarak lukis CreateObject + kamera tembus (S12f; log lama `not applied yet: ...` kini
  `CreateObject: id N draw distance D, camera passes through ...`).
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
crash (`crash.txt`, `source/samp/test/CRASH_PANDUAN.md`).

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

## S12b: objek dilekat + surfing objek (18 Dis 2026)

| Benda | R5 / SA-MP PC | Client Android lama | Kita (S12b) |
|---|---|---|---|
| CreateObject dilekat ke kenderaan / objek | setiap frame: sasaran ada + belum dilekat = `attach_object_to_car` / `_object` | sama (CObject::Process) | sama, GTA ikut nama (`CPhysical::AttachEntityToEntity`, badan ATTACH_OBJECT_TO_CAR / _OBJECT); kenderaan dulu bila kedua-dua ada |
| AttachObjectToPlayer (75) | `attach_object_to_player` sekali | sama (ped tiada = abai) | sama macam ATTACH_OBJECT_TO_CHAR, tapi dicuba setiap frame sampai ped pemain tu ada |
| GTA letak objek dilekat | `CWorld::ProcessAttachedEntities` | sama | sama (sasaran dibuang = GTA lepaskan, teras lekat semula bila sasaran kembali) |
| Surfing objek (sync on-foot) | id 2000 + objek bila objek bergerak / dilekat ke benda bergerak | sama (MC_SurfEntity + AttachedToMovingEntity) | sama; objek berhenti = surfing henti |
| Pemain lain surfing objek | ped diletak di matriks objek x offset | sama | sama (macam kenderaan S8c) |

- Log telefon: `CreateObject: id N attached to vehicle V, offset (...), rot (...)`, `object N attached to vehicle V`
  (atau `object N waits for vehicle V (not in the game now)` bila kenderaan belum stream masuk), `AttachObjectToPlayer:
  object N to player P (you), offset (...)`, `surfing: on object N (moving), offset (...) in on-foot sync (id 20NN)`,
  `surfing: stopped on object N (object stopped moving)`, pemain lain `NAMA (id N) surfing on object M, offset (...)`.
- SyncRotation AttachObjectToObject: 1 = ikut putaran induk; 0 = objek ikut kedudukan induk sahaja, arah dia sendiri
  kekal (semakan 22 Dis, macam PC; client lama abaikan bendera ni).

### Uji (`/s12b`, lepas S12a)

Telefon seorang cukup (pemain lain surfing: peranti kedua / server awam). Taip `/s12b`. Jangan sentuh kayu bedik dari
langkah 4 sampai papan berhenti.

| Langkah | Telefon patut nampak |
|---|---|
| 1 | Sultan baru 8 m di timur dengan tong sampah di atas bumbung (pusing 90) |
| 2 | dinding SA-MP di barat bergerak 4 m ke utara, tong di atasnya ikut sekali |
| 3 | tong di atas kepala kau, ikut bila kau jalan |
| 4 | kau dipindah atas papan baring 10 m di utara |
| 5-10 | papan bergerak 6 m ke timur (4 s), kau dibawa sekali; mesej hijau `the server sees you surfing on the moving board` |
| 11 | semua objek + Sultan hilang |

Akhir: `[TEST S12B] done`. Konsol laptop: `[TEST S12B] surfing object N reported by the server` (tiada `never saw`).

Kalau pelik: tong tak ikut kereta / dinding / kepala (hantar log `attached` / `waits for`), kau jatuh dari papan atau
tertinggal (rakaman skrin + log `surfing:`), papan menolak kau keluar (rakaman).

### CI S12b

Test_D taip `/s12b`. Game palsu: `FAKE object_attach id N to vehicle / object / player ...` (sekali setiap lekat),
papan palsu di bawah ped (2.5 m mendatar, 0.3-2.6 m bawah) = objek untuk surfing, `FAKE surf_lock object N: ped moved
with it` (ped ikut papan). Server: GetPlayerSurfingObjectID = papan sekali. MC_Walker: `Test_D (id N) surfing on object
M`.
**CI 9dbd55e lulus** (18 Dis 19:20; c6bb929 sebelumnya: semua semakan S12b lulus, cuma log palsu `surf_lock` perlu
langkah lebih besar dari papan 1.5 m/s setiap frame + OnObjectMoved kini tepat 3 = S12a + S12b): PAWN 50280232572,
SA-MP test 50280232714 (5 bot 0 gagal, server 222/222), iOS 50280232579 (unit gagal 0). Offset surfing papan baring
dilog `(0.00, 1.20, -0.00)`: paksi forward papan (rot x 90) menghala ke atas, jadi tinggi ped di atas papan = y.

### Fungsi S12b ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Objek dilekat ke kenderaan / objek / pemain (`objects.cpp`, `object_gta.cpp`) | siap (CI 9dbd55e), tunggu uji akhir | belum build (kod sama) | belum (F6) |
| Surfing objek sendiri + pemain lain (`surfing.cpp`, `surf_gta.cpp`, `remote_gta.cpp`) | siap (CI 9dbd55e), tunggu uji akhir | belum build (kod sama) | belum (F6) |

## S12c: objek pada tulang pemain (18 Dis 2026)

| Benda | R5 / SA-MP PC | Client Android lama | Kita (S12c) |
|---|---|---|---|
| SetPlayerAttachedObject (113) | 10 slot, pemain sendiri + pemain lain; buang = RemoveAttachedObject | sama | sama (teras `player_objects.cpp`) |
| Tulang | SA-MP 1-18 → tag tulang GTA; luar 1-18 = abai, objek lama kekal (AddAccessory) | sama + lengan atas kiri / kanan dibetulkan (22 Okt) | sama (jadual client lama, disemak dengan BONETAG source GTA) |
| Letak setiap frame | lepas tulang ped dikemas kini | ganti CWorld::ProcessPedsAfterPreRender (hook) | pintu #44 hujung CWorld::ProcessPedsAfterPreRender: matriks tulang x offset, RwMatrixRotate X / Y / Z PRECONCAT, skala paksi (sama macam client lama) |
| Objek | CObject tanpa kolisi | sama | sama (badan CREATE_OBJECT, MISSION_OBJECT, tiada kolisi) |
| Model tiada / ped / kenderaan | tanda soal 18631 | 18631 bila tiada maklumat | 18631 (macam S12a) |
| Warna bahan 1 + 2 | SetMaterial warna | sama (19 Nov) | sejak S12d: bahan 0 + 1 (material_gta.cpp) |
| Pemain lain keluar strim | objek dibuang | sama | sama; server hantar semula semua slot bila stream masuk (open.mp onPlayerStreamIn) |

- Log telefon: `SetPlayerAttachedObject: player P (you) slot S: model M on bone B (nama, GTA bone T), offset (...),
  rot (...), scale (...)`, `... material colours 0x... / 0x... (ABGR) on materials 0 / 1` (sejak S12d), `... ignored:
  ... bone 19 (SA-MP bones
  1-18), old object kept`, `... slot S removed`, `... player P objects removed (left the stream)`.
- Ped tersorok (contoh dalam kenderaan RC) = objek dikeluarkan dari dunia sampai ped nampak semula.

### Uji (`/s12c`, lepas S12b)

Telefon seorang cukup (pemain lain nampak objek kau: peranti kedua / server awam). Taip `/s12c`, berdiri dan jalan
sikit supaya nampak objek ikut badan. Satu langkah setiap 2 s.

| Langkah | Telefon patut nampak |
|---|---|
| 1 | topi keledar di kepala |
| 2 | beg bimbit di tangan kanan |
| 3 | beg payung terjun besar di belakang |
| 4 | topi keledar di lengan bawah kanan, berwarna merah / hijau (warna bahan, sejak S12d) |
| 5 | tiada objek baru di slot 4 (tulang 19); tanda soal di tangan kiri |
| 6 | mesej `slots used: 0 1 2 3 ...` |
| 7 | topi keledar bertukar jadi cermin mata |
| 8 | beg bimbit hilang |
| 9 | semua hilang |

Akhir: `[TEST S12C] done`. Jalan / lari / lompat masa objek ada: objek patut ikut tulang tanpa ketinggalan.

Kalau pelik: objek terapung jauh dari badan / salah tulang (gambar + log `SetPlayerAttachedObject:`), objek
ketinggalan bila lari (rakaman), objek tak hilang bila dibuang.

### CI S12c

Test_D taip `/s12c`. Game palsu log slot teras setiap berubah (`FAKE player_object player P slot S: model M, GTA bone
T, ...` / `... removed`); matriks tulang + RwMatrixRotate hanya di telefon. MC_Walker nampak slot 0 Test_D (server
hantar ke pemain dalam strim). Server: `slots used: 0 1 2 3`.
**CI f4bd2a7 lulus kali pertama** (18 Dis 19:59): PAWN 50286356653, SA-MP test 50286356754 (5 bot 0 gagal, server
225/225), iOS 50286356576 (unit gagal 0). Dilihat dalam log: server open.mp terima slot 4 tulang 19 (`slots used: 0 1 2 3
4 5`), telefon abai macam R5; warna bahan sampai ABGR (`0xFFFF0000` skrip = `0xFF0000FF` dalam RPC).

### Fungsi S12c ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Objek tulang pemain sendiri + pemain lain (`player_objects.cpp`, `player_object_gta.cpp`, pintu #44) | siap (CI f4bd2a7), tunggu uji akhir | belum build (kod sama, pintu sama) | belum (F6) |
| Warna bahan objek tulang | siap S12d (CI 458754f), tunggu uji akhir | belum build | belum (F6) |

## S12d: bahan objek (18 Dis 2026)

| Benda | R5 / SA-MP PC | Client Android lama | Kita (S12d) |
|---|---|---|---|
| SetObjectMaterial / SetPlayerObjectMaterial (84 jenis 1) + bahan dalam CreateObject | tekstur dari TXD model + warna, dipakai masa objek dilukis | sama (hook CObject::Render, UJI42: semua bahan CreateObject dibaca) | sama, pintu #45 dalam CObject::Render (tukar sebelum, pulih selepas) |
| Indeks bahan | bahan ke-n geometri setiap atomik | sama (maks 16) | sama (atomik + klump) |
| Tekstur | TXD PC | TXD dalam IMG + pangkalan tekstur | pangkalan tekstur mudah alih ikut txd + nama (carian sprite S11b); tiada = tekstur asal kekal (log) |
| `"none"` / kosong | tekstur asal, warna sahaja | sama (UJI42) | sama |
| Warna | ARGB skrip, ABGR dalam RPC; modulasi warna bahan | sama | sejak 1 Jan 2027 betul pada setiap jenis model (pintu #205 - #207, `draw_check`). Sebelum tu dinding dan lantai (`19353`, `18762` ...) tak pernah berwarna, dan tekstur "camnormals" yang diberi warna jadi hitam bersama objek di sebelahnya |
| Nama txd / tekstur >= 32 aksara | abai | sama | sama |
| Teks bahan (84 jenis 2) | tekstur teks dijana | penjana teks bahan (had 2 sebingkai) | sejak **S12e** dilukis (bahagian S12e) |
| Warna objek tulang (S12c) | SetMaterial(-1, 0 / 1, warna) | sama (19 Nov) | sama (bahan 0 + 1) |

- Log telefon: `SetObjectMaterial: id N index I: model M, txd "T", texture "X", colour 0x... (ABGR)`, `CreateObject
  material: ...` (bahan dalam CreateObject), `object N material I: texture "X" (txd "T", model M) from texture database
  D` atau `... not in the phone texture databases, original texture kept`, `SetObjectMaterialText: ... not drawn yet`.
- Tekstur PC yang tiada dalam pangkalan tekstur mudah alih (bukan semua TXD PC ada dalam data mudah alih): tekstur asal
  kekal (log beritahu). Disahkan masa uji akhir dengan peta server awam.

### Uji (`/s12d`, lepas S12c)

Telefon seorang cukup. Taip `/s12d`. Satu langkah setiap ~2.5 s.

| Langkah | Telefon patut nampak |
|---|---|
| 1 | dua dinding SA-MP (timur, barat) + tong (utara) |
| 2 | dinding timur jadi merah |
| 3 | dinding barat jadi tekstur telur Easter SA-MP (log `from texture database ...`; tiada = tekstur asal + log) |
| 4 | teks MALAYCITY jingga atas hitam pada bahan 1 dinding merah (sejak S12e; dinding 19353 mungkin tiada bahan 1 = tak nampak) |
| 5 | tong jadi hijau (+ teks `MC` putih pada bahan 1 tong sejak S12e, kalau model tong ada bahan 1) |
| 6 | Sultan baru, dinding merah melekat di atasnya (masih merah: bahan dihantar semula dalam CreateObject) |
| 7 | semua hilang |

Akhir: `[TEST S12D] done`. Kalau pelik: dinding tak berwarna / warna salah (gambar + log `SetObjectMaterial:`), objek
lain dengan model sama ikut berwarna (sepatutnya tak: bahan dipulihkan lepas setiap objek), tekstur pelik.

### CI S12d

Test_D taip `/s12d`. Game palsu log bahan (`FAKE object_material id N index I: texture kept, colour ...` / `texture
"X" (txd "T", model M), colour ...`); tukar bahan semasa render hanya di telefon. Warna: skrip 0xFFFF0000 = RPC
0xFF0000FF (ABGR). Dilihat CI e58331f: open.mp hantar SetObjectMaterial / SetObjectMaterialText **objek global**
sebagai CreateObject semula dengan semua bahan (log `CreateObject material: ...`, bukan RPC 84); objek pemain guna RPC
84 (`SetObjectMaterial: ...`). Semakan CI dibetulkan ikut jalan tu (e58331f gagal 4 semakan yang anggap RPC 84 untuk
objek global; kod betul) + teks log dahulu berpetikan dua kali (`""MALAYCITY""`). **CI 458754f lulus**: PAWN
50300172356 (amx 17227019722), SA-MP test 50300172428 (5 bot 0 gagal, server 227/227), iOS 50300172325 (unit gagal 0,
IPA 17228432229, dSYM 17226969420). Teks bahan pada indeks yang ada bahan biasa: bahan biasa dibuang (bahan asal
semula; game palsu log `texture kept, colour 0x00000000` = kosong).

### Fungsi S12d ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Bahan objek tekstur + warna (`objects.cpp`, `object_gta.cpp`, `material_gta.cpp`, pintu #45) | siap (CI 458754f), tunggu uji akhir | belum build (kod sama, pintu sama) | belum (F6) |
| Teks bahan | siap S12e (CI 001dd04, lihat bawah) | belum | belum |

## S12e: teks bahan objek (18 Dis 2026)

| Benda | R5 / SA-MP PC | Client Android lama | Kita (S12e) |
|---|---|---|---|
| SetObjectMaterialText / SetPlayerObjectMaterialText (84 jenis 2) + teks dalam CreateObject | tekstur teks dijana (fon Windows ikut nama, D3DX) | `MaterialTextGenerator` ImGui ke kamera RW (satu fon UI, tebal diabai) | teras `material_text.cpp` lukis RGBA sendiri (stb_truetype), jambatan jadi tekstur 8888 (`material_gta.cpp`) |
| Saiz bahan 10-140 | 32x32 ... 512x512 | `GetMaterialSize` (saiz / 10 - 1, tiada semakan julat) | sama, luar julat diapit + dilog |
| Saiz fon | maks 255 | saiz x 0.75 (ImGui: tinggi ascent - descent) | saiz penuh macam PC (semakan 22 Dis; dulu x 0.75 macam client lama); 0 = 16 (GDI saiz lalai) |
| Fon | fon Windows ikut nama | satu fon UI | fail fon Windows dalam folder data `SAMP/fonts/` (huruf kecil: `arial.ttf`, `arialbd.ttf`, `cour.ttf`, `times.ttf`, `webdings.ttf`, `gtaweap3.ttf` ...) dulu; tiada = Liberation dalam app (Sans = Arial, Serif = Times New Roman, Mono = Courier New: lebar huruf sama; fon lain = yang paling dekat) |
| Tebal | fon tebal | diabai | fail tebal (Bold) |
| Fon simbol (Webdings, Wingdings) | glyph simbol | huruf biasa | ada fail dalam `SAMP/fonts/` = dilukis; tiada = **latar sahaja** (log) |
| Jajar | kiri / tengah / kanan | kiri = atas kiri, tengah = tengah-tengah, kanan = atas kanan | sama; setiap baris dijajar sendiri (client lama jajar blok) |
| Kod warna `{RRGGBB}` | ya | ya (sscanf longgar) | ya, ketat macam R5 (6 heks), alfa ikut warna fon |
| Baris baru / tab | ya | baris = satu saiz fon, tab = satu saiz fon | sama |
| Aksara cp1252 (é, ç, €) | ya | UTF-8 dari cp1252 | ya (cp1252 ke Unicode) |
| Prestasi | - | 2 tekstur dijana sebingkai | sama + teks sama (teks, fon, saiz, warna, jajar) = satu tekstur dikongsi semua objek |
| Latar telus | telus | telus | telus (RGB = warna fon supaya tepi tak gelap) |

- Log telefon: `material text: font "Arial" bold -> mcui/f/LiberationSans-Bold.ttf (...)` (sekali setiap fon),
  `object N material I: text drawn WxH, font F P px, L line(s), G glyph(s), left top` (kedudukan dakwat: left / centre /
  right + top / middle / bottom), `... text texture shared (...)`, `... background only (font "Webdings" not on the
  phone)`.
- Disahkan dari nota SA-MP PC (semakan 22 Dis): tinggi huruf = saiz fon penuh, jajar kiri / kanan bermula di atas, tengah =
  tengah-tengah; latar 0 = lut sinar, warna lain = penuh; model bahan 0 = tak nampak, -1 = tekstur asal kekal. Kalau
  masih nampak lain daripada PC di tempat sama, hantar dua gambar.
- Rupa sama macam PC: letak fon Windows dalam hosting `mobile/files/samp/fonts/` (sama tempat `gtaweap3.ttf` kill feed),
  nama fail macam dalam `C:\Windows\Fonts` (Arial tebal: `arialbd.ttf` atau `arial_bold.ttf`). Tanpa fon tu Liberation dipakai (bentuk huruf lain sikit, lebar sama untuk Arial / Times /
  Courier).

### Uji (`/s12e`, lepas S12d)

Telefon seorang cukup. Taip `/s12e`. Satu langkah setiap ~2.5 s.

| Langkah | Telefon patut nampak |
|---|---|
| 1 | 4 dinding bertulis: timur `SA-MP 0.3e RC7` jingga / putih / hijau di tengah atas hitam; barat `LEFT` + `second line` putih kiri atas, latar telus; utara `RIGHT` + `mono` hijau Courier kanan atas, latar hitam separuh telus; selatan `Times` + `New Roman` putih di tengah atas biru |
| 2 | dinding barat jadi merah (Webdings `g` tiada di telefon: latar sahaja) |
| 3 | dinding utara: teks hilang, warna biru muda (bahan biasa ganti teks) |
| 4 | 2 dinding baru 6 m timur + barat, `SHARED` putih atas ungu (satu tekstur dikongsi) |
| 5 | dinding timur jadi `XL` kuning besar atas biru gelap (512x512, saiz 200) |
| 6 | dinding pemain timur: `Café Ação  €5` (putih + hijau), dinding pemain barat kekal `SHARED` |
| 7 | semua hilang |

Akhir: `[TEST S12E] done`. Kalau pelik: teks terbalik / cermin (gambar), teks kabur / bergerigi, tepi huruf gelap, latar
telus nampak hitam, huruf `?` / kotak untuk é ç €, objek lain model sama ikut bertulis, lag bila banyak papan tanda.

### CI S12e

Test_D taip `/s12e`. Teras lukis betul-betul dalam CI (fon Liberation sama dari `source/ui/mcui/f`), log `text drawn ...`
dengan fail fon, saiz piksel, baris, glyph dan kedudukan dakwat disemak; game palsu log tekstur dikongsi + simpan gambar
TGA dalam `material_images/` (artifak `samp-test-log`, buka dengan GIMP / Photoshop / penukar dalam talian). Alat
`tools/material_text_check` lukis teks yang sama di komputer (PNG atas papan dam) untuk semakan mata.
**CI 001dd04 lulus kali pertama** (18 Dis 22:43): PAWN 50313005773 (amx 17234290964), SA-MP test 50313005599 (5 bot 0
gagal, server 229/229), iOS 50313005615 (unit gagal 0, fon Liberation masuk `MalayCity.app/assets/mcui/f`, IPA
17234192512, dSYM 17234911501). Log CI sama tepat dengan lukisan di komputer (glyph, saiz piksel, kedudukan); objek
global dicipta semula open.mp (CreateObject + bahan) setiap teks ditukar, objek pemain guna RPC 84; bahan biasa ganti
teks = teks tak dilukis lagi; dua objek teks sama = satu tekstur (`shared texture (2 objects use it)`).

### Fungsi S12e ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Teks bahan (`material_text.cpp`, `objects.cpp`, `material_gta.cpp`, `object_gta.cpp`, pintu #45) | siap (CI 001dd04), tunggu uji akhir | siap | siap, kod yang sama |
| Fon | Liberation dalam app (`source/ui/mcui/f`) + fail dalam `SAMP/fonts/` | sama | **fon Windows** (Webdings, Impact, yang pemain pasang ...), dipilih oleh Windows macam SA-MP PC: `platform/pc/cpp/mc_pc_fonts.c`; Liberation bila tiada |

## S12f: RemoveBuildingForPlayer, jarak lukis, kamera tembus (19 Dis 2026)

| Benda | R5 / SA-MP PC | Client Android lama | Kita (S12f) |
|---|---|---|---|
| RemoveBuildingForPlayer (43: u32 model, vec3, float jejari) | bangunan peta hilang sampai keluar | senarai (jejari NaN / negatif abai, entri sama sekali, had 1000), hook CEntity::Render: entiti peta padan tak dilukis + tiada perlanggaran | teras `buildings.cpp` senarai sama; jambatan `building_gta.cpp`: bendera GTA sendiri (tak nampak + tiada perlanggaran) untuk bangunan, dummy, objek peta (bukan objek server) |
| Model -1 | semua model dalam jejari | sama | sama |
| Bangunan distream kemudian (IPL) | hilang juga | semakan setiap kali dilukis (cache) | slot kolam disemak hujung `CGame::Process` (pintu #46, sebelum dilukis: tiada kelip) |
| Occluder (kotak sorok GTA) | ? | dibuang dalam 500 m (UJI35, "macam PC") | sama, dipulihkan bila putus |
| LOD bangunan | kekal kalau model LOD tak dibuang | sama | sama |
| gmx | kekal | kekal | kekal (server hantar semula, entri sama diabai) |
| Putus / masuk server lain | kekal sampai game ditutup | kekal | **dipulihkan** (app boleh masuk server lain tanpa ditutup) |
| Jarak lukis CreateObject / CreatePlayerObject | jarak sendiri | jarak model ditukar sementara (hook SetupEntityVisibility + RenderEntity) | sama, pintu #47 + #48 (satu baris jaga skop) |
| Kamera tembus (bait CreateObject, SetObjectNoCameraCol 169) | wiki: hanya luar sempadan peta | salinan CObjectInfo `m_CamAvoidThis` 0 (UJI43), semua tempat | sama (open.mp hantar CreateObject semula, server 0.3.7 hantar 169) |

- Log telefon: `RemoveBuildingForPlayer: model M at (x, y, z) radius R, N world entities hidden now (K removals)`,
  `... already removed`, `... ignored: model M, radius or position is not a valid number`, `RemoveBuilding: N occluders
  within 500 m of (x, y) removed`, `RemoveBuildingForPlayer: disconnected, K removals undone`, `CreateObject: id N draw
  distance D, camera passes through (no camera collision)`, `SetObjectNoCameraCol: id N, camera passes through`.
- Prestasi: setiap frame slot kolam bangunan / dummy / objek (~27000) dibanding nombor sahaja; entiti baru disemak
  ikut model (peta model) + entri model -1. Ratusan RemoveBuilding masa masuk: setiap satu imbas kolam sekali.
- Kelip satu frame mungkin: dummy (contoh lampu jalan) yang dibuang tapi dah jadi objek sebenar masa RemoveBuilding
  sampai, bila kau jauh GTA tukar balik jadi dummy (nampak) sebelum disorok semula frame depan.

### Uji (`/s12f`, lepas S12e)

Telefon seorang cukup, berdiri di Grove Street (tempat spawn). Taip `/s12f`. Satu langkah setiap ~2.5 s.

| Langkah | Telefon patut nampak |
|---|---|
| 1 | pokok model 615 hilang di seluruh peta (contoh wiki SA-MP), lampu jalan / lampu isyarat model 1226 / 1297 / 1283 / 1315 dalam 300 m hilang (kalau ada di situ; log tulis berapa entiti disorok) + boleh jalan tembus tempat tu |
| 2 | tiada perubahan (sama sekali lagi + jejari salah diabai, semua model di bawah peta) |
| 3 | dinding timur (jarak lukis 500) + dinding barat (objek pemain, jarak lukis 50) |
| 4 | pusing kamera ke dinding: kamera tembus dinding (tak tolak ke depan) |
| 5 | dinding hilang; pokok / lampu tadi kekal hilang |

Akhir: `[TEST S12F] done`. Lepas tu: jalan jauh ~100 m dari dinding barat sebelum langkah 5 (ulang `/s12f`) = dinding
barat hilang awal (jarak 50), dinding timur masih nampak jauh. Keluar server (`/q`) + masuk balik: pokok + lampu muncul
semula sampai server buang lagi. Kalau pelik: bangunan berkelip, lubang di tanah tempat lain, pemain jatuh tembus tanah
yang tak dibuang, objek server hilang di belakang dinding ghaib (occluder), lag bila server buang ratusan bangunan.

### CI S12f

Test_D taip `/s12f`. Game palsu tiada dunia (`FAKE building_remove ... 0 hidden`), semakan: senarai (entri baru, sama =
diabai, jejari -1 = diabai, model -1), jarak lukis 500 / 50 + kamera tembus sampai ke jambatan (open.mp cipta semula
objek global + objek pemain dengan bait kamera), `/q` = putus: `disconnected, 6 removals undone` + `FAKE
buildings_restore`. **CI 37d406c lulus kali pertama** (19 Dis 11:21): PAWN 50433897299 (amx 17287273597), SA-MP test
50433897338 (5 bot 0 gagal, server 231/231), iOS 50433897398 (unit gagal 0, `Renderer.cpp` + `VisibilityPlugins.cpp`
bertampal, IPA 17286694555, dSYM 17287572148).

### Fungsi S12f ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| RemoveBuilding (`buildings.cpp`, `building_gta.cpp`, pintu #46) | siap (CI 37d406c), tunggu uji akhir | belum build (kod + pintu sama) | belum (F6) |
| Jarak lukis + kamera tembus (`objects.cpp`, `object_gta.cpp`, pintu #47 + #48) | siap (CI 37d406c), tunggu uji akhir | belum build | belum |
