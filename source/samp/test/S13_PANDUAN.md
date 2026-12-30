# S13 Edit objek (22 Dis 2026)

Pemain boleh pilih objek dengan jari (SelectObject), alih / putar objek (EditObject, EditPlayerObject) dan ubah objek
pada badan dia (EditAttachedObject: topi, beg, ...), macam SA-MP PC. **UI gaya A pilihan user (22 Dis 15:32)**: pemegang
X / Y / Z pada objek + bar bawah, macam app lama. Demo: `tools/demo/demo_objedit.py` (A + S).

Kod: teras `source/samp/core/object_edit.cpp` (keadaan, RPC, jari) + `gizmo.cpp` (bentuk + matematik pemegang), jambatan
`source/samp/game_mobile/object_edit_gta.cpp`, pintu #49 (`CTouchInterface::Clear`), mcui `#oe` (bar + nilai).

## Cara guna

- **Mod pilih** (server `SelectObject`): tiada notis. Ketik objek = dipilih, 4 bucu merah keliling objek tu sekejap.
  Seret = pusing kamera (bukan pilih). Keluar: panel kekunci > **ESC** (sama macam pilih TextDraw S11c).
- **Editor**: seret kotak **X** (biru), **Y** (merah jambu), **Z** (hijau). Bar bawah: `CANCEL` `MOVE` `ROTATE` `SAVE`;
  `SCALE` ada untuk objek pada badan sahaja. Nilai semasa nampak di atas masa menyeret (contoh `MOVE X +0.85 m`).
- Seret tempat kosong = pusing kamera, kayu bedik kekal. Butang tembak / lari / lompat / naik kereta disorok masa edit.

## Banding

| Benda | SA-MP PC | Client Android lama | Kita (S13) |
|---|---|---|---|
| Mod pilih (27 dari server) | kursor tetikus | sentuh objek, bar bawah ada Cancel | sentuh objek, ESC dalam panel kekunci |
| Pilih (27 ke server: jenis, id, model, kedudukan) | jenis 1 sentiasa, server cari objek global / objek pemain ikut id + model | sama | sama, model asal server |
| Objek tanpa kolisi | tak boleh dipilih | sama | boleh: kotak objek di skrin yang kena jari (paling kecil menang, tak terlindung bangunan) |
| ESC mod pilih | tiada RPC | tiada RPC | tiada RPC |
| Edit objek (117) | respons 2 semasa menyeret, 1 simpan, 0 batal | respons 2 paling kerap 4 kali sesaat + sekali bila jari diangkat | sama |
| Edit objek pada badan (116) | respons 0 / 1 | 0 / 1 | 0 / 1 (open.mp tamatkan edit pada mana-mana jawapan 116) |
| Batal | objek kekal di tempat akhir, skrip pulangkan | sama | sama |
| Skrip segerakkan objek dalam OnPlayerEditObject (contoh wiki) | objek boleh tersentak | tersentak | gema kedudukan sendiri dari server diabaikan, objek ikut jari sahaja |
| Paksi masa ROTATE | gelang | paksi dunia | garis = paksi putaran sebenar (X / Y ikut putaran semasa) |
| CancelEdit (28) | tutup editor + mod pilih | sama | sama, tiada balasan |
| Objek dibuang masa diedit | editor tutup | sama | sama, tiada balasan |
| Objek yang dilekat ke kenderaan / objek / pemain | ikut induk | ikut induk | ikut induk, pemegang tak alih (log tulis) |

Log telefon: `SelectObject: select mode on`, `SelectObject: object N (model M) tapped at (x, y, z): RPC 27 sent`,
`SelectObject: no object under the finger, nothing sent`, `EditObject: object N (model M) at (...): editor open`,
`object editor: move handle X held`, `EditObject: update / final (save) / cancel, object N at (...): RPC 117 sent`,
`EditAttachedObject: slot N (...): editor open with scale`, `EditAttachedObject: final (save), slot N (...): RPC 116 sent`,
`SetObjectPosition: object N, our own edit sent back by the server, newer position kept`, `CancelEdit: ...`,
`object editor: GTA action buttons hidden / back`.

## Uji (`/s13`)

Telefon seorang cukup, berdiri di Grove Street (tempat spawn), pandang ke utara. Taip `/s13`. Langkah 1-5 tunggu kau
buat (90 s setiap satu), yang lain jalan sendiri.

| Langkah | Kau buat | Patut nampak |
|---|---|---|
| 1 | ketik tong sampah di utara | 4 bucu merah pada tong, lepas tu editor dibuka sendiri |
| 2 | seret X, Z; tekan ROTATE, seret Z; SAVE | tong ikut jari tanpa tersentak, nilai di atas berubah, bar tutup lepas SAVE, tong kekal |
| 3 | ketik dinding di barat laut | editor dibuka pada dinding |
| 4 | seret dinding, tekan CANCEL | dinding balik ke tempat asal |
| 5 | topi keledar di kepala: SCALE, seret; SAVE | bar ada 5 butang, topi membesar, kekal lepas SAVE |
| 6-7 | tak payah buat apa-apa | mod pilih hidup 3 s, lepas tu server tutup (ESC hilang dari panel kekunci) |
| 8 | ketik langit, buka panel kekunci, tekan ESC | tiada apa berlaku pada ketikan langit; ESC hilang lepas ditekan |
| 9-10 | tak payah buat apa-apa | editor dibuka pada tong 3 s, tong hilang, bar tutup sendiri |

Akhir: `[TEST S13] done`. Tengok juga: seret tempat kosong pusing kamera masa bar nampak; kayu bedik boleh gerak sambil
jari lain pegang pemegang; butang tembak / lari hilang masa edit dan balik lepas tutup; chat kiri atas masih boleh
diketik. Kalau pelik: pemegang tak ikut objek bila kamera berpusing, kamera berpusing masa pemegang diseret, objek
melompat balik masa diseret, bar bertindih dengan benda lain.

Di server awam: arahan yang ada edit objek (contoh `/edit`, perabot rumah, `/hat`, `/toys`) guna benda yang sama.

## CI S13

- **Ujian satu fasa** (baru): Actions > SA-MP test > Run workflow > phase = `s13` (3 minit, bukan 29). Skrip bot + semakan
  duduk dalam `tools/net_test/phase/s13.client` + `s13.server`; ujian penuh guna fail yang sama.
- Bot Test_D guna jari palsu pada pemegang sebenar gizmo (kamera palsu 1280 x 720): ketik tong (kolisi), seret X 2 m,
  Z 0.5 m, putar Z 45 darjah, SAVE; ketik dinding (kotak di skrin), seret Y, CANCEL; topi SCALE X 1.5, SAVE; CancelEdit;
  langit + ESC; objek dimusnahkan semasa diedit. Server semak nilai dari OnPlayerEditObject / OnPlayerEditAttachedObject.
- Tanpa server (langkah CI "Offline checks", beberapa saat): `tools/objedit_check/objedit_check.cpp` (9 ujian matematik) +
  `rpc_check.cpp` (kes tepi: buka editor lain / mod pilih = editor sekarang dibatalkan dengan jawapan 0 dan TextDraw select
  ditutup macam PC, MoveObject diabai untuk objek yang sedang diedit, objek / slot dibuang masa diseret, paket pendek, objek
  dilekat, gema lawan kedudukan server sebenar).
- Semakan tempatan: `tools/objedit_check/check.py` (matematik paksi + gizmo sebenar atas demo), `tools/demo/check_objedit.py`
  (bar mcui sama dengan demo, beza piksel 0.000-0.002, 34 tingkah laku).

**CI 506f63c lulus** (22 Dis 16:44): PAWN 51008369279 (amx 17525217973), SA-MP test 51008369308 (5 bot 0 gagal, server
239/239), satu fasa 51008372770, iOS 51008369400 (unit gagal 0, `TouchInterface.cpp` bertampal, IPA 17526415653, dSYM
17525771861).

## Fungsi S13 ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Pilih + edit objek (`object_edit.cpp`, `gizmo.cpp`, `object_edit_gta.cpp`, pintu #49) | siap (CI 506f63c), tunggu uji akhir | belum build (kod + pintu sama) | belum (F6) |
| Bar + nilai mcui `#oe`, ESC mod pilih | siap (CI 506f63c), tunggu uji akhir | belum build (mcui sama) | belum (UI PC F6) |
