# mc/pintu: tempat GTA panggil kod MALAYCITY

Pintu = fail `.patch` kecil untuk satu fail source GTA, dinamakan ikut laluannya dalam `game/gtasa-android-matching/`
(contoh `src/Core/Game.cpp.patch`). Masa build, patch ditampal ke **SALINAN** fail tu dalam folder build
(`platform/ios/units.py`). `game/` asal tak berubah. Patch yang gagal tampal hentikan build (tak senyap).

Peraturan (arahan user 8 Dis 2026, `docs/PELAN_FASA.md` bahagian "Peraturan SA-MP"):
- **Satu baris panggilan sahaja setiap pintu** (contoh `mc_samp_setiap_frame();`). Logik duduk dalam `mc/samp/`.
- Tiada alamat memori, offset atau pustaka hook. GTA panggil kita lewat pintu; kita panggil GTA terus ikut nama
  (`mc/samp/game_mobile`).
- Setiap pintu disenaraikan dalam jadual di bawah: fail GTA, fungsi, baris yang ditambah, sebab.

## Senarai pintu

| # | Fail GTA (patch) | Fungsi | Baris ditambah | Sebab |
|---|---|---|---|---|
| - | (belum ada) | | | Pintu pertama datang dengan SA-MP asas (F4): setiap frame, lukis HUD, input chat. |
