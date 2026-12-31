// C++17, platform/pc/launcher/launcher_settings.h, Windows (PC). malaycity.ini: apa yang pemain pilih dalam launcher. Had FPS, suis voice
// chat dan dua volumenya tiada di sini: teras SA-MP baca sendiri dari <data>/SAMP/sa-mp.cfg (source/samp/core/client_settings.h).
#pragma once

#include "ini_file.h"
#include "key_bindings.h"

#include <string>

namespace mcpc
{
struct WindowSize
{
    int width = 0, height = 0;

    static bool parse(const std::string &text, WindowSize &out);  // "1280x720"
    std::string text() const { return std::to_string(width) + "x" + std::to_string(height); }
};

class Settings
{
public:
    explicit Settings(const std::string &path);
    bool save();  // kunci lain dalam fail dikekalkan
    bool first_time() const { return first_time_; }

    static bool valid_name(const std::string &name);  // sama dengan NICK_RE index.html

    std::string name;
    std::string address;           // "host:port"; kosong = cari server ujian dalam rangkaian yang sama
    std::string data;              // folder data game; kosong = folder asal
    std::string device;            // hanya kalau Windows tiada MachineGuid
    std::string microphone;        // nama peranti voice chat; kosong = yang lalai dalam Windows
    bool samp = true;              // mati = GTA asal tanpa SA-MP
    bool full_screen = true;
    bool developer = false;
    WindowSize window{1280, 720};  // bila bukan seluruh skrin
    WindowSize picture;            // seluruh skrin: saiz gambar dunia (HUD dan UI sentiasa tajam); 0 x 0 = resolusi skrin
    int draw_distance = 100;       // 0..100
    int antialiasing = 0;          // 0, 2, 4
    int mouse = 40;                // kelajuan tetikus 1..100, skala dan lalai GTA
    bool fly_with_mouse = true, steer_with_mouse = false;
    Keys keys = usual_keys();

private:
    std::string path_;
    IniFile ini_;
    bool first_time_;
};
}  // namespace mcpc
