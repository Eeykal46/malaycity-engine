// C++, source/controls/pc_options.cpp, PC (MC_PC_CONTROLS)
// Tetapan launcher ke dalam tetapan GTA (menu jeda > Settings), dan balik bila pemain menukarnya di sana: satu nilai, dua tempat.
#include "mc_doors.h"
#include "pc_options.h"

#include "Code/FrontEnd/MobileSettings.h"

namespace
{
McPcOptions Used;
bool Started, Full;

void set(MobileSetting setting, int value)
{
    MobileSettings::Set(setting, value);
}
}  // namespace

// Menu_SwitchOffToGame, sejurus sebelum jarak pandang dipakai: sekali, bila game mula. GTA sudah membaca gta_sa.set
void mc_pc_use_options(void)
{
    if (Started)
        return;
    Started = true;
    Used = *mc_pc_options();
    if (MobileSettings::Get(MS_MouseSensitivityX) != Used.mouse)  // atas bawah kekal berlainan kalau pemain yang memilihnya dalam menu GTA
    {
        set(MS_MouseSensitivityX, Used.mouse);
        set(MS_MouseSensitivityY, Used.mouse);
    }
    set(MS_DrawDistance, Used.draw_distance);
    mc_pc_window_mode(Full);
    mc_pc_fly_with_mouse = Used.fly_with_mouse != 0;
    mc_pc_steer_with_mouse = Used.steer_with_mouse != 0;
}

// Dalam tetingkap, gambar dunia sentiasa sebesar tetingkapnya
void mc_pc_window_mode(bool full)
{
    Full = full;
    if (Started)
        set(MS_Resolution, full ? Used.picture : 100);
}

// Menu_SaveSettings
void mc_pc_keep_options(void)
{
    McPcOptions now = Used;
    now.mouse = MobileSettings::Get(MS_MouseSensitivityX);
    now.draw_distance = MobileSettings::Get(MS_DrawDistance);
    if (Full)
        now.picture = MobileSettings::Get(MS_Resolution);
    if (!Started || (now.mouse == Used.mouse && now.draw_distance == Used.draw_distance && now.picture == Used.picture))
        return;
    Used = now;
    mc_pc_options_changed(&Used);
}
