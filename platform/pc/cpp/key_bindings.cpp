// C++17, platform/pc/cpp/key_bindings.cpp, PC. Lihat key_bindings.h.
#include "key_bindings.h"

#include "mc_pc.h"

#include <SDL_mouse.h>
#include <SDL_scancode.h>

#include <algorithm>
#include <cstring>
#include <set>
#include <vector>

namespace mcpc
{
namespace
{
struct Input
{
    const char *code, *name;
    int id;       // SDL_Scancode, atau MC_PC_MOUSE + butang SDL
    int vk;       // kod kekunci maya Windows dalam WM_KEYDOWN, 0 = tetikus
    int windows;  // kod imbasan Windows; 0x100 = kekunci lanjutan
};
const Input Inputs[] = {
#define LETTER(c, windows) {"Key" #c, #c, SDL_SCANCODE_##c, #c[0], windows}
    LETTER(A, 0x1E), LETTER(B, 0x30), LETTER(C, 0x2E), LETTER(D, 0x20), LETTER(E, 0x12), LETTER(F, 0x21), LETTER(G, 0x22),
    LETTER(H, 0x23), LETTER(I, 0x17), LETTER(J, 0x24), LETTER(K, 0x25), LETTER(L, 0x26), LETTER(M, 0x32), LETTER(N, 0x31),
    LETTER(O, 0x18), LETTER(P, 0x19), LETTER(Q, 0x10), LETTER(R, 0x13), LETTER(S, 0x1F), LETTER(T, 0x14), LETTER(U, 0x16),
    LETTER(V, 0x2F), LETTER(W, 0x11), LETTER(X, 0x2D), LETTER(Y, 0x15), LETTER(Z, 0x2C),
#undef LETTER
#define DIGIT(d, windows, numpad) {"Digit" #d, #d, SDL_SCANCODE_##d, #d[0], windows}, {"Numpad" #d, "NUM " #d, SDL_SCANCODE_KP_##d, 0x60 + d, numpad}
    DIGIT(0, 0x0B, 0x52), DIGIT(1, 0x02, 0x4F), DIGIT(2, 0x03, 0x50), DIGIT(3, 0x04, 0x51), DIGIT(4, 0x05, 0x4B), DIGIT(5, 0x06, 0x4C),
    DIGIT(6, 0x07, 0x4D), DIGIT(7, 0x08, 0x47), DIGIT(8, 0x09, 0x48), DIGIT(9, 0x0A, 0x49),
#undef DIGIT
    {"Space", "SPACE", SDL_SCANCODE_SPACE, 0x20, 0x39},
    {"Enter", "ENTER", SDL_SCANCODE_RETURN, 0x0D, 0x1C},
    {"Tab", "TAB", SDL_SCANCODE_TAB, 0x09, 0x0F},
    {"CapsLock", "CAPS", SDL_SCANCODE_CAPSLOCK, 0x14, 0x3A},
    {"Backspace", "BACKSPACE", SDL_SCANCODE_BACKSPACE, 0x08, 0x0E},
    {"ShiftLeft", "L SHIFT", SDL_SCANCODE_LSHIFT, 0x10, 0x2A},
    {"ShiftRight", "R SHIFT", SDL_SCANCODE_RSHIFT, 0x10, 0x36},
    {"ControlLeft", "L CTRL", SDL_SCANCODE_LCTRL, 0x11, 0x1D},
    {"ControlRight", "R CTRL", SDL_SCANCODE_RCTRL, 0x11, 0x11D},
    {"AltLeft", "L ALT", SDL_SCANCODE_LALT, 0x12, 0x38},
    {"AltRight", "R ALT", SDL_SCANCODE_RALT, 0x12, 0x138},
    {"ArrowUp", "UP", SDL_SCANCODE_UP, 0x26, 0x148},
    {"ArrowDown", "DOWN", SDL_SCANCODE_DOWN, 0x28, 0x150},
    {"ArrowLeft", "LEFT", SDL_SCANCODE_LEFT, 0x25, 0x14B},
    {"ArrowRight", "RIGHT", SDL_SCANCODE_RIGHT, 0x27, 0x14D},
    {"Insert", "INSERT", SDL_SCANCODE_INSERT, 0x2D, 0x152},
    {"Delete", "DELETE", SDL_SCANCODE_DELETE, 0x2E, 0x153},
    {"Home", "HOME", SDL_SCANCODE_HOME, 0x24, 0x147},
    {"End", "END", SDL_SCANCODE_END, 0x23, 0x14F},
    {"PageUp", "PAGE UP", SDL_SCANCODE_PAGEUP, 0x21, 0x149},
    {"PageDown", "PAGE DN", SDL_SCANCODE_PAGEDOWN, 0x22, 0x151},
    {"Backquote", "`", SDL_SCANCODE_GRAVE, 0xC0, 0x29},
    {"Minus", "-", SDL_SCANCODE_MINUS, 0xBD, 0x0C},
    {"Equal", "=", SDL_SCANCODE_EQUALS, 0xBB, 0x0D},
    {"BracketLeft", "[", SDL_SCANCODE_LEFTBRACKET, 0xDB, 0x1A},
    {"BracketRight", "]", SDL_SCANCODE_RIGHTBRACKET, 0xDD, 0x1B},
    {"Backslash", "\\", SDL_SCANCODE_BACKSLASH, 0xDC, 0x2B},
    {"Semicolon", ";", SDL_SCANCODE_SEMICOLON, 0xBA, 0x27},
    {"Quote", "'", SDL_SCANCODE_APOSTROPHE, 0xDE, 0x28},
    {"Comma", ",", SDL_SCANCODE_COMMA, 0xBC, 0x33},
    {"Period", ".", SDL_SCANCODE_PERIOD, 0xBE, 0x34},
    {"Slash", "/", SDL_SCANCODE_SLASH, 0xBF, 0x35},
    {"NumpadAdd", "NUM +", SDL_SCANCODE_KP_PLUS, 0x6B, 0x4E},
    {"NumpadSubtract", "NUM -", SDL_SCANCODE_KP_MINUS, 0x6D, 0x4A},
    {"NumpadMultiply", "NUM *", SDL_SCANCODE_KP_MULTIPLY, 0x6A, 0x37},
    {"NumpadDivide", "NUM /", SDL_SCANCODE_KP_DIVIDE, 0x6F, 0x135},
    {"NumpadDecimal", "NUM .", SDL_SCANCODE_KP_PERIOD, 0x6E, 0x53},
    {"Mouse0", "MOUSE L", MC_PC_MOUSE + SDL_BUTTON_LEFT, 0, 0},
    {"Mouse1", "MOUSE M", MC_PC_MOUSE + SDL_BUTTON_MIDDLE, 0, 0},
    {"Mouse2", "MOUSE R", MC_PC_MOUSE + SDL_BUTTON_RIGHT, 0, 0},
    {"Mouse3", "MOUSE 4", MC_PC_MOUSE + SDL_BUTTON_X1, 0, 0},
    {"Mouse4", "MOUSE 5", MC_PC_MOUSE + SDL_BUTTON_X2, 0, 0},
};
constexpr int Count = sizeof(Inputs) / sizeof(*Inputs);

struct Action
{
    const char *name, *usual;
};
const Action Actions[] = {{"forward", "KeyW"}, {"backward", "KeyS"}, {"left", "KeyA"},      {"right", "KeyD"}, {"sprint", "Space"},
                          {"jump", "ShiftLeft"}, {"crouch", "KeyC"}, {"aim", "Mouse2"},     {"fire", "Mouse0"}, {"enter", "KeyF"},
                          {"passenger", "KeyG"}, {"lookback", "Mouse1"}, {"chat", "KeyT"}, {"list", "Tab"},   {"voice", "KeyB"}};

// Kawalan GTA dalam teks server ("Press ~k~~PED_FIREWEAPON~"): kekunci asalnya. SA-MP PC menulis nama kekunci pemain
const Action Controls[] = {
    {"PED_FIREWEAPON", "Mouse0"},
    {"PED_FIREWEAPON_ALT", "ControlLeft"},
    {"PED_LOCK_TARGET", "Mouse2"},
    {"PED_CYCLE_WEAPON_LEFT", "KeyQ"},
    {"PED_CYCLE_WEAPON_RIGHT", "KeyE"},
    {"PED_JUMPING", "ShiftLeft"},
    {"PED_SPRINT", "Space"},
    {"PED_DUCK", "KeyC"},
    {"PED_ANSWER_PHONE", "Tab"},
    {"PED_LOOKBEHIND", "Mouse1"},
    {"SNEAK_ABOUT", "AltLeft"},
    {"GO_FORWARD", "KeyW"},
    {"GO_BACK", "KeyS"},
    {"GO_LEFT", "KeyA"},
    {"GO_RIGHT", "KeyD"},
    {"CONVERSATION_YES", "KeyY"},
    {"CONVERSATION_NO", "KeyN"},
    {"GROUP_CONTROL_FWD", "KeyG"},
    {"GROUP_CONTROL_BWD", "KeyH"},
    {"CAMERA_CHANGE_VIEW_ALL_SITUATIONS", "KeyV"},
    {"VEHICLE_ENTER_EXIT", "KeyF"},
    {"VEHICLE_FIREWEAPON", "Mouse0"},
    {"VEHICLE_FIREWEAPON_ALT", "ControlLeft"},
    {"VEHICLE_ACCELERATE", "KeyW"},
    {"VEHICLE_BRAKE", "KeyS"},
    {"VEHICLE_HANDBRAKE", "Space"},
    {"VEHICLE_HORN", "KeyH"},
    {"VEHICLE_STEERLEFT", "KeyA"},
    {"VEHICLE_STEERRIGHT", "KeyD"},
    {"VEHICLE_STEERUP", "ArrowUp"},
    {"VEHICLE_STEERDOWN", "ArrowDown"},
    {"VEHICLE_LOOKLEFT", "KeyQ"},
    {"VEHICLE_LOOKRIGHT", "KeyE"},
    {"VEHICLE_LOOKBEHIND", "Mouse1"},
    {"VEHICLE_MOUSELOOK", "Mouse2"},
    {"VEHICLE_RADIO_STATION_UP", "Digit4"},
    {"VEHICLE_RADIO_STATION_DOWN", "KeyR"},
    {"VEHICLE_TURRETLEFT", "Numpad4"},
    {"VEHICLE_TURRETRIGHT", "Numpad6"},
    {"VEHICLE_TURRETUP", "Numpad8"},
    {"VEHICLE_TURRETDOWN", "Numpad2"},
    {"TOGGLE_SUBMISSIONS", "Digit2"},
    {"VEHICLE_SUBMISSIONS", "Digit2"},
};

int find_code(const std::string &code)
{
    for (int i = 0; i < Count; ++i)
        if (code == Inputs[i].code)
            return i;
    return -1;
}

int find_id(int id)
{
    for (int i = 0; i < Count; ++i)
        if (Inputs[i].id == id)
            return i;
    return -1;
}

int find_vk(int vk)
{
    for (int i = 0; vk && i < Count; ++i)
        if (Inputs[i].vk == vk)
            return i;
    return -1;
}

std::vector<int> same()
{
    std::vector<int> all(Count);
    for (int i = 0; i < Count; ++i)
        all[(size_t)i] = i;
    return all;
}

std::vector<int> &meaning()  // yang ditekan -> kekunci asal; pilih atur, jadi songsangnya juga satu lawan satu
{
    static std::vector<int> map = same();
    return map;
}

int source(int usual)  // kekunci asal -> yang perlu ditekan
{
    const std::vector<int> &map = meaning();
    return (int)(std::find(map.begin(), map.end(), usual) - map.begin());
}

std::string quoted(const char *text)
{
    std::string out = "\"";
    for (; *text; ++text)
        out += *text == '\\' || *text == '"' ? std::string("\\") + *text : std::string(1, *text);
    return out + '"';
}
}  // namespace

Keys usual_keys()
{
    Keys keys;
    for (const Action &a : Actions)
        keys[a.name] = a.usual;
    return keys;
}

bool valid_keys(const Keys &keys)
{
    std::set<std::string> used;
    for (const Action &a : Actions)
    {
        const auto k = keys.find(a.name);
        if (k == keys.end() || find_code(k->second) < 0 || !used.insert(k->second).second)
            return false;
    }
    return true;
}

std::string key_names_json()
{
    std::string out;
    for (const Input &i : Inputs)
        out += (out.empty() ? "{" : ",") + quoted(i.code) + ":" + quoted(i.name);
    return out + "}";
}

std::string keys_json(const Keys &keys)
{
    std::string out;
    for (const auto &k : keys)
        out += (out.empty() ? "{" : ",") + quoted(k.first.c_str()) + ":" + quoted(k.second.c_str());
    return out + "}";
}

void use_keys(const Keys &keys)
{
    std::vector<int> &map = meaning();
    map = same();
    if (!valid_keys(keys))
        return;
    for (const Action &a : Actions)
    {
        const int usual = find_code(a.usual), pressed = find_code(keys.at(a.name)), before = source(usual);
        std::swap(map[(size_t)pressed], map[(size_t)before]);
    }
}

std::string changed_keys_json()
{
    std::string out = "{";
    for (int i = 0; i < Count; ++i)
        if (Inputs[i].vk && source(i) != i && find_vk(Inputs[i].vk) == i)
            out += (out.size() > 1 ? ",\"" : "\"") + std::to_string(Inputs[i].vk) + "\":[" + quoted(Inputs[source(i)].name) + "," +
                   std::to_string(Inputs[source(i)].vk) + "]";
    return out + "}";
}
}  // namespace mcpc

using namespace mcpc;

extern "C" int mc_pc_key_meaning(int input)
{
    const int i = find_id(input);
    return i < 0 ? input : Inputs[meaning()[(size_t)i]].id;
}

extern "C" int mc_pc_key_source(int usual)
{
    const int i = find_id(usual);
    return i < 0 ? usual : Inputs[source(i)].id;
}

extern "C" int mc_pc_key_meaning_vk(int vk)
{
    const int i = find_vk(vk);
    return i < 0 ? vk : Inputs[meaning()[(size_t)i]].vk;
}

extern "C" int mc_pc_key_vk(int input)
{
    const int i = find_id(input);
    return i < 0 ? 0 : Inputs[i].vk;
}

extern "C" int mc_pc_key_windows(int input)
{
    const int i = find_id(input);
    return i < 0 ? 0 : Inputs[i].windows;
}

extern "C" const char *mc_pc_key_label(int input)
{
    const int i = find_id(input);
    return i < 0 ? "" : Inputs[i].name;
}

extern "C" const char *mc_pc_control_key(const char *control)
{
    for (const Action &c : Controls)
        if (!std::strcmp(control, c.name))
            return Inputs[source(find_code(c.usual))].name;
    return nullptr;
}
