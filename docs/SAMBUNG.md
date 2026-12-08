# SAMBUNG DARI SINI

**Fasa sekarang:** F1 iOS, GTA SA biasa (belum SA-MP)
**Kemas kini terakhir:** 08 Dec 2026 15:43

## Langkah seterusnya
1. **Build automatik iOS** di GitHub Actions (macOS): `.github/workflows/ios.yml`, checkout dengan submodule, CMake → Xcode, arm64. Mula dengan build yang hanya compile unit GTA untuk iOS, untuk lihat ralat header iOS SDK.
2. **Lapisan iOS** dalam `platform/ios/` (salin dari `game/.../port/linux/platform` + ubah), ikut `platform/ios/RANCANGAN_F1.md` bahagian 1–7.
3. Link sampai lulus → keluar `MalayCity.ipa` (artifact Actions).
4. User: Sideloadly di PC + Developer Mode di iPhone, pasang ipa, salin data (APK `assets/` + `main.obb` + `patch.obb`) guna Files.
5. Uji ikut senarai dalam RANCANGAN_F1, baiki crash.

## Tunggu user
- Sideloadly + Developer Mode (langkah 4 sahaja).

## Log sesi (tambah satu baris setiap sesi, terbaru di bawah)
| Tarikh | Akaun/chat | Apa dibuat |
|---|---|---|
| 8 Dis 2026 | eeeykal46 | Backup projek lama, rangka projek, pelan F0–F11, uji compile 709/709 arm64, rancangan F1, repo GitHub + submodule GTA. |
