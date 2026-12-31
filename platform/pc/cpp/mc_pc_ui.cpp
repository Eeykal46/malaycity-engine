// C++17, platform/pc/cpp/mc_pc_ui.cpp, Windows (PC). Lapisan UI dalam game: halaman mcui (source/ui/mcui, fail yang sama dengan telefon) lewat
// WebView2 (platform/pc/webview). Padanan UiOverlay.java dan MCUiOverlay.swift.
//
// Dua thread: tetingkap (acara Windows, logik GTA, memuat; halaman miliknya) dan lukisan (OpenGL). Semasa memuat, GTA menyekat thread tetingkap
// bersaat-saat tanpa menghantar frame, jadi Windows sendiri menindan halaman atas tetingkap dan skrin muat terus bergerak. Sebaik game berjalan
// macam biasa, halaman masuk ke dalam gambar game (rakaman OBS dan gambar skrin game nampak UI).
#include "mc_microphone.h"
#include "mc_pc.h"
#include "mc_samp.h"
#include "mc_system.h"
#include "web_layer.h"
#include "web_picture.h"

#include <SDL.h>

#include <algorithm>
#include <atomic>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace
{
using mcpc::WebLayer;

const DWORD WaitForPage = 15000;  // ms, sebelum GTA mula memuat
const size_t MostWaiting = 1024;

enum class PageState
{
    None,     // belum dibuka, atau PC ni tak boleh: event dibuang
    Opening,
    Open
};

std::atomic<DWORD> WindowThread{0};
std::unique_ptr<WebLayer> Page;
PageState State = PageState::None;
bool OnTop, WantsPointer, PageHasMouse, EscapeForGame;
Uint32 HeldOnPage;  // butang tetikus yang ditekan atas halaman: lepasnya milik halaman juga

std::mutex Lock;
std::vector<std::pair<std::string, std::string>> Waiting;  // event dari mana-mana thread
bool Refused;                                              // halaman takkan ada: jangan simpan lagi

// thread tetingkap -> thread lukisan
std::atomic<IInspectable *> Item{nullptr};
std::atomic<bool> Shown{true}, InPicture{false};
// thread lukisan -> thread tetingkap
std::atomic<unsigned> Painted{0};
std::atomic<bool> NoPicture{false};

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

unsigned mouse_keys()
{
    const Uint32 b = SDL_GetMouseState(nullptr, nullptr);
    return (b & SDL_BUTTON_LMASK ? MK_LBUTTON : 0u) | (b & SDL_BUTTON_RMASK ? MK_RBUTTON : 0u) | (b & SDL_BUTTON_MMASK ? MK_MBUTTON : 0u);
}

void mouse_left_page()
{
    if (!PageHasMouse)
        return;
    PageHasMouse = false;
    Page->mouse(WM_MOUSELEAVE, 0, 0, 0, 0);
    page_cursor(0);
}

bool mouse_button(const SDL_MouseButtonEvent &e)
{
    const bool down = e.state == SDL_PRESSED;
    if (down ? !Page->takes(e.x, e.y) : !(HeldOnPage & SDL_BUTTON(e.button)))
        return false;
    if (down)
        HeldOnPage |= SDL_BUTTON(e.button);
    else
        HeldOnPage &= ~SDL_BUTTON(e.button);
    const bool twice = down && e.clicks > 1 && e.clicks % 2 == 0;
    switch (e.button)
    {
    case SDL_BUTTON_LEFT:
        Page->mouse(twice ? WM_LBUTTONDBLCLK : down ? WM_LBUTTONDOWN : WM_LBUTTONUP, mouse_keys(), 0, e.x, e.y);
        break;
    case SDL_BUTTON_RIGHT:
        Page->mouse(twice ? WM_RBUTTONDBLCLK : down ? WM_RBUTTONDOWN : WM_RBUTTONUP, mouse_keys(), 0, e.x, e.y);
        break;
    case SDL_BUTTON_MIDDLE:
        Page->mouse(twice ? WM_MBUTTONDBLCLK : down ? WM_MBUTTONDOWN : WM_MBUTTONUP, mouse_keys(), 0, e.x, e.y);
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
    mc_log("UI: the page is %s", top ? "on top of the window" : "in the game picture");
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
    const std::string version = WebLayer::runtime_version();
    if (version.empty())
    {
        mc_log("UI: Microsoft Edge WebView2 is not installed on this PC");
        return refuse();
    }
    WebLayer::Setup setup;
    setup.window = (HWND)window;
    setup.width = width;
    setup.height = height;
    setup.scale = page_scale(width, height);
    setup.browser_files = mc_pc_browser_folder();
    setup.pages = mc_pc_assets_folder();
    setup.first = "mcui/index.html";
    setup.receive = [](const std::string &event, const std::string &json) { mc_ui_receive(event.c_str(), json.c_str()); };
    setup.pointer = [](bool on) { WantsPointer = on; };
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
    Page->resize(width, height, page_scale(width, height));
    Item = Page->capture_item();
}

void mc_pc_ui_focus(void)  // kembali dari tetingkap lain: Windows beri papan kekunci kepada tetingkap game, bukan kepada kotak teks
{
    if (State == PageState::Open && mc_samp_panel_open())
        Page->keyboard(true);
}

void mc_pc_ui_frame(void)
{
    static bool visible = true;
    if (State == PageState::None)
        return;
    if (visible != Shown)
    {
        visible = Shown;
        Page->visible(visible);
    }
    send_waiting();
    choose_way();
}

int mc_pc_ui_pointer(void)
{
    return WantsPointer && Shown;
}

int mc_pc_ui_mouse(const SDL_Event *event)
{
    if (State != PageState::Open || SDL_GetRelativeMouseMode())
        return 0;
    switch (event->type)
    {
    case SDL_MOUSEMOTION:
        if (!HeldOnPage && !Page->takes(event->motion.x, event->motion.y))
        {
            mouse_left_page();
            return 0;
        }
        PageHasMouse = true;
        Page->mouse(WM_MOUSEMOVE, mouse_keys(), 0, event->motion.x, event->motion.y);
        return 1;
    case SDL_MOUSEBUTTONDOWN:
    case SDL_MOUSEBUTTONUP:
        return mouse_button(event->button);
    case SDL_MOUSEWHEEL:
    {
        int x, y;
        SDL_GetMouseState(&x, &y);
        if (!Page->takes(x, y))
            return 0;
        Page->mouse(WM_MOUSEWHEEL, mouse_keys(), (unsigned)(int)(event->wheel.preciseY * WHEEL_DELTA), x, y);
        return 1;
    }
    default:
        return 0;
    }
}

int mc_pc_ui_key(int scancode, int down)
{
    if (State != PageState::Open || !Shown || !mc_samp_active() || mc_samp_panel_open())
        return 0;
    switch (scancode)
    {
    case SDL_SCANCODE_ESCAPE:
        if (down)
            Page->ask("!!(window.MC&&MC.back())", [](bool used) { EscapeForGame = !used; });
        return 1;
    case SDL_SCANCODE_T:
        if (down)
            Page->script("window.MC&&MC.key('chat')");
        return 1;
    case SDL_SCANCODE_TAB:  // kekunci SA-MP juga (KEY_ACTION): game tetap menerimanya
        if (down)
            Page->script("window.MC&&MC.key('players')");
        return 0;
    default:
        return 0;
    }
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
        picture = new mcpc::WebPicture(log_line);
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

// Mikrofon (voice chat): Windows tak bertanya kepada app desktop; suisnya dalam Settings > Privacy > Microphone. Peranti dibuka oleh
// platform/shared/microphone/mc_microphone_sdl.c.
extern "C" int mc_microphone_present(void)
{
    return SDL_WasInit(SDL_INIT_AUDIO) && SDL_GetNumAudioDevices(1) != 0;
}

extern "C" int mc_microphone_permission(void)
{
    return mc_microphone_present() ? MC_MICROPHONE_ALLOWED : MC_MICROPHONE_NONE;
}

extern "C" void mc_microphone_ask(void)
{
}
