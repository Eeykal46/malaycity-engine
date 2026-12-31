// C++17, platform/pc/webview/web_picture.h, Windows 10 1903 ke atas (PC).
// Gambar halaman UI (web_layer.h) dilukis oleh game sendiri, dalam frame yang sama dengan dunia. Semua fungsi: thread lukisan, dengan konteks
// OpenGL ES (ANGLE) terikat.
//   Windows.Graphics.Capture beri gambar baru hanya bila halaman berubah -> disalin ke tekstur kongsi (peranti Direct3D sendiri, jadi thread
//   dan keadaan ANGLE tak disentuh) -> salinan yang GPU dah siapkan dilukis menutup seluruh skrin. Tiada tunggu GPU dalam frame game.
#pragma once

#include <functional>
#include <memory>

struct IInspectable;

namespace mcpc
{
class WebPicture
{
public:
    struct Numbers  // sejak kali terakhir ditanya
    {
        unsigned frames, pictures;  // frame game yang dilukis, gambar halaman yang baru
        double take_ms, draw_ms;    // purata masa CPU setiap frame: ambil + salin, dan lukis
    };

    explicit WebPicture(std::function<void(const char *)> log);
    ~WebPicture();
    WebPicture(const WebPicture &) = delete;
    WebPicture &operator=(const WebPicture &) = delete;

    // Sejurus sebelum frame dihantar ke skrin. item = WebLayer::capture_item(); yang baru = gambar pada saiz baru. false = belum ada gambar
    // halaman, atau tak boleh di PC ni
    bool draw(IInspectable *item, int width, int height);
    bool failed() const;  // PC ni tak boleh: guna WebLayer::on_top
    void close();
    Numbers numbers();

private:
    struct Parts;
    std::unique_ptr<Parts> p_;
};
}  // namespace mcpc
