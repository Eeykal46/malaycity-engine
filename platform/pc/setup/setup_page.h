// C++17, platform/pc/setup/setup_page.h, Windows (PC). Rupa pemasang: "SATU KAD", reka bentuk nombor 1 yang dipilih 1 Jan 2027
// (tools/demo/demo_setup.html). Dilukis dengan Direct2D + DirectWrite, bukan WebView2: di sebahagian PC, WebView2 baru akan dipasang oleh
// pemasang ni. Ukuran dalam piksel halaman 900 x 506; skala = piksel skrin setiap piksel halaman (tetingkap: setup_window.cpp).
#pragma once

#include <windows.h>

#include <d2d1.h>

#include <memory>
#include <string>

namespace setup
{
enum class Step
{
    Start,
    Installing,
    Ready
};

enum class Control  // susunan TAB
{
    None,
    Change,
    Shortcut,
    Main,  // INSTALL, kemudian PLAY
    Close
};

struct View
{
    Step step = Step::Start;
    std::wstring folder, size;  // Start
    bool shortcut = true;       // Start
    std::wstring doing;         // Installing: nama fail
    double part = 0;            // Installing: 0..1
    std::wstring ready;         // Ready
    Control under = Control::None, pressed = Control::None;
    Control focus = Control::None;  // selain None hanya bila papan kekunci dipakai
};

constexpr float PageWidth = 900, PageHeight = 506;

struct Box
{
    float left = 0, top = 0, right = 0, bottom = 0;
    bool has(float x, float y) const { return x >= left && x < right && y >= top && y < bottom; }
};
Box box_of(Control control, Step step);  // kosong = tiada dalam keadaan ni
Control control_at(Step step, float x, float y);

class Page
{
public:
    Page();
    ~Page();
    bool open();  // false = Direct2D tak dapat dibuka
    ID2D1Factory *factory() const;
    // Sasaran 96 DPI (satu unit = satu piksel skrin). Antara BeginDraw dan EndDraw
    void draw(ID2D1RenderTarget *target, float scale, const View &view);
    void forget();  // sasaran akan ditukar atau hilang: buang yang dibuat untuknya

private:
    struct Paint;
    std::unique_ptr<Paint> paint_;
};
}  // namespace setup
