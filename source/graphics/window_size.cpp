// C++, source/graphics/window_size.cpp, PC (MC_PC_CONTROLS). Tetingkap ditarik, dibesarkan, atau ALT+ENTER semasa game berjalan.
// GTA mudah alih membaca saiz skrin sekali sahaja, masa mula. Kamera, HUD dan radar kemudian dikira setiap frame dari RsGlobal, jadi cukup
// memberitahunya sekali lagi antara dua frame. Gambar dunia dibuat semula oleh Idle sendiri.
#include "mc_doors.h"

#include "Code/FrontEnd/TouchInterface.h"
#include "Code/skeleton/skeleton.h"

#include <cmath>
#include <cstring>

extern "C" void mc_log(const char *format, ...);

extern int windowSize[2];  // ANDMain.cpp: OS_ScreenGetWidth, OS_ScreenGetHeight

namespace
{
// Bentuk skrin yang susun atur GTA bergantung padanya
struct Shape
{
    bool wide;      // CTouchInterface::LoadDefaultConfigFile: satu fail untuk skrin lebar, satu untuk 4:3
    float smaller;  // radar dan HUD: mc_pc_fit_widget
    bool operator!=(const Shape &other) const { return wide != other.wide || smaller != other.smaller; }
};

Shape shape()
{
    const float aspect = (float)RsGlobal.screenWidth / RsGlobal.screenHeight;
    return {aspect >= 1.5f, std::fmin(1.0f, 2.0f / aspect)};
}
}  // namespace

// Saiz radar dan HUD (nyawa, senjata, duit) ikut lebar skrin, tempatnya ikut tinggi: pada monitor lebih lebar dari 2:1 (21:9, 32:9) atasnya
// terpotong. Di situ kedua-duanya dikecilkan ke dalam penjurunya
void mc_pc_fit_widget(const char *position, float *place)
{
    const bool radar = !strcmp(position, "WIDGET_POSITION_RADAR");
    if (!radar && strcmp(position, "WIDGET_POSITION_PLAYER_INFO"))
        return;
    const float smaller = shape().smaller;
    place[0] = radar ? place[0] * smaller : 640.0f - (640.0f - place[0]) * smaller;
    place[2] *= smaller;
    place[3] *= smaller;
}

void mc_pc_follow_window(void)
{
    static int full = -1;
    int width, height;
    const int full_now = mc_pc_window_now(&width, &height);
    if (full != full_now)
    {
        full = full_now;
        mc_pc_window_mode(full != 0);
    }
    if (width <= 0 || height <= 0 || (width == RsGlobal.screenWidth && height == RsGlobal.screenHeight))
        return;

    const Shape before = shape();
    windowSize[0] = width;
    windowSize[1] = height;
    RwRect all = {0, 0, width, height};
    RsEventHandler(rsCAMERASIZE, &all);
    if (shape() != before)
    {
        CTouchInterface::LoadTouchControls();
        if (CTouchInterface::GetWidget(CTouchInterface::WIDGET_RADAR))
            CTouchInterface::CreateAll();
    }
    mc_log("window: %dx%d%s", width, height, full ? ", full screen" : "");
}
