// C++17, platform/pc/setup/setup_window.h, Windows (PC). Tetingkap pemasang: satu kad tanpa bingkai (seret di mana-mana), tetikus dan papan
// kekunci (TAB, SPACE, ENTER, ESC), skala Windows setiap monitor. Rupa: setup_page.h; kerja: installer.h, dalam thread sendiri.
#pragma once

#include "installer.h"
#include "setup_page.h"

#include <windows.h>

#include <d2d1.h>
#include <wrl/client.h>

#include <string>
#include <thread>

namespace setup
{
class SetupWindow
{
public:
    SetupWindow(std::string versions, std::string folder);
    ~SetupWindow();
    bool open();
    void run();  // sampai ditutup, atau PLAY

private:
    static LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM w, LPARAM l);
    LRESULT handle(UINT message, WPARAM w, LPARAM l);
    void place(bool first);
    void paint();
    void redraw() { InvalidateRect(window_, nullptr, FALSE); }
    Control under(LPARAM client) const;
    void hover(Control c);
    void click(Control c);
    void key(WPARAM code);

    void look_at_folder();  // berapa yang perlu dimuat turun untuk folder ni
    void change_folder();
    void install();
    void installed(Installer::End end, const std::string &error);
    void play();

    template <class F> void later(F job);  // dari thread lain ke thread tetingkap

    Installer installer_;
    const std::string versions_;
    std::string folder_;
    Page page_;
    View view_;
    Microsoft::WRL::ComPtr<ID2D1HwndRenderTarget> target_;
    HWND window_ = nullptr;
    float scale_ = 1;
    bool tracking_ = false;
    int looked_ = 0;  // nombor soalan look_at_folder yang terakhir
    std::thread work_;
};
}  // namespace setup
