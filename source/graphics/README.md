# Lukisan PC (fasa P5)

Dibina untuk PC sahaja, sama macam `source/controls` (`MC_PC_CONTROLS`). Di telefon setiap pintunya hilang semasa kompil.

| Fail | Isi |
|---|---|
| `smooth_edges.*` | Anti-Aliasing 2x / 4x (launcher > Settings > Graphics) |

## Anti-Aliasing

GTA mudah alih melukis dunia ke satu gambar dalaman, kemudian menghantar gambar tu ke tetingkap; HUD, teks, dan UI dilukis terus ke tetingkap. Dengan Off, tiada apa di sini berjalan.
Dengan 2x atau 4x, `smooth_edges.cpp` menyediakan gambar lain dengan 2 atau 4 titik setiap piksel, GTA melukis dunia ke situ, dan ia dicampur ke gambar GTA sejurus sebelum
dipakai. Bayang (gambar kedua yang berkongsi kedalaman dunia) mesti jenis yang sama, jadi ia ikut. Cermin, pantulan dan gambar model TextDraw tak disentuh.

- Kad grafik yang tak mampu: `log.txt` tulis `smooth edges: ... REFUSED` atau berapa titik yang boleh, dan game dilukis macam Off.
- Pintu: `source/doors/RWMBR/SDK/rq/es2/RQES2Texture.cpp.patch` (gambar dibuat, dipilih, dibuang), semuanya dari thread lukisan.
- Pagar dan daun: tepinya datang dari tekstur berlubang, bukan dari bentuk, jadi Anti-Aliasing tak melicinkannya (GTA SA PC pun begitu).

Resolution dan Draw Distance bukan di sini: kedua-duanya tetapan GTA sendiri (`source/controls/pc_options.cpp`).

## Uji

`tools/pc/ui_proof/edges_proof.cpp`: kod yang sama dengan enjin palsu, piksel dibaca balik. Windows (ANGLE, Direct3D): workflow "PC UI layer". Linux (Mesa): arahan di kepala failnya.
