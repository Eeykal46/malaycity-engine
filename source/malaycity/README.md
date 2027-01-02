# source/malaycity/ — sistem MALAYCITY dalam app

Sistem tambahan di atas client SA-MP asal. `source/samp` tak pernah menyebut folder ni: ia menyambung sendiri lewat `source/samp/core/extension.h`, dan
tanpa folder ni app dibina sebagai SA-MP asal sahaja (`platform/shared/cmake/engine.cmake`).

| Folder | Isi |
|---|---|
| `core/` | Sapaan plugin server (`server/plugin/core`), mesej bernombor, senarai sistem. Server tanpa plugin tak pernah menerima apa-apa dari sini |
| `cef/` | Halaman web dari server: siapa memegang input, event dua hala. `messages.h` = salinan `server/plugin/cef/messages.h` |
| `cef/page/cef.js` | Objek `cef` yang setiap halaman dapat sebelum skripnya sendiri (Chromium, WebKit dan WebView2: fail yang sama) |
| `include/` | `mc_malaycity.h` (hidupkan), `mc_web.h` (halaman: disediakan setiap platform) |

Halaman di setiap platform: Android `platform/android/.../web/`, iPhone `platform/ios/web/`, PC `platform/pc/webview/web_pages.cpp` + `platform/pc/cpp/mc_pc_web.cpp`.

Ujian: `tools/cef_check/` (`core_check.cpp` teras tanpa server, `page_check.py` cef.js dalam Chromium, `server_check.py` skrip PAWN sampai halaman).
Pelan dan fasa: `docs/PELAN_MALAYCITY.md` bahagian 10.
