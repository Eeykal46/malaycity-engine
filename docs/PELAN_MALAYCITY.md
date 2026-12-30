# Pelan sistem MALAYCITY (folder + suis + baju)

**Status 30 Dis 2026 12:22: DISIMPAN, BELUM MULA.** Kata user: "tapi kau simpan memori ni dulu nanti kita sambung sebab sekarang ni voice tak setel lagi".
Voice (M4) dulu. Jangan tulis kod di bawah ni sampai dia kata sambung.

## 1. Folder berasingan (keputusan user 30 Dis 12:13)
"system yang samp original kita jangan campur dengan system malaycity, kita buat folder lain ... aku takut bercampur nanti bug susah cari pastu kalau project tak
jadi boleh kita buang satu project saja".

```
game/            GTA asal (tak disentuh)
mc/samp/         SA-MP asal sahaja
mc/malaycity/    sistem kita, satu folder setiap sistem: clothes/ nametag/ vehicles/ voice/ ...
```

Dicadang (dia belum bantah, belum kata ok satu-satu):
- Sehala: `mc/malaycity` boleh guna `mc/samp`; `mc/samp` tak pernah sebut `mc/malaycity`. Sambungan lewat satu antara muka kecil (daftar RPC, sambung / putus,
  setiap bingkai, ped dicipta / tukar skin, mesej UI).
- Setiap folder ada kod, pintu GTA (`.patch`), ujian dan panduan sendiri. Log bertanda nama sendiri, contoh `[CLOTHES]`.
- CI: bina + uji SA-MP dengan semua sistem MALAYCITY OFF, dan sekali lagi ON. Buang satu sistem = padam folder dia.
- Data sistem kita (model baju, senarai ped baru) dalam folder hosting sendiri, bukan `SAMP/peds.ide`.
- Voice sekarang dalam `mc/samp/core/voice*` + `game_mobile/voice_gta.cpp`: pindah ke `mc/malaycity/voice` **selepas** ujian dua telefon lulus, bukan sebelum.

## 2. Suis setiap sistem
- Tempat dicadang: launcher > gear > tab baru **MALAYCITY** di sebelah tab SA-MP (`platform/shared/launcher/`), satu baris ON / OFF setiap sistem. Berkuat kuasa masa game
  mula. Disorok bila app keluar untuk umum.
- Dia belum pilih rupa: **gambar demo tab dulu**, dia pilih, baru kod.

## 3. Baju (M3), sistem pertama dalam folder tu
- Rujukan (`MALAYCITY_FULL`, baca sahaja): `mobile/.../samp/malaycity/mc_clothes.cpp`, `gamemode/filterscripts/mc_baju.pwn`, `NOTA_PROJEK.txt` 17-18 Okt. RPC 249-254 kekal.
- Source baju GTA ada (`Code/Clothes/`), jadi tiada hook. UI almari perlukan CEF (M1), atau dibuat dalam mcui.
- **ID ped baru ganti 145 / 146** (soalan dia 12:04, dicadangkan ya): client terima ID < 20000 yang berjenis ped, stor ped 1000 (~311 dipakai). open.mp `SetPlayerSkin`
  tiada had; samp-server 0.3.7 menukar skin luar 0-311 jadi CJ, jadi hosting mesti open.mp. ID belum dipilih: semak semua `.ide` hosting dulu. Belum diuji dalam game.
- Yang perlu ditukar: senarai skin dalam client, `MC_SKIN_M` / `MC_SKIN_F` dalam `mc_baju.pwn`, dua baris ped. Nama item baju kekal.
- **Tunggu dari user:** `MC_BAJU_PENUH_v5.zip` (model + tekstur; tiada dalam mana-mana repo). Lelaki dah diuji di Android lama; perempuan v5 belum.
- Belum buat dari dulu: uji pemain kedua, simpan dalam database, UI cipta watak, PC.

## 4. UI dari skrip FiveM untuk CEF (M1), soalan user 30 Dis 12:42 (idea, belum diputuskan)
"boleh ke guna source code contoh daru script fivem sebab aku tengok ui dia semua lawa". Jawapan: boleh untuk bahagian UI (HTML / CSS / JS), logik Lua ditulis semula dalam PAWN.
- Jambatan kecil: `SendNUIMessage` -> `window` event `message`; `fetch("https://<resource>/<callback>")` + `GetParentResourceName()` -> `cef.emit`. Dengan tu UI FiveM jalan hampir tanpa ubah.
- Perlu diubah: saiz skrin telefon (`tools/layout_check`), sentuh ganti tetikus + ESC, butang keluar, tiada kuning, gaya Pulau Dinamik, blur berat untuk telefon rendah.
- Lesen: sumber terbuka sahaja (contoh qb-* GPL-3.0, ox_lib LGPL-3.0), kekalkan kredit. Skrip berbayar / escrow / bocor: jangan.
- Dicadang: cuba satu UI dulu. Tunggu dia pilih yang mana.
