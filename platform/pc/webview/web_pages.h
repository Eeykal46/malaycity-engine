// C++17, platform/pc/webview/web_pages.h, Windows 10 1903 ke atas (PC).
// Halaman dari server (source/malaycity/include/mc_web.h): satu WebView2 setiap halaman, lutsinar dan seluas tetingkap, digantung pada pokok
// visual WebLayer di bawah mcui. Jadi rakaman dan gambar F8 nampak mereka, sama macam mcui. Yang difokus naik ke atas mcui, kecuali semasa
// panel mcui (chat, dialog) terbuka. Padanan WebPages.java + WebPage.java Android dan MCWebPages.swift iOS.
//
// Semua fungsi dan panggilan balik: thread tetingkap.
#pragma once

#include <windows.h>

#include <functional>
#include <memory>
#include <string>

namespace mcpc
{
class WebLayer;

class WebPages
{
public:
    struct Setup
    {
        WebLayer *layer = nullptr;  // hidup lebih lama daripada WebPages
        HWND window = nullptr;
        int width = 0, height = 0;  // kawasan gambar tetingkap, piksel. Satu piksel CSS = satu piksel skrin, macam samp-cef
        std::string script;         // cef.js
        std::function<void(int page, int status)> loaded;                // kod HTTP, 0 = tak dapat dimuat
        std::function<void(int page, const std::string &message)> said;
        std::function<void(bool page)> keyboard;                         // papan kekunci sudah sampai ke halaman / halaman melepaskannya
        std::function<void(unsigned)> cursor;                            // rupa penunjuk, nombor IDC_*
        std::function<bool(unsigned key)> key;                           // kekunci pintasan semasa halaman memegang papan kekunci; true = dipakai
        std::function<void(const char *)> log;
    };

    explicit WebPages(const Setup &setup);
    ~WebPages();
    WebPages(const WebPages &) = delete;
    WebPages &operator=(const WebPages &) = delete;

    void open(int page, const std::string &address);
    void close(int page);
    void load(int page, const std::string &address);
    void show(int page, bool on);
    void focus(int page, bool on);
    void script(int page, const std::string &javascript);
    void show_all(bool on);
    void tools(int page, bool on);    // tetingkap alat pembangun halaman tu
    void answer(int page, bool yes);  // jawapan kepada "ask" (said): mikrofon

    void frame();         // setiap pusingan gelung acara
    void resize(int width, int height);
    void panel(bool open);  // panel mcui
    void away(bool on);     // tetingkap lain di depan: senyap, macam samp-cef

    bool holds() const;   // satu halaman memegang tetikus dan papan kekunci sekarang
    void mouse(UINT message, unsigned keys, unsigned data, int x, int y);  // macam WebLayer::mouse
    void take_keyboard();

private:
    struct Parts;
    std::unique_ptr<Parts> p_;
};
}  // namespace mcpc
