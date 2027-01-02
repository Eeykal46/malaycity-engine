// C++17, cef/messages.h. Nombor mesej CEF antara plugin server dan app. Dua salinan yang mesti sama: server/plugin/cef/messages.h dan
// source/malaycity/cef/messages.h (kod server dan kod app tak berkongsi fail; CI membandingnya).
#pragma once

#include <cstdint>

namespace malaycity
{
enum CefToApp : uint8_t
{
    CefOpen = 1,      // u32 halaman, u8 1 = tersorok + 2 = difokus, text16 alamat
    CefClose = 2,     // u32 halaman
    CefLoad = 3,      // u32 halaman, text16 alamat
    CefHide = 4,      // u32 halaman, u8 sorok
    CefFocus = 5,     // u32 halaman, u8 fokus
    CefEvent = 6,     // text8 nama, u8 bilangan hujah, kemudian setiap satu: u8 CefValue + nilainya
    CefKeys = 7,      // u32 halaman, u8 dengar kekunci walaupun tak difokus
    CefTools = 8,     // u32 halaman, u8 dev tools
    CefOpenOnObject = 9,  // u32 halaman, text8 nama tekstur, text16 alamat, i32 skala
    CefAttach = 10,   // u32 halaman, i32 objek
    CefDetach = 11,   // u32 halaman, i32 objek
    CefSound = 12     // u32 halaman, f32 jarak senyap, f32 jarak bunyi penuh
};

enum CefFromApp : uint8_t
{
    CefLoaded = 1,    // u32 halaman, i32 kod HTTP (0 = gagal)
    CefSaid = 2       // u32 halaman, text8 nama event, text16 hujah dipisah ruang
};

enum CefValue : uint8_t
{
    CefText = 0,      // text16
    CefInteger = 1,   // i32
    CefReal = 2       // f32
};
}  // namespace malaycity
