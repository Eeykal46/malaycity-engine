// C++, source/samp/core/gta_text.cpp, semua platform.
// Teks skrin GTA dari server: lihat gta_text.h. Rujukan: client Android lama samp/game/game.cpp (CGame::DisplayGameText,
// MC_FixTildes, MC_ReplaceKeyTokens) + R5 CGame::DisplayGameText (aksara kawalan -> ruang).
#include "gta_text.h"

#include "game.h"

#include <cstring>

namespace mcsamp
{
namespace
{
// Label butang untuk token kawalan SA-MP (client lama, 22 Okt). PC: nama kekunci pemain (game::control_key).
// Kurungan biasa: fon GTA lukis '[' jadi '&' dan ']' jadi bintang (gambar uji client lama 23 Okt).
struct KeyLabel
{
    const char *control;
    const char *label;
};

const KeyLabel KeyLabels[] = {
    {"PED_FIREWEAPON_ALT", "FIRE 2"},
    {"PED_FIREWEAPON", "FIRE"},
    {"PED_LOCK_TARGET", "AIM"},
    {"PED_CYCLE_WEAPON_RIGHT", "NEXT WEAPON"},
    {"PED_CYCLE_WEAPON_LEFT", "PREV WEAPON"},
    {"PED_JUMPING", "JUMP"},
    {"PED_SPRINT", "SPRINT"},
    {"PED_DUCK", "CROUCH"},
    {"SNEAK_ABOUT", "WALK"},
    {"PED_ANSWER_PHONE", "ACTION"},
    {"PED_LOOKBEHIND", "LOOK BEHIND"},
    {"PED_CENTER_CAMERA_BEHIND_PLAYER", "CENTER CAM"},
    {"VEHICLE_ENTER_EXIT", "ENTER"},
    {"CONVERSATION_YES", "YES"},
    {"CONVERSATION_NO", "NO"},
    {"GROUP_CONTROL_FWD", "GROUP+"},
    {"GROUP_CONTROL_BWD", "GROUP-"},
    {"GO_FORWARD", "UP"},
    {"GO_BACK", "DOWN"},
    {"GO_LEFT", "LEFT"},
    {"GO_RIGHT", "RIGHT"},
    {"VEHICLE_FIREWEAPON_ALT", "CAR FIRE 2"},
    {"VEHICLE_FIREWEAPON", "CAR FIRE"},
    {"VEHICLE_ACCELERATE", "GAS"},
    {"VEHICLE_BRAKE", "BRAKE"},
    {"VEHICLE_HANDBRAKE", "HANDBRAKE"},
    {"VEHICLE_HORN", "HORN"},
    {"VEHICLE_SUBMISSIONS", "MISSION"},
    {"TOGGLE_SUBMISSIONS", "MISSION"},
    {"VEHICLE_LOOKLEFT", "LOOK LEFT"},
    {"VEHICLE_LOOKRIGHT", "LOOK RIGHT"},
    {"VEHICLE_LOOKBEHIND", "LOOK BEHIND"},
    {"VEHICLE_MOUSELOOK", "LOOK"},
    {"VEHICLE_RADIO_STATION_UP", "RADIO+"},
    {"VEHICLE_RADIO_STATION_DOWN", "RADIO-"},
    {"VEHICLE_RADIO_TRACK_SKIP", "SKIP"},
    {"VEHICLE_TURRETLEFT", "TURRET LEFT"},
    {"VEHICLE_TURRETRIGHT", "TURRET RIGHT"},
    {"VEHICLE_TURRETUP", "TURRET UP"},
    {"VEHICLE_TURRETDOWN", "TURRET DOWN"},
    {"VEHICLE_STEERLEFT", "LEFT"},
    {"VEHICLE_STEERRIGHT", "RIGHT"},
    {"VEHICLE_STEERUP", "UP"},
    {"VEHICLE_STEERDOWN", "DOWN"},
    {"CAMERA_CHANGE_VIEW_ALL_SITUATIONS", "CAMERA"},
    {"PED_1RST_PERSON_LOOK_LEFT", "LOOK LEFT"},
    {"PED_1RST_PERSON_LOOK_RIGHT", "LOOK RIGHT"},
};

// "~k~~NAMA~" -> "MOUSE L" (papan kekunci PC) atau "(LABEL)"; nama tak dikenali -> "(NAMA DENGAN RUANG)" (24 aksara pertama), macam client lama
std::string replace_key_tokens(const std::string &s)
{
    if (s.find("~k~~") == std::string::npos)
        return s;
    std::string out;
    size_t i = 0;
    while (i < s.size())
    {
        if (s.compare(i, 4, "~k~~") == 0)
        {
            const size_t name = i + 4;
            const size_t end = s.find('~', name);
            if (end != std::string::npos && end > name)
            {
                const std::string control = s.substr(name, end - name);
                i = end + 1;
                if (const char *key = game::control_key(control.c_str()))
                {
                    out += key;
                    continue;
                }
                const char *label = nullptr;
                for (const KeyLabel &k : KeyLabels)
                    if (control == k.control)
                    {
                        label = k.label;
                        break;
                    }
                out += '(';
                if (label)
                    out += label;
                else
                    for (size_t k = 0; k < control.size() && k < 24; k++)
                        out += control[k] == '_' ? ' ' : control[k];
                out += ')';
                continue;
            }
        }
        out += s[i++];
    }
    return out;
}

// '~' dipasangkan dari kiri; yang tiada pasangan jadi ruang (client lama MC_FixTildes)
void fix_tildes(std::string &s)
{
    for (size_t i = 0; i < s.size(); i++)
    {
        if (s[i] != '~')
            continue;
        const size_t close = s.find('~', i + 1);
        if (close == std::string::npos)
        {
            s[i] = ' ';
            break;
        }
        i = close;
    }
}
}  // namespace

std::string gta_screen_text(const char *text, size_t max_length)
{
    std::string s;
    for (size_t i = 0; text && text[i] && i < max_length; i++)
    {
        const unsigned char c = (unsigned char)text[i];
        s += c < ' ' ? ' ' : (char)c;  // termasuk \n: CFont ukur aksara 10 di luar jadual lebar (baris baru GTA = ~n~)
    }
    s = replace_key_tokens(s);
    fix_tildes(s);
    size_t end = s.size();
    while (end > 0 && s[end - 1] == ' ')
        end--;
    if (end > 0)
        s.resize(end);
    return s;
}

std::string chat_line_text(const char *text)
{
    std::string s = text ? text : "";
    for (char &c : s)
        if ((unsigned char)c < ' ')
            c = ' ';
    return replace_key_tokens(s);
}

std::string label_text(const char *text)
{
    constexpr size_t Limit = 400;
    std::string s = text ? text : "";
    if (s.size() >= Limit)
        return s;
    std::string t = replace_key_tokens(s);
    return t.size() < Limit ? t : s;
}
}  // namespace mcsamp
