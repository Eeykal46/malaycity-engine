# SAMBUNG DARI SINI

**Fasa sekarang:** F1 iOS, GTA SA biasa (belum SA-MP)
**Kemas kini terakhir:** 08 Dec 2026 16:03

## Dah siap
- Langkah 1: CI iOS (`.github/workflows/ios.yml`) compile **709/709 unit GTA + OS wrapper** untuk iOS arm64 (Xcode 26.6, iOS SDK 26.5), 0 ralat. Run lulus: https://github.com/Eeykal46/malaycity-engine/actions/runs/48015636335

## Langkah seterusnya
1. **Lapisan iOS** dalam `platform/ios/` ikut `platform/ios/RANCANGAN_F1.md` bahagian 1–7:
   - `platform/SDL_ios.cpp` dari `game/.../port/linux/platform/SDL.cpp` (+ sentuhan `NV_EVENT_MULTITOUCH`, kitar hayat), `#include` di hujung `platform/OSWrapperIOS.cpp`.
   - `platform/Stubs.cpp` dari port Linux.
   - SDL2 static dari source (CI), OpenAL (OpenAL.framework ada dalam SDK 26.5, atau OpenAL Soft).
   - `eglGetProcAddress` iOS: mesti pulangkan fungsi kosong untuk `glAlphaFuncQCOM`, bukan NULL (lihat `include/GLES2/gl2ext.h`).
2. Link sampai lulus → keluar `MalayCity.ipa` (artifact Actions).
3. User: Sideloadly di PC + Developer Mode di iPhone, pasang ipa, salin data (APK `assets/` + `main.obb` + `patch.obb`) guna Files.
4. Uji ikut senarai dalam RANCANGAN_F1, baiki crash.

## Tunggu user
- Sideloadly + Developer Mode (langkah 3 sahaja).

## Log sesi (tambah satu baris setiap sesi, terbaru di bawah)
| Tarikh | Akaun/chat | Apa dibuat |
|---|---|---|
| 8 Dis 2026 | eeeykal46 | Backup projek lama, rangka projek, pelan F0–F11, uji compile 709/709 arm64, rancangan F1, repo GitHub + submodule GTA. |
| 8 Dis 2026 | chat lain | F1 langkah 1: CI iOS (CMake+Ninja, iOS SDK 26.5), 709/709 unit + OS wrapper compile; baiki zlib/libpng (TARGET_OS_MAC) + ANDThread (gettid/affinity/setname) tanpa ubah `game/`. |
