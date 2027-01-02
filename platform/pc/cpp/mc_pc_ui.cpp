// C++17, platform/pc/cpp/mc_pc_ui.cpp, Windows (PC). Lapisan UI dalam game: halaman mcui (source/ui/mcui, fail yang sama dengan telefon) lewat
// WebView2 (platform/pc/webview). Padanan UiOverlay.java dan MCUiOverlay.swift.
//
// Halaman dari server (CEF, mc_pc_web.cpp) digantung pada lapisan yang sama; yang difokus memegang tetikus dan papan kekunci, macam panel mcui.
//
// Tiga thread: tetingkap (acara Windows; halaman miliknya), game (MainThread: logik GTA dan SA-MP) dan lukisan (OpenGL). Semasa memuat, GTA
// menyekat thread tetingkap bersaat-saat tanpa menghantar frame, jadi Windows sendiri menindan halaman atas tetingkap dan skrin muat terus
// bergerak. Sebaik game berjalan macam biasa, halaman masuk ke dalam gambar game (rakaman OBS dan gambar skrin game nampak UI).
#include "key_bindings.h"
#include "mc_pc.h"
#include "mc_pc_web.h"
#include "mc_samp.h"
#include "mc_system.h"
#include "web_layer.h"
#include "web_picture.h"

#include <GLES2/gl2.h>
#include <SDL.h>

#include <algorithm>
#include <atomic>
#include <bitset>
#include <cstdio>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace
{
using mcpc::WebLayer;
using mcpc::WebPages;

const DWORD WaitForPage = 15000;  // ms, sebelum GTA mula memuat
const size_t MostWaiting = 1024;

enum class PageState
{
    None,     // belum dibuka, atau PC ni tak boleh: event dibuang
    Opening,
    Open
};

// Sebab halaman perlukan penunjuk walaupun tiada panel yang memegang papan kekunci (mcNative.setPointer, source/ui/mcui/pc.js)
enum Pointer
{
    PointerNone,
    PointerAlways,
    PointerMenu,   // menu server: hanya bila server membekukan pemain, selain tu tetikus masih kamera macam SA-MP PC
    PointerEditor  // pilih + edit objek: SPACE ditahan = pusing kamera
};

std::atomic<DWORD> WindowThread{0};
std::unique_ptr<WebLayer> Page;
std::unique_ptr<WebPages> Pages;  // dari server; null = server belum membuka satu pun
PageState State = PageState::None;
int Width, Height;
int WantsPointer;
bool OnTop, PageHasMouse, ServerPageHasMouse, EscapeForGame;
Uint32 HeldOnPage;            // butang tetikus yang ditekan atas halaman: lepasnya milik halaman juga
std::bitset<256> VoiceKeys;   // kekunci yang voice chat tahu sedang ditekan

HWND GameWindow;

// T membuka kotak chat dalam proses lain (Edge), jadi papan kekunci sampai ke situ beberapa frame kemudian. Huruf yang ditaip dalam masa tu milik
// kotak chat: ia disimpan di sini dan dihantar bila kotak siap, dan game tak nampak apa-apa (dulu "/s10" sejurus selepas T = pemain naik kereta)
struct
{
    bool on;
    bool own_letter;   // aksara yang dibuat oleh T itu sendiri
    DWORD since;
    DWORD asked;       // bila halaman minta papan kekunci
    std::string text;  // UTF-8; \n = ENTER, \b = BACKSPACE, \x1b = ESC
} Early;
const DWORD MostEarly = 3000;    // ms: halaman yang tak menjawab tak boleh menahan papan kekunci
const size_t MostLetters = 512;

struct Key
{
    int scancode;  // SDL
    unsigned code;  // Windows; 0x100 = kekunci lanjutan
};
// Masih ditekan bila halaman memulangkan papan kekunci: pemain sudah mahu berjalan. Kekunci asal
const int Walking[] = {SDL_SCANCODE_W,      SDL_SCANCODE_A,  SDL_SCANCODE_S,    SDL_SCANCODE_D,     SDL_SCANCODE_SPACE,
                       SDL_SCANCODE_LSHIFT, SDL_SCANCODE_UP, SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT, SDL_SCANCODE_DOWN};
// Kekunci yang menghantar atau menutup sesuatu di halaman: ulangannya (Windows mengulang kekunci yang ditahan) bukan arahan game
struct
{
    Key key;
    bool held;
} Closing[] = {{{SDL_SCANCODE_RETURN, 0x1C}, false}, {{SDL_SCANCODE_KP_ENTER, 0x11C}, false}, {{SDL_SCANCODE_ESCAPE, 0x01}, false}, {{SDL_SCANCODE_TAB, 0x0F}, false}};

std::mutex Lock;
std::vector<std::pair<std::string, std::string>> Waiting;  // event dari mana-mana thread
bool Refused;                                              // halaman takkan ada: jangan simpan lagi

// thread tetingkap -> thread lukisan
std::atomic<IInspectable *> Item{nullptr};
std::atomic<bool> Shown{true}, InPicture{false};
// thread lukisan -> thread tetingkap
std::atomic<unsigned> Painted{0};
std::atomic<bool> NoPicture{false};
std::atomic<bool> NoGpu{false};  // Windows melukis dengan CPU (tiada pemacu kad grafik)

void log_line(const char *text)
{
    mc_log("%s", text);
}

// Halaman setinggi 760 piksel CSS pada setiap resolusi, macam HUD GTA. Tetingkap kecil atau skrin menegak: tulisan jangan jadi terlalu kecil,
// dan halaman jangan jadi lebih sempit daripada 900
double page_scale(int width, int height)
{
    return std::max(0.9, std::min(height / 760.0, width / 900.0));
}

std::string quoted(const std::string &text)  // rentetan JavaScript
{
    std::string out = "\"";
    for (const char c : text)
    {
        if ((unsigned char)c >= 0x20 && c != '"' && c != '\\')
        {
            out += c;
            continue;
        }
        char code[8];
        snprintf(code, sizeof(code), "\\x%02x", (unsigned)(unsigned char)c);
        out += code;
    }
    return out + '"';
}

unsigned virtual_key(const Key &key)
{
    return MapVirtualKeyW(key.code & 0x100 ? 0xE000 | (key.code & 0xFF) : key.code, MAPVK_VSC_TO_VK_EX);
}

bool finger_on(const Key &key)
{
    const unsigned vk = virtual_key(key);
    return vk && (GetAsyncKeyState((int)vk) & 0x8000);
}

void release_voice()
{
    for (int code = 0; code < (int)VoiceKeys.size(); ++code)
        if (VoiceKeys[(size_t)code])
            mc_samp_voice_key(code, 0);
    VoiceKeys.reset();
}

void voice_key(int code, bool down)
{
    if (code <= 0 || code >= (int)VoiceKeys.size() || down == VoiceKeys[(size_t)code] || (down && (!Shown || Early.on || mc_samp_panel_open())))
        return;
    VoiceKeys[(size_t)code] = down;
    mc_samp_voice_key(code, down);
}

// Voice chat: skrip server menamakan kekuncinya dengan kod kekunci maya Windows (SvAddKey), jadi ia dibaca dari mesej Windows sendiri
void SDLCALL windows_message(void *, void *window, unsigned int message, Uint64 code, Sint64 more)
{
    if (window != GameWindow || code >= VoiceKeys.size())
        return;
    if (message == WM_KEYUP || message == WM_SYSKEYUP)
        voice_key(mc_pc_key_meaning_vk((int)code), false);
    else if (message == WM_KEYDOWN && !(more & 1 << 30))
        voice_key(mc_pc_key_meaning_vk((int)code), true);
}

void page_has_keyboard()
{
    SDL_ResetKeyboard();  // lepasnya pergi ke halaman, jadi SDL (dan game) mesti dilepaskan di sini
    release_voice();
    if (!Early.on)
        return;
    Early.on = false;
    if (!Early.text.empty())
        Page->script("window.MC&&MC.type(" + quoted(Early.text) + ")");
}

void game_has_keyboard()
{
    if (GetForegroundWindow() != GameWindow)
        return;
    for (auto &c : Closing)
        c.held = finger_on(c.key);
    const Uint8 *known = SDL_GetKeyboardState(nullptr);
    for (const int usual : Walking)  // lewat tetingkap, supaya SDL nampak lepasnya juga
    {
        const Key key = {mc_pc_key_source(usual), (unsigned)mc_pc_key_windows(mc_pc_key_source(usual))};
        if (key.code && !known[key.scancode] && finger_on(key))
            PostMessageW(GameWindow, WM_KEYDOWN, virtual_key(key), (LPARAM)(1 | (key.code & 0xFF) << 16 | (key.code & 0x100) << 16));
    }
}

void open_chat(int input, int meaning)
{
    Early.on = true;
    Early.own_letter = meaning != SDL_SCANCODE_F6;
    Early.since = GetTickCount();
    Early.asked = 0;
    Early.text.clear();
    const char *const key = meaning == SDL_SCANCODE_F6 ? "f6" : mc_pc_key_label(input);  // huruf yang ditahan bukan sebahagian daripada ayat
    Page->ask("!!(window.MC&&MC.key('chat'," + quoted(key) + "))", [](bool opened) {
        if (!opened)
            Early.on = false;
    });
}

// ALT+TAB, macam SA-MP PC: chat dan senarai pemain ditutup (teks yang ditaip kekal), dialog menunggu
void window_left()
{
    release_voice();
    Early.on = false;
    if (State == PageState::Open)
        Page->script("window.MC&&MC.away()");
}

// Kekunci yang dibaca SA-MP sendiri (source/samp/core/hotkeys.cpp)
const char *samp_key(int scancode)
{
    switch (scancode)
    {
    case SDL_SCANCODE_F4: return SDL_GetModState() & KMOD_ALT ? nullptr : "f4";
    case SDL_SCANCODE_F5: return "f5";
    case SDL_SCANCODE_F7: return "f7";
    case SDL_SCANCODE_F9: return "f9";
    case SDL_SCANCODE_F10: return "f10";
    case SDL_SCANCODE_LEFT: return "left";
    case SDL_SCANCODE_RIGHT: return "right";
    case SDL_SCANCODE_LSHIFT:
    case SDL_SCANCODE_RSHIFT: return "shift";
    default: return nullptr;
    }
}

void early_key(int scancode)
{
    Early.own_letter = false;
    if (Early.text.size() >= MostLetters)
        return;
    switch (scancode)
    {
    case SDL_SCANCODE_RETURN:
    case SDL_SCANCODE_KP_ENTER: Early.text += '\n'; break;
    case SDL_SCANCODE_BACKSPACE: Early.text += '\b'; break;
    case SDL_SCANCODE_ESCAPE: Early.text += '\x1b'; break;
    }
}

void refuse()
{
    State = PageState::None;
    const std::lock_guard<std::mutex> hold(Lock);
    Refused = true;
    Waiting.clear();
}

void send_waiting()
{
    if (State != PageState::Open)
        return;
    std::vector<std::pair<std::string, std::string>> now;
    {
        const std::lock_guard<std::mutex> hold(Lock);
        now.swap(Waiting);
    }
    for (const auto &event : now)
        Page->send(event.first.c_str(), event.second.c_str());
}

void page_ready(bool good)
{
    if (!good)
    {
        mc_log("UI: there is no page, the game goes on without its menus and chat");
        return refuse();
    }
    State = PageState::Open;
    Item = Page->capture_item();
    Page->send("keys", mcpc::changed_keys_json().c_str());
    send_waiting();
}

void page_cursor(unsigned id)
{
    static const struct
    {
        unsigned id;
        SDL_SystemCursor kind;
    } kinds[] = {{32513, SDL_SYSTEM_CURSOR_IBEAM},  {32649, SDL_SYSTEM_CURSOR_HAND},     {32646, SDL_SYSTEM_CURSOR_SIZEALL},
                 {32644, SDL_SYSTEM_CURSOR_SIZEWE}, {32645, SDL_SYSTEM_CURSOR_SIZENS},   {32642, SDL_SYSTEM_CURSOR_SIZENWSE},
                 {32643, SDL_SYSTEM_CURSOR_SIZENESW}, {32648, SDL_SYSTEM_CURSOR_NO},     {32515, SDL_SYSTEM_CURSOR_CROSSHAIR}};
    static SDL_Cursor *made[SDL_NUM_SYSTEM_CURSORS];
    SDL_SystemCursor kind = SDL_SYSTEM_CURSOR_ARROW;
    for (const auto &k : kinds)
        if (k.id == id)
            kind = k.kind;
    if (!made[kind])
        made[kind] = SDL_CreateSystemCursor(kind);
    SDL_SetCursor(made[kind]);
}

bool server_page_holds()
{
    return Pages && Pages->holds();
}

unsigned mouse_keys()
{
    const Uint32 b = SDL_GetMouseState(nullptr, nullptr);
    return (b & SDL_BUTTON_LMASK ? MK_LBUTTON : 0u) | (b & SDL_BUTTON_RMASK ? MK_RBUTTON : 0u) | (b & SDL_BUTTON_MMASK ? MK_MBUTTON : 0u);
}

bool page_takes(int x, int y)
{
    return server_page_holds() || Page->takes(x, y);
}

void page_mouse(UINT message, unsigned data, int x, int y)
{
    if (server_page_holds())
        Pages->mouse(message, mouse_keys(), data, x, y);
    else
        Page->mouse(message, mouse_keys(), data, x, y);
}

void mouse_left_page()
{
    if (!PageHasMouse)
        return;
    PageHasMouse = false;
    Page->mouse(WM_MOUSELEAVE, 0, 0, 0, 0);
    page_cursor(0);
}

// Kekunci pintasan semasa halaman dari server memegang papan kekunci: yang ni tetap sampai, macam samp-cef (F7, F8) dan macam mcui
bool server_page_key(unsigned key)
{
    const bool alt = GetKeyState(VK_MENU) < 0;
    if (key == VK_F7)
    {
        mc_samp_key("f7", 1);
        mc_samp_key("f7", 0);
    }
    else if (key == VK_F8)
        mc_pc_picture_ask();
    else if (key == VK_RETURN && alt)
        mc_pc_window_switch();
    else if (key == VK_F4 && alt)
        PostMessageW(GameWindow, WM_SYSCOMMAND, SC_CLOSE, 0);
    else
        return false;
    return true;
}

// Butang sisi tetikus dengan penunjuk nampak: halaman tak menerimanya, tapi ia boleh jadi kekunci chat, senarai pemain atau bercakap
bool side_button(int button, bool down)
{
    const int meaning = mc_pc_key_meaning(MC_PC_MOUSE + button);
    voice_key(mc_pc_key_vk(meaning), down);
    if (down && Shown && mc_samp_active() && (meaning == SDL_SCANCODE_T || meaning == SDL_SCANCODE_TAB))
        Page->script(meaning == SDL_SCANCODE_T ? "window.MC&&MC.key('chat','')" : "window.MC&&MC.key('players')");
    return down;
}

bool mouse_button(const SDL_MouseButtonEvent &e)
{
    const bool down = e.state == SDL_PRESSED;
    if (e.button > SDL_BUTTON_RIGHT)
        return server_page_holds() || side_button(e.button, down);
    if (down ? !page_takes(e.x, e.y) : !(HeldOnPage & SDL_BUTTON(e.button)))
        return false;
    if (down)
        HeldOnPage |= SDL_BUTTON(e.button);
    else
        HeldOnPage &= ~SDL_BUTTON(e.button);
    const bool twice = down && e.clicks > 1 && e.clicks % 2 == 0;
    switch (e.button)
    {
    case SDL_BUTTON_LEFT:
        page_mouse(twice ? WM_LBUTTONDBLCLK : down ? WM_LBUTTONDOWN : WM_LBUTTONUP, 0, e.x, e.y);
        break;
    case SDL_BUTTON_RIGHT:
        page_mouse(twice ? WM_RBUTTONDBLCLK : down ? WM_RBUTTONDOWN : WM_RBUTTONUP, 0, e.x, e.y);
        break;
    case SDL_BUTTON_MIDDLE:
        page_mouse(twice ? WM_MBUTTONDBLCLK : down ? WM_MBUTTONDOWN : WM_MBUTTONUP, 0, e.x, e.y);
        break;
    }
    return true;
}

// Halaman ke dalam gambar game bila gelung game berjalan lancar, dan tindanan Windows dibuang selepas game betul-betul melukisnya
void choose_way()
{
    static Uint32 last;
    static int steady;
    const Uint32 now = SDL_GetTicks();
    steady = now - last < 400 ? steady + 1 : 0;
    last = now;
    if (NoPicture)
        InPicture = false;
    else if (steady > 20)
        InPicture = true;
    const bool top = !(InPicture && Painted > 2);
    if (top == OnTop || (top && !NoPicture))
        return;
    OnTop = top;
    Page->on_top(top);
    mc_log("UI: the page is %s%s", top ? "on top of the window" : "in the game picture", NoGpu ? ", without moving edges: this PC draws with its CPU" : "");
    if (NoGpu)
        Page->script("document.documentElement.classList.add('still')");
}
}  // namespace

// ---- dari game, mana-mana thread

extern "C" void mc_ui_send(const char *ev, const char *json)
{
    if (!ev)
        return;
    {
        const std::lock_guard<std::mutex> hold(Lock);
        if (Refused || Waiting.size() >= MostWaiting)
            return;
        Waiting.emplace_back(ev, json && *json ? json : "null");
    }
    if (GetCurrentThreadId() == WindowThread && OnTop)
        send_waiting();  // GTA sedang memuat: tiada mc_pc_ui_frame
}

extern "C" void mc_ui_show(int visible)
{
    Shown = visible != 0;
}

// ---- thread tetingkap

void mc_pc_ui_open(void *window, int width, int height)
{
    WindowThread = GetCurrentThreadId();
    GameWindow = (HWND)window;
    SDL_SetWindowsMessageHook(windows_message, nullptr);
    const std::string version = WebLayer::runtime_version();
    if (version.empty())
    {
        mc_log("UI: Microsoft Edge WebView2 is not installed on this PC");
        return refuse();
    }
    WebLayer::Setup setup;
    setup.window = GameWindow;
    setup.width = Width = width;
    setup.height = Height = height;
    setup.scale = page_scale(width, height);
    setup.browser_files = mc_pc_browser_folder();
    setup.pages = mc_pc_assets_folder();
    setup.first = "mcui/index.html";
    setup.receive = [](const std::string &event, const std::string &json) {
        int code, down;
        if (event == "picture")
            mc_pc_picture_ask();
        else if (event == "window")
            mc_pc_window_switch();
        else if (event == "vkey" && sscanf(json.c_str(), "[%d,%d]", &code, &down) == 2)  // kekunci yang ditekan semasa halaman memegang papan kekunci
            mc_ui_receive("vkey", ("[" + std::to_string(mc_pc_key_meaning_vk(code)) + "," + std::to_string(down) + "]").c_str());
        else
            mc_ui_receive(event.c_str(), json.c_str());
    };
    setup.pointer = [](int why) { WantsPointer = why; };
    setup.modal = [](bool on) {
        Early.asked = on ? GetTickCount() : 0;
        if (Pages)
            Pages->panel(on);
    };
    setup.keyboard = [](bool page) { page ? page_has_keyboard() : game_has_keyboard(); };
    setup.cursor = page_cursor;
    setup.ready = page_ready;
    setup.log = log_line;

    mc_pc_step("opening the page of the interface");
    Page.reset(new WebLayer);
    Page->on_top(OnTop = true);
    State = PageState::Opening;
    if (!Page->start(setup))
    {
        OnTop = false;
        return refuse();
    }
    // GTA menyekat thread ni sebaik fungsi ni pulang, dan halaman hanya siap bila mesej Windows diproses
    const DWORD start = GetTickCount();
    DWORD longest = 0;
    while (State == PageState::Opening && GetTickCount() - start < WaitForPage)
    {
        const DWORD now = GetTickCount();
        SDL_PumpEvents();
        longest = std::max(longest, GetTickCount() - now);
        MsgWaitForMultipleObjects(0, nullptr, FALSE, 10, QS_ALLINPUT);
    }
    mc_log("UI: %s after %lu ms (longest message %lu ms), %.2f screen pixels per page pixel",
           State == PageState::Open ? "the page is ready" : "still no page", GetTickCount() - start, longest, setup.scale);
}

void mc_pc_ui_size(int width, int height)
{
    if (!Page || width <= 0 || height <= 0)
        return;
    Page->resize(Width = width, Height = height, page_scale(width, height));
    if (Pages)
        Pages->resize(width, height);
    Item = Page->capture_item();
}

WebPages *mc_pc_ui_pages(WebPages::Setup setup)
{
    if (!Pages && State != PageState::None)
    {
        setup.layer = Page.get();
        setup.window = GameWindow;
        setup.width = Width;
        setup.height = Height;
        setup.keyboard = [](bool page) { page ? page_has_keyboard() : game_has_keyboard(); };
        setup.cursor = page_cursor;
        setup.key = server_page_key;
        setup.log = log_line;
        Pages.reset(new WebPages(setup));
        Pages->panel(Page->panel());
        Pages->away(GetForegroundWindow() != GameWindow);
    }
    return Pages.get();
}

void mc_pc_ui_focus(void)  // kembali dari tetingkap lain: Windows beri papan kekunci kepada tetingkap game, bukan kepada kotak teks
{
    if (server_page_holds())
        Pages->take_keyboard();
    else if (State == PageState::Open && mc_samp_panel_open())
        Page->keyboard(true);
}

void mc_pc_ui_frame(void)
{
    static bool visible = true, front = true;
    const bool was_front = front;
    front = GetForegroundWindow() == GameWindow;  // tetingkap dalam milik halaman tak pernah di depan sendiri
    if (was_front && !front)
        window_left();
    if (was_front != front && Pages)
        Pages->away(!front);
    mc_pc_web_frame();
    if (State == PageState::None)
        return;
    if (visible != Shown)
    {
        visible = Shown;
        Page->visible(visible);
    }
    if (Pages)
        Pages->frame();
    send_waiting();
    choose_way();
    const DWORD now = GetTickCount();
    if (Early.on && Early.asked && now - Early.asked > 500)
        page_has_keyboard();  // Edge tak memberitahu fokusnya sampai
    else if (Early.on && now - Early.since > MostEarly)
        Early.on = false;
    for (auto &c : Closing)
        c.held = c.held && finger_on(c.key);
}

int mc_pc_ui_pointer(int game_looks)
{
    if (!Shown)
        return 0;
    switch (WantsPointer)
    {
    case PointerNone: return 0;
    case PointerMenu: return !game_looks;
    case PointerEditor: return !SDL_GetKeyboardState(nullptr)[SDL_SCANCODE_SPACE];
    default: return 1;
    }
}

int mc_pc_ui_mouse(const SDL_Event *event)
{
    if (State != PageState::Open || SDL_GetRelativeMouseMode())
        return 0;
    switch (event->type)
    {
    case SDL_MOUSEMOTION:
        if (ServerPageHasMouse != server_page_holds())
        {
            mouse_left_page();
            ServerPageHasMouse = !ServerPageHasMouse;
        }
        // butang yang ditekan di luar halaman (menyeret objek) memegang tetikus sampai dilepaskan
        if (!HeldOnPage && !ServerPageHasMouse && (SDL_GetMouseState(nullptr, nullptr) || !Page->takes(event->motion.x, event->motion.y)))
        {
            mouse_left_page();
            return 0;
        }
        PageHasMouse = !ServerPageHasMouse;
        page_mouse(WM_MOUSEMOVE, 0, event->motion.x, event->motion.y);
        return 1;
    case SDL_MOUSEBUTTONDOWN:
    case SDL_MOUSEBUTTONUP:
        return mouse_button(event->button);
    case SDL_MOUSEWHEEL:
    {
        int x, y;
        SDL_GetMouseState(&x, &y);
        if (!page_takes(x, y))
            return 0;
        page_mouse(WM_MOUSEWHEEL, (unsigned)(int)(event->wheel.preciseY * WHEEL_DELTA), x, y);
        return 1;
    }
    default:
        return 0;
    }
}

int mc_pc_ui_key(int input, int meaning, int down)
{
    if (input >= MC_PC_MOUSE)
        voice_key(mc_pc_key_vk(meaning), down != 0);
    for (const auto &c : Closing)
        if (c.held && c.key.scancode == input)
            return 1;
    if (input == SDL_SCANCODE_F8)
    {
        if (down)
            mc_pc_picture_ask();
        return 1;
    }
    if (input == SDL_SCANCODE_RETURN && down && (SDL_GetModState() & KMOD_ALT))
    {
        mc_pc_window_switch();
        return 1;
    }
    const char *const samp = samp_key(input);
    if (!down)  // lepas sampai kepada semua: tekannya mungkin sebelum panel atau menu terbuka
    {
        if (samp)
            mc_samp_key(samp, 0);
        return 0;
    }
    if (!Shown || !mc_samp_active())
        return 0;
    if (Early.on)
    {
        early_key(input);
        return 1;
    }
    if (mc_samp_panel_open())
        return 0;
    if (samp)
        return mc_samp_key(samp, 1);
    if (State != PageState::Open)
        return 0;
    switch (meaning)
    {
    case SDL_SCANCODE_ESCAPE:
        Page->ask("!!(window.MC&&MC.back())", [](bool used) { EscapeForGame = !used; });
        return 1;
    case SDL_SCANCODE_T:
    case SDL_SCANCODE_GRAVE:
    case SDL_SCANCODE_F6:
        open_chat(input, meaning);
        return 1;
    case SDL_SCANCODE_F1:
        Page->script("window.MC&&MC.key('help')");
        return 1;
    case SDL_SCANCODE_TAB:  // kekunci SA-MP juga (KEY_ACTION): game tetap menerimanya
        Page->script("window.MC&&MC.key('players')");
        return 0;
    case SDL_SCANCODE_PAGEUP:  // zum teropong GTA juga
    case SDL_SCANCODE_PAGEDOWN:
        Page->script(meaning == SDL_SCANCODE_PAGEUP ? "window.MC&&MC.key('older')" : "window.MC&&MC.key('newer')");
        return 0;
    default:
        return 0;
    }
}

void mc_pc_ui_text(const char *utf8)
{
    if (Early.on && !Early.own_letter && Early.text.size() < MostLetters)
        Early.text += utf8;
}

int mc_pc_ui_typing(void)
{
    return Early.on;
}

int mc_pc_ui_escape(void)
{
    const bool now = EscapeForGame;
    EscapeForGame = false;
    return now;
}

// ---- thread lukisan, sejurus sebelum frame dihantar

void mc_pc_ui_draw(int width, int height)
{
    static mcpc::WebPicture *picture;  // hidup sampai proses tamat
    if (!InPicture || !Shown)
    {
        Painted = 0;
        return;
    }
    if (!picture)
    {
        const char *const gpu = (const char *)glGetString(GL_RENDERER);
        NoGpu = gpu && (strstr(gpu, "Basic Render") || strstr(gpu, "SwiftShader"));
        picture = new mcpc::WebPicture(log_line);
    }
    if (picture->draw(Item, width, height))
        ++Painted;
    else if (picture->failed())
        NoPicture = true;
}

// ---- yang lain disediakan platform

// Skrin PC tiada takuk
extern "C" float mc_samp_platform_side_inset(void)
{
    return 0.0f;
}

extern "C" void mc_audio_device_opened(void)
{
    mc_log("audio output: %s", SDL_GetCurrentAudioDriver() ? SDL_GetCurrentAudioDriver() : "?");
}
