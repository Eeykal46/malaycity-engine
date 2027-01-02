// C++17, platform/pc/webview/web_layer.h, Windows 10 1903 ke atas (PC).
// Satu halaman web (Microsoft Edge WebView2).
//
// UI dalam game: halaman lutsinar tanpa tetingkap sendiri. Ia dilukis ke dalam "visual" Windows, dan dari situ ada dua jalan ke skrin yang boleh
// ditukar bila-bila masa:
//   dalam gambar  WebPicture (web_picture.h) ambil gambar halaman dan game melukisnya sendiri sebelum frame dihantar. Rakaman OBS dan gambar
//                 F8 nampak UI. Perlu game yang sedang melukis
//   atas tetingkap  Windows sendiri menindan halaman atas tetingkap: terus bergerak walaupun game sibuk memuat dan tak melukis apa-apa
// Launcher (Setup::whole_window): halaman biasa yang memenuhi tetingkap; tetikus dan papan kekunci terus ke Edge.
//
// Semua fungsi: thread tetingkap (yang mengepam mesej Windows), kecuali yang ditanda lain.
#pragma once

#include <windows.h>

#include <functional>
#include <memory>
#include <string>
#include <vector>

struct IInspectable;

namespace mcpc
{
struct WebHost;  // webview2_parts.h

struct Area  // pecahan tetingkap, 0 - 1
{
    float x, y, w, h;
};

class WebLayer
{
public:
    struct Setup
    {
        HWND window = nullptr;
        bool whole_window = false;    // launcher: bukan lapisan lutsinar
        int width = 0, height = 0;    // kawasan gambar tetingkap, piksel
        double scale = 1;             // piksel skrin bagi setiap piksel CSS
        std::string browser_files;    // folder tulis milik WebView2
        std::string pages;            // folder yang dihidang sebagai https://malaycity.app/
        std::string first;            // halaman pertama dalam folder tu
        std::string script;           // JS yang jalan sebelum setiap halaman, selepas window.mcNative wujud
        std::function<void(const std::string &event, const std::string &json)> receive;  // window.mcNative.send
        std::function<void(bool)> modal;                                                 // window.mcNative.setModal
        std::function<void(int why)> pointer;                                            // window.mcNative.setPointer: 0 = penunjuk tak diperlukan
        std::function<void(bool page)> keyboard;                                         // papan kekunci sudah sampai ke halaman / balik ke tetingkap
        std::function<void(unsigned)> cursor;                                            // rupa penunjuk atas halaman, nombor IDC_*
        std::function<void(bool ok)> ready;                                              // halaman siap dimuat, atau WebView2 tak boleh dipakai
        std::function<void(const char *)> log;
    };

    WebLayer();
    ~WebLayer();
    WebLayer(const WebLayer &) = delete;
    WebLayer &operator=(const WebLayer &) = delete;

    // Versi WebView2 di PC ni, kosong = belum dipasang
    static std::string runtime_version();

    // Mula membuka halaman; Setup::ready dipanggil kemudian. false = tak boleh mula langsung
    bool start(const Setup &setup);
    void stop();

    void resize(int width, int height, double scale);
    void open(const std::string &page);
    void script(const std::string &javascript);
    void send(const char *event, const char *json);  // MC.recv(event, json); disimpan sampai halaman siap dimuat
    void ask(const std::string &javascript, std::function<void(bool yes)> answer);  // jawapan datang kemudian; tiada halaman = false terus
    void visible(bool on);
    void on_top(bool on);                            // true = Windows menindan halaman atas tetingkap

    // Milik halaman? Panel terbuka (setModal), atau titik dalam kawasan panas (setHot / setHots)
    bool takes(int x, int y) const;
    bool panel() const;  // setModal(true)
    // Tetikus ke halaman. message = WM_MOUSEMOVE, WM_LBUTTONDOWN, ..., keys = MK_*, data = roda atau butang X
    void mouse(UINT message, unsigned keys, unsigned data, int x, int y);
    // Papan kekunci ke halaman (kotak teks) atau balik ke tetingkap game. Halaman hanya memegangnya bila diberi di sini, lewat setModal(true)
    // atau showIme(): klik biasa pada butang halaman tak mengambilnya daripada game
    void keyboard(bool page);
    bool has_keyboard() const;

    // Untuk WebPicture: Windows.Graphics.Capture.GraphicsCaptureItem, null = halaman belum siap dimuat atau tak boleh di PC ni. Bertukar bila
    // saiz tetingkap bertukar. Penunjuknya sah sampai WebLayer dimusnahkan, jadi thread lukisan boleh memakainya terus
    IInspectable *capture_item() const;

    // Untuk WebPages (web_pages.h). environment null = pelayar belum ada, atau baru mati dan sedang dibuka semula
    WebHost host() const;

private:
    struct Parts;
    std::shared_ptr<Parts> p_;
};
}  // namespace mcpc
