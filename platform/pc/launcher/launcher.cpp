// C++17, platform/pc/launcher/launcher.cpp, Windows (PC). Lihat launcher.h.
#include "launcher.h"

#include "https.h"
#include "json.h"
#include "mc_microphone.h"
#include "mc_pc.h"
#include "mc_samp.h"
#include "mc_system.h"
#include "server_query.h"

#include <bcrypt.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <shobjidl.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace mcpc
{
namespace
{
const int PageWidth = 1280, PageHeight = 720;  // halaman launcher sentiasa saiz ni; tetingkapnya yang dizum
const COLORREF Background = RGB(11, 5, 8);
const int DefaultFps = 60, MostFps = 120;  // had teras SA-MP di PC (client_settings.h)
const char *const ContentFile = ".mc_launcher.json";
const char *const UpdateUrl = "malaycity:update";  // butang Update halaman (openUrl)

std::wstring wide(const std::string &text)
{
    const int n = MultiByteToWideChar(CP_UTF8, 0, text.data(), (int)text.size(), nullptr, 0);
    std::wstring out((size_t)n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), (int)text.size(), &out[0], n);
    return out;
}

std::string narrow(const wchar_t *text)
{
    const int n = WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
    std::string out((size_t)(n > 0 ? n : 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text, -1, &out[0], n, nullptr, nullptr);
    out.pop_back();
    return out;
}

std::string trimmed(const std::string &text)
{
    const size_t a = text.find_first_not_of(" \t\r\n"), b = text.find_last_not_of(" \t\r\n");
    return a == std::string::npos ? "" : text.substr(a, b - a + 1);
}

std::string shown_path(std::string path)  // macam Explorer: '\' dan tanpa garis miring di hujung
{
    for (char &c : path)
        if (c == '/')
            c = '\\';
    while (path.size() > 3 && path.back() == '\\')
        path.pop_back();
    return path;
}

const char *yes(bool value)
{
    return value ? "true" : "false";
}

std::string message_json(const std::string &message, const std::string &detail = "")
{
    return "{\"message\":" + Json::quote(message) + ",\"detail\":" + Json::quote(detail) + "}";
}

bool is_json(const std::string &text)
{
    Json parsed;
    return Json::parse(text, parsed) && parsed.type() == Json::Object;
}

// ID peranti untuk mod pembangun: 12 hex pertama SHA-256("MALAYCITY-DEV:" + ID Windows), macam Android dan iOS. ID asal tak didedahkan
std::string device_id(Settings &settings)
{
    char id[80] = "";
    DWORD size = sizeof(id);
    if (RegGetValueA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Cryptography", "MachineGuid", RRF_RT_REG_SZ | RRF_SUBKEY_WOW6464KEY, nullptr, id,
                     &size) != ERROR_SUCCESS ||
        !id[0])
    {
        if (settings.device.empty())
        {
            UCHAR random[16] = {};
            BCryptGenRandom(nullptr, random, sizeof(random), BCRYPT_USE_SYSTEM_PREFERRED_RNG);
            for (const UCHAR b : random)
            {
                char hex[3];
                snprintf(hex, sizeof(hex), "%02x", b);
                settings.device += hex;
            }
            settings.save();
        }
        snprintf(id, sizeof(id), "%s", settings.device.c_str());
    }
    const std::string text = std::string("MALAYCITY-DEV:") + id;
    BCRYPT_ALG_HANDLE sha = nullptr;
    UCHAR sum[32] = {};
    if (BCryptOpenAlgorithmProvider(&sha, BCRYPT_SHA256_ALGORITHM, nullptr, 0) == 0)
    {
        BCryptHash(sha, nullptr, 0, (PUCHAR)text.data(), (ULONG)text.size(), sum, sizeof(sum));
        BCryptCloseAlgorithmProvider(sha, 0);
    }
    char out[13];
    for (int i = 0; i < 6; ++i)
        snprintf(out + i * 2, 3, "%02x", sum[i]);
    return out;
}

DEVMODEW desktop()
{
    DEVMODEW mode;
    memset(&mode, 0, sizeof(mode));
    mode.dmSize = sizeof(mode);
    EnumDisplaySettingsW(nullptr, ENUM_CURRENT_SETTINGS, &mode);
    return mode;
}

std::string sizes_json(std::vector<WindowSize> sizes, const WindowSize &now)  // dengan yang sedang dipakai
{
    const auto same = [&](const WindowSize &s) { return s.width == now.width && s.height == now.height; };
    if (std::none_of(sizes.begin(), sizes.end(), same))
        sizes.push_back(now);
    std::sort(sizes.begin(), sizes.end(), [](const WindowSize &a, const WindowSize &b) { return a.width * a.height < b.width * b.height; });
    std::string out;
    for (const WindowSize &s : sizes)
        out += (out.empty() ? "[" : ",") + Json::quote(s.text());
    return out + "]";
}

std::string window_sizes(const WindowSize &now)  // saiz tetingkap game yang muat dalam skrin PC ni
{
    const DEVMODEW screen = desktop();
    std::vector<WindowSize> sizes;
    for (const WindowSize s : {WindowSize{1024, 576}, WindowSize{1280, 720}, WindowSize{1600, 900}, WindowSize{1920, 1080}, WindowSize{2560, 1440}})
        if (s.width < (int)screen.dmPelsWidth && s.height < (int)screen.dmPelsHeight)
            sizes.push_back(s);
    if (sizes.size() > 1 && sizes[0].width == 1024)
        sizes.erase(sizes.begin());
    return sizes_json(sizes, now);
}

WindowSize whole_screen()
{
    const DEVMODEW screen = desktop();
    return {(int)screen.dmPelsWidth, (int)screen.dmPelsHeight};
}

std::string picture_sizes(const WindowSize &now)  // saiz gambar dunia bila seluruh skrin: bentuk yang sama dengan skrin
{
    const WindowSize screen = whole_screen();
    std::vector<WindowSize> sizes = {screen};
    for (const int height : {720, 900, 1080, 1440})
        if (height < screen.height)
            sizes.push_back({(screen.width * height / screen.height + 1) & ~1, height});
    return sizes_json(sizes, now.width ? now : screen);
}

std::string smooth_edges(int samples)
{
    return samples ? std::to_string(samples) + "x" : "Off";
}

bool folder_has(const std::string &folder, const char *name)
{
    return GetFileAttributesA((folder + name).c_str()) != INVALID_FILE_ATTRIBUTES;
}

bool folder_is_empty(const std::string &folder)
{
    WIN32_FIND_DATAA entry;
    const HANDLE find = FindFirstFileA((folder + "*").c_str(), &entry);
    if (find == INVALID_HANDLE_VALUE)
        return true;
    bool empty = true;
    do
        empty = !strcmp(entry.cFileName, ".") || !strcmp(entry.cFileName, "..");
    while (empty && FindNextFileA(find, &entry));
    FindClose(find);
    return empty;
}

void copy_text(HWND window, const std::string &text)
{
    const std::wstring w = wide(text);
    const size_t size = (w.size() + 1) * sizeof(wchar_t);
    if (!OpenClipboard(window))
        return;
    EmptyClipboard();
    if (const HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, size))
    {
        memcpy(GlobalLock(memory), w.c_str(), size);
        GlobalUnlock(memory);
        if (!SetClipboardData(CF_UNICODETEXT, memory))
            GlobalFree(memory);
    }
    CloseClipboard();
}

void open_url(const std::string &url)
{
    std::string low = trimmed(url);
    for (char &c : low)
        c = (char)tolower((unsigned char)c);
    if (low.rfind("https://", 0) == 0 || low.rfind("http://", 0) == 0)
        ShellExecuteW(nullptr, L"open", wide(trimmed(url)).c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}
}  // namespace

// ---- Worker, Outbox

Worker::~Worker()
{
    {
        const std::lock_guard<std::mutex> hold(lock_);
        stopping_ = true;
        jobs_.clear();
    }
    wake_.notify_one();
    thread_.join();
}

void Worker::add(std::function<void()> job)
{
    {
        const std::lock_guard<std::mutex> hold(lock_);
        jobs_.push_back(std::move(job));
    }
    wake_.notify_one();
}

void Worker::run()
{
    mc_pc_name_thread(GetCurrentThread(), "launcher");
    for (;;)
    {
        std::function<void()> job;
        {
            std::unique_lock<std::mutex> hold(lock_);
            wake_.wait(hold, [this] { return stopping_ || !jobs_.empty(); });
            if (stopping_)
                return;
            job = std::move(jobs_.front());
            jobs_.pop_front();
        }
        job();
    }
}

void Outbox::open(HWND window)
{
    const std::lock_guard<std::mutex> hold(lock_);
    window_ = window;
}

void Outbox::close()
{
    const std::lock_guard<std::mutex> hold(lock_);
    window_ = nullptr;
    jobs_.clear();
}

void Outbox::post(std::function<void()> job)
{
    const std::lock_guard<std::mutex> hold(lock_);
    if (!window_)
        return;
    jobs_.push_back(std::move(job));
    PostMessageW(window_, WM_APP, 0, 0);
}

void Outbox::run()
{
    std::vector<std::function<void()>> now;
    {
        const std::lock_guard<std::mutex> hold(lock_);
        now.swap(jobs_);
    }
    for (const auto &job : now)
        job();
}

// ---- tetingkap

Launcher::Launcher(Settings &settings, const std::string &data, const std::string &manifest, const std::string &fallback)
    : settings_(settings), data_(data), content_url_(manifest.substr(0, manifest.rfind('/') + 1) + "launcher.json"), device_(device_id(settings)),
      files_(data, manifest, fallback), update_(mc_pc_app_folder(), AppUpdate::address(manifest), atoi(mc_sys_build()))
{
    files_.developer(device_, settings_.developer);
}

Launcher::~Launcher()
{
    outbox_->close();
    files_.cancel();
    mc_microphone_test_stop(1);
    page_.stop();
    if (window_)
        DestroyWindow(window_);
    if (logo_)
        DestroyIcon(logo_);
}

bool Launcher::open()
{
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);  // WebView2 dan tetingkap pilih folder
    WNDCLASSEXW c;
    memset(&c, 0, sizeof(c));
    c.cbSize = sizeof(c);
    c.lpfnWndProc = window_proc;
    c.hInstance = GetModuleHandleW(nullptr);
    c.hCursor = LoadCursorW(nullptr, (LPCWSTR)IDC_ARROW);
    c.hIcon = LoadIconW(c.hInstance, MAKEINTRESOURCEW(1));
    c.lpszClassName = L"MALAYCITY launcher";
    RegisterClassExW(&c);
    // Bingkai biasa yang disorok (WM_NCCALCSIZE): Windows tetap beri bayang, bucu bulat Windows 11 dan animasi minimize
    window_ = CreateWindowExW(0, c.lpszClassName, L"MALAYCITY", WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN, 0, 0, PageWidth,
                              PageHeight, nullptr, nullptr, c.hInstance, this);
    if (!window_)
    {
        mc_log("launcher: no window, Windows error %lu", GetLastError());
        return false;
    }
    outbox_->open(window_);
    const MARGINS shadow = {0, 0, 0, 1};
    DwmExtendFrameIntoClientArea(window_, &shadow);
    place(true);
    ShowWindow(window_, SW_SHOWNORMAL);
    SetForegroundWindow(window_);
    UpdateWindow(window_);

    RECT r;
    GetClientRect(window_, &r);
    WebLayer::Setup setup;
    setup.window = window_;
    setup.whole_window = true;
    setup.width = r.right;
    setup.height = r.bottom;
    setup.scale = scale_;
    setup.browser_files = mc_pc_browser_folder();
    setup.pages = mc_pc_assets_folder();
    setup.first = "launcher/index.html";
    setup.script = page_script();
    // bukan dari dalam panggilan balik WebView2: pilih folder membuka gelung mesejnya sendiri
    setup.receive = [this](const std::string &event, const std::string &json) { outbox_->post([this, event, json] { call(event, json); }); };
    setup.ready = [this](bool good) {
        if (!good)
            end_ = End::NoPage;
        else
            page_.keyboard(true);
    };
    setup.log = [](const char *line) { mc_log("%s", line); };
    mc_log("launcher: window %ld x %ld, %.2f screen pixels per page pixel, data %s", r.right, r.bottom, scale_, data_.c_str());
    return page_.start(setup);
}

// Tinggi 720 piksel ikut skala Windows, atau 2/3 skrin kalau itu lebih besar (4K tanpa skala); tak pernah lebih besar daripada skrin
void Launcher::place(bool first)
{
    POINT pointer = {0, 0};
    GetCursorPos(&pointer);
    MONITORINFO monitor;
    monitor.cbSize = sizeof(monitor);
    GetMonitorInfoW(first ? MonitorFromPoint(pointer, MONITOR_DEFAULTTOPRIMARY) : MonitorFromWindow(window_, MONITOR_DEFAULTTONEAREST), &monitor);
    const RECT &work = monitor.rcWork;
    const double room_w = work.right - work.left, room_h = work.bottom - work.top;
    if (first)  // ke monitor tu dulu, supaya skala Windows yang dibaca ialah skala monitor tu
        SetWindowPos(window_, nullptr, work.left, work.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    const double wanted = std::max(PageHeight * GetDpiForWindow(window_) / 96.0, room_h * 2 / 3);
    scale_ = std::min({wanted / PageHeight, room_h * .95 / PageHeight, room_w * .95 / PageWidth});
    const int w = (int)std::lround(PageWidth * scale_), h = (int)std::lround(PageHeight * scale_);
    SetWindowPos(window_, nullptr, (int)(work.left + (room_w - w) / 2), (int)(work.top + (room_h - h) / 2), w, h,
                 SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
}

LRESULT CALLBACK Launcher::window_proc(HWND window, UINT message, WPARAM w, LPARAM l)
{
    if (message == WM_NCCREATE)
    {
        const auto *created = reinterpret_cast<const CREATESTRUCTW *>(l);
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(created->lpCreateParams));
        static_cast<Launcher *>(created->lpCreateParams)->window_ = window;
    }
    Launcher *self = reinterpret_cast<Launcher *>(GetWindowLongPtrW(window, GWLP_USERDATA));
    return self ? self->handle_message(message, w, l) : DefWindowProcW(window, message, w, l);
}

LRESULT Launcher::handle_message(UINT message, WPARAM w, LPARAM l)
{
    switch (message)
    {
    case WM_NCCALCSIZE:  // seluruh tetingkap milik halaman; bar atasnya sendiri untuk menyeret
        if (w)
            return 0;
        break;
    case WM_NCACTIVATE:
        return DefWindowProcW(window_, message, w, -1);  // -1: jangan lukis bar tajuk lama
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
        paint();
        return 0;
    case WM_SETFOCUS:
        page_.keyboard(true);
        return 0;
    case WM_SIZE:
        page_.visible(w != SIZE_MINIMIZED);  // diminimumkan: halaman berhenti melukis, muzik dan video berhenti
        if (w != SIZE_MINIMIZED)
            page_.resize(LOWORD(l), HIWORD(l), scale_);
        return 0;
    case WM_DPICHANGED:
        place(false);
        return 0;
    case WM_CLOSE:
        end_ = End::Closed;
        return 0;
    case WM_NCDESTROY:
        SetWindowLongPtrW(window_, GWLP_USERDATA, 0);
        return DefWindowProcW(std::exchange(window_, nullptr), message, w, l);
    case WM_APP:
        outbox_->run();
        return 0;
    }
    return DefWindowProcW(window_, message, w, l);
}

void Launcher::paint()  // sebelum halaman siap (kali pertama WebView2 dibuka boleh ambil beberapa saat): logo atas warna launcher
{
    PAINTSTRUCT paint;
    RECT r;
    const HDC dc = BeginPaint(window_, &paint);
    GetClientRect(window_, &r);
    const HBRUSH brush = CreateSolidBrush(Background);
    FillRect(dc, &r, brush);
    DeleteObject(brush);
    const int size = (int)std::lround(120 * scale_);
    if (!logo_)
        logo_ = (HICON)LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(1), IMAGE_ICON, size, size, 0);
    if (logo_)
        DrawIconEx(dc, (r.right - size) / 2, (r.bottom - size) / 2, logo_, size, size, 0, nullptr, DI_NORMAL);
    EndPaint(window_, &paint);
}

Launcher::End Launcher::run()
{
    end_ = End::None;
    MSG message;
    while (end_ == End::None && GetMessageW(&message, nullptr, 0, 0) > 0)
    {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    if (end_ == End::None)
        end_ = End::Closed;
    if (end_ != End::Play && busy_)  // muat turun: beri masa indeks disimpan; bahagian yang dah sampai kekal
    {
        ShowWindow(window_, SW_HIDE);
        files_.cancel();
        for (int i = 0; i < 40 && busy_; ++i)
            Sleep(50);
    }
    return end_;
}

void Launcher::refused(const std::string &why)
{
    mc_log("launcher: the game did not start: %s", why.c_str());
    emit("playError", message_json("Game data incomplete"));
    work_.add([this] { check(); });
}

void Launcher::tell(const char *title, const char *text)
{
    message_ = "modal(" + Json::quote(title) + "," + Json::quote(text) + ")";
}

// ---- halaman <- program

void Launcher::emit(const char *event, const std::string &json)
{
    page_.script("window.MCL&&MCL.on(" + Json::quote(event) + "," + json + ")");
}

void Launcher::later(const char *event, std::string json)
{
    outbox_->post([this, event, json = std::move(json)] { emit(event, json); });
}

void Launcher::refresh_settings()
{
    page_.script("window.__mcSetCache&&__mcSetCache(" + settings_json() + ")");
}

std::string Launcher::page_script() const
{
    const std::string folder = std::string(mc_pc_assets_folder()) + "shared/";
    std::string page, rows, voice, hide, samp;
    if (!read_text(folder + "page.js", page) || !read_text(folder + "setting_rows.js", rows) || !read_text(folder + "voice_settings.js", voice) ||
        !read_text(folder + "hide_settings.js", hide) || !read_text(folder + "samp_settings.js", samp))
        mc_log("launcher: a script is missing in %s", folder.c_str());
    const bool music = folder_has(mc_pc_assets_folder(), "launcher/media/music.mp3");
    return "window.MCPC=" + settings_json() + ";\n" + page + "\ndocument.addEventListener('DOMContentLoaded',function(){\n" + rows + voice +
           "\nmcPcTabs();\n" + hide + "\nmcHideSettings([]," + yes(!music) + ");\n" + samp + "\n});\n";
}

std::string Launcher::settings_json() const
{
    const std::string folder = Json::quote(shown_path(data_));
    const DEVMODEW screen = desktop();
    const auto saved = [file = game_config()](const char *key, int missing) { return mc_samp_config_get(file.c_str(), key, missing); };
    return "{\"samp\":" + std::string(yes(samp())) + ",\"sampAllowed\":true,\"sampAddress\":" + Json::quote(address()) +
           ",\"sampFps\":" + std::to_string(saved("fpslimit", DefaultFps)) + ",\"voice\":" + yes(saved("voicechat", 1) != 0) +
           ",\"voicesVolume\":" + std::to_string(saved("voicevolume", 100)) + ",\"micVolume\":" + std::to_string(saved("micvolume", 100)) +
           ",\"microphone\":" + Json::quote(settings_.microphone) +
           ",\"fpsMost\":" + std::to_string(MostFps) + ",\"screenHz\":" + std::to_string(screen.dmDisplayFrequency > 1 ? screen.dmDisplayFrequency : 60) +
           ",\"display\":" + Json::quote(settings_.full_screen ? "Full Screen" : "Window") + ",\"resolution\":" + Json::quote(settings_.window.text()) +
           ",\"resolutions\":" + window_sizes(settings_.window) + ",\"picture\":" +
           Json::quote((settings_.picture.width ? settings_.picture : whole_screen()).text()) + ",\"pictures\":" + picture_sizes(settings_.picture) +
           ",\"antialiasing\":" + Json::quote(smooth_edges(settings_.antialiasing)) + ",\"drawDistance\":" + std::to_string(settings_.draw_distance) +
           ",\"mouse\":" + std::to_string(settings_.mouse) + ",\"flyWithMouse\":" + yes(settings_.fly_with_mouse) + ",\"steerWithMouse\":" +
           yes(settings_.steer_with_mouse) + ",\"keys\":" + keys_json(settings_.keys) + ",\"keyNames\":" + key_names_json() + ",\"installPath\":" + folder + ",\"dataDir\":" + folder + ",\"version\":" +
           Json::quote(MC_VERSION " (" MC_BUILD ")") + ",\"deviceId\":" + Json::quote(device_) + ",\"devMode\":" + yes(settings_.developer) +
           ",\"devAllowed\":" + yes(files_.developer_allowed()) + ",\"devActive\":" + yes(files_.developer_active()) + "}";
}

std::string Launcher::state_json() const
{
    MEMORYSTATUSEX memory;
    memory.dwLength = sizeof(memory);
    const bool low = GlobalMemoryStatusEx(&memory) && memory.ullTotalPhys < 2560ull * 1024 * 1024;
    return std::string("{\"version\":" + Json::quote(MC_VERSION) + ",\"abi\":\"Windows\",\"nick\":") + Json::quote(settings_.name) + ",\"lowRam\":" +
           yes(low) + ",\"settings\":" + settings_json() + "}";
}

// ---- program <- halaman (window.MCNative, nama sama dengan telefon)

void Launcher::call(const std::string &function, const std::string &json)
{
    Json parsed;
    Json::parse(json, parsed);
    std::vector<std::string> args;
    for (const Json &a : parsed.items())
        args.push_back(a.text());
    args.resize(2);

    if (function == "ready")
    {
        emit("state", state_json());
        if (!message_.empty())
            page_.script(message_);
        message_.clear();
        work_.add([this] { check(); });
        load_content();
    }
    else if (function == "check")
    {
        work_.add([this] { check(); });
        load_content();  // cuba semula selepas offline
    }
    else if (function == "download")
        work_.add([this] { download(false); });
    else if (function == "verifyAll")
        work_.add([this] { download(true); });
    else if (function == "query")
        query();
    else if (function == "setNick")
    {
        if (Settings::valid_name(trimmed(args[0])))
        {
            settings_.name = trimmed(args[0]);
            settings_.save();
        }
    }
    else if (function == "setSetting")
        set(args[0], args[1]);
    else if (function == "play")
        play(trimmed(args[0]));
    else if (function == "openUrl")
    {
        if (args[0] == UpdateUrl)
            update_app();
        else
            open_url(args[0]);
    }
    else if (function == "copyText")
        copy_text(window_, args[0]);
    else if (function == "pickFolder")
        pick_folder();
    else if (function == "microphones")
        list_microphones();
    else if (function == "micTest")
        test_microphone(args[0] == "true");
    else if (function == "minimize")
        ShowWindow(window_, SW_MINIMIZE);
    else if (function == "exitApp")
        end_ = End::Closed;
    else if (function == "drag")
    {
        POINT at;
        GetCursorPos(&at);
        ReleaseCapture();
        PostMessageW(window_, WM_NCLBUTTONDOWN, HTCAPTION, MAKELPARAM(at.x, at.y));
    }
    else
        mc_log("launcher: MCNative.%s is not known", function.c_str());
}

void Launcher::set(const std::string &key, const std::string &value)
{
    static const struct
    {
        const char *name, *config;
    } InGameConfig[] = {{"sampFps", "fpslimit"}, {"voice", "voicechat"}, {"voicesVolume", "voicevolume"}, {"micVolume", "micvolume"}};
    for (const auto &s : InGameConfig)
    {
        if (key != s.name)
            continue;
        make_folders(game_config());
        const int number = value == "true" ? 1 : atoi(value.c_str());
        mc_log("settings: %s %d%s", s.config, number, mc_samp_config_set(game_config().c_str(), s.config, number) ? "" : " NOT saved");
        return refresh_settings();
    }
    if (key == "samp" || key == "sampAddress")
        link_.clear();
    if (key == "samp")
        settings_.samp = value == "true";
    else if (key == "sampAddress")
        settings_.address = value;
    else if (key == "display")
        settings_.full_screen = value != "Window";
    else if (key == "resolution")
        WindowSize::parse(value, settings_.window);
    else if (key == "picture")
    {
        if (WindowSize::parse(value, settings_.picture) && settings_.picture.width >= whole_screen().width)
            settings_.picture = WindowSize();
    }
    else if (key == "antialiasing")
        settings_.antialiasing = value == "4x" ? 4 : value == "2x" ? 2 : 0;
    else if (key == "drawDistance")
        settings_.draw_distance = std::clamp(atoi(value.c_str()), 0, 100);
    else if (key == "mouse")
        settings_.mouse = std::clamp(atoi(value.c_str()), 1, 100);
    else if (key == "flyWithMouse")
        settings_.fly_with_mouse = value == "true";
    else if (key == "steerWithMouse")
        settings_.steer_with_mouse = value == "true";
    else if (key == "keys")
    {
        Json chosen;
        Keys keys;
        Json::parse(value, chosen);
        for (const auto &k : usual_keys())
            keys[k.first] = chosen[k.first.c_str()].text();
        if (!valid_keys(keys))
            return mc_log("settings: the page sent keys that are not valid: %s", value.c_str());
        settings_.keys = keys;
    }
    else if (key == "microphone")
    {
        settings_.microphone = value;
        mc_microphone_test_stop(0);
        mc_pc_microphone_choose(value.c_str());
    }
    else if (key == "devMode")
    {
        settings_.developer = value == "true";
        settings_.save();
        work_.add([this, on = settings_.developer] {
            files_.developer(device_, on);
            check();
            outbox_->post([this] { emit("settings", settings_json()); });
        });
        return;
    }
    else
        return;
    settings_.save();
    if (key == "sampAddress")
        mc_log("settings: server address %s", value.empty() ? "empty, test server on this network" : "changed");
    else
        mc_log("settings: %s = %s", key.c_str(), value.c_str());
    refresh_settings();
}

// Folder yang dah ada isi lain dapat folder kecil sendiri, supaya beratus fail game tak bercampur dengannya
void Launcher::pick_folder()
{
    IFileOpenDialog *dialog = nullptr;
    IShellItem *item = nullptr;
    PWSTR path = nullptr;
    FILEOPENDIALOGOPTIONS options = 0;
    std::string folder;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_IFileOpenDialog, reinterpret_cast<void **>(&dialog))))
        return;
    dialog->GetOptions(&options);
    dialog->SetOptions(options | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST);
    dialog->SetTitle(L"Choose the folder for the game files");
    if (SUCCEEDED(dialog->Show(window_)) && SUCCEEDED(dialog->GetResult(&item)) && SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)))
        folder = narrow(path);
    CoTaskMemFree(path);
    if (item)
        item->Release();
    dialog->Release();
    if (folder.empty())
        return;
    for (char &c : folder)
        if (c == '\\')
            c = '/';
    if (folder.back() != '/')
        folder += '/';
    if (!folder_is_empty(folder) && !folder_has(folder, "texdb") && !folder_has(folder, ".mc_index.json"))
        folder += "MALAYCITY/";
    if (!_stricmp(folder.c_str(), data_.c_str()))
        return;
    const std::string probe = folder + ".mc_write_test";
    if (!write_text(probe, "test"))
        return emit("playError", message_json("That folder is not writable - choose another folder"));
    DeleteFileA(probe.c_str());
    settings_.data = folder;
    settings_.save();
    mc_log("settings: the game folder is now %s", folder.c_str());
    end_ = End::OtherFolder;
}

void Launcher::list_microphones()
{
    sound_.add([this] {
        std::string list;
        mc_pc_microphones([](void *names, const char *name) {
            auto &all = *(std::string *)names;
            all += (all.empty() ? "" : ",") + Json::quote(name);
        }, &list);
        later("microphones", "[" + list + "]");
    });
}

void Launcher::test_microphone(bool on)
{
    if (!on)
        return mc_microphone_test_stop(0);
    const auto report = [](void *launcher, int state, int level) {
        static const char *const names[] = {"off", "listen", "play", "failed"};
        ((Launcher *)launcher)->later("micTest", "{\"state\":\"" + std::string(names[state]) + "\",\"level\":" + std::to_string(level) + "}");
    };
    mc_microphone_test_start(mc_samp_config_get(game_config().c_str(), "micvolume", 100), report, this);
}

void Launcher::play(const std::string &name)
{
    if (!Settings::valid_name(name))
        return emit("playError", message_json("Invalid name"));
    if (updating_)
        return emit("playError", message_json("Updating launcher"));
    settings_.name = name;
    settings_.save();
    mc_microphone_test_stop(1);
    work_.add([this] { outbox_->post([this] { end_ = End::Play; }); });  // selepas semakan yang mungkin masih jalan
}

void Launcher::update_app()
{
    if (updating_.exchange(true))
        return;
    emit("selfupd", "{\"state\":\"start\"}");
    work_.add([this] {
        std::string error;
        if (update_.run(error))
            return outbox_->post([this] { end_ = End::Updated; });
        updating_ = false;
        later("selfupd", "{\"state\":\"error\",\"message\":" + Json::quote(error) + "}");
    });
}

// ---- fail game (thread Worker)

void Launcher::check()
{
    later("checking", "{\"text\":\"Checking for updates\\u2026\"}");
    const CheckResult r = files_.check();
    outbox_->post([this] { refresh_settings(); });  // devAllowed datang dari manifest

    const bool online = r.status == CheckResult::Complete || r.status == CheckResult::Need;
    const AppUpdate::State app = online ? update_.check() : AppUpdate::State::Unknown;

    std::string json = "{\"apkUrl\":" + Json::quote(UpdateUrl) + ",\"dev\":" + yes(files_.developer_active());
    const std::string server = files_.server().name;
    if (!server.empty())
        json += ",\"server\":{\"name\":" + Json::quote(server) + "}";
    if (app == AppUpdate::State::Required)
        return later("check", json + ",\"status\":\"app_required\"}");
    switch (r.status)
    {
    case CheckResult::Complete:
        json += app == AppUpdate::State::Available ? ",\"status\":\"app_update\"" : ",\"status\":\"ok\"";
        break;
    case CheckResult::Need:
        json += ",\"status\":\"need\",\"count\":" + std::to_string(files_.missing_files()) + ",\"bytes\":" + std::to_string(files_.missing_bytes()) +
                ",\"update\":" + yes(files_.has_files_from_before());
        break;
    case CheckResult::Offline:
        json += ",\"status\":\"offline\",\"message\":\"No internet connection\",\"canPlay\":" + std::string(yes(r.can_play));
        break;
    case CheckResult::Error:
        json += ",\"status\":\"error\",\"message\":" + Json::quote("Update server: " + r.reason) + ",\"canPlay\":" + yes(r.can_play);
        break;
    }
    later("check", json + "}");
}

void Launcher::download(bool verify_all)
{
    if (!files_.all_files())
        files_.check();
    if (!files_.all_files())
        return later("dlerror", message_json("No file list", "Check your internet connection."));
    int64_t needed, available;
    if (!files_.enough_space(needed, available))
        return later("nospace", "{\"need\":" + std::to_string(needed) + ",\"free\":" + std::to_string(available) + "}");

    busy_ = true;
    SetThreadExecutionState(ES_CONTINUOUS | ES_SYSTEM_REQUIRED);  // PC jangan tidur di tengah muat turun
    int64_t total = 0;
    std::string error;
    const bool done = files_.run(verify_all, [&](const Progress &p) {
        total = p.total;
        later("progress", "{\"done\":" + std::to_string(p.done) + ",\"total\":" + std::to_string(p.total) + ",\"speed\":" +
                              std::to_string(p.verifying ? 0 : (int64_t)p.bytes_per_second) + ",\"file\":" + Json::quote(p.file) + ",\"phase\":\"" +
                              (p.verifying ? "verify" : "download") + "\"}");
    }, error);
    SetThreadExecutionState(ES_CONTINUOUS);
    busy_ = false;
    if (done)
        later("done", "{\"total\":" + std::to_string(total) + "}");
    else
        later("dlerror", message_json("Download failed", "File: " + error + "."));
}

// ---- hosting dan server (thread sendiri: jangan tunggu semakan fail)

void Launcher::load_content()  // launcher.json: salinan yang lepas dulu (laju), kemudian hosting
{
    if (loading_content_)
        return;
    loading_content_ = true;
    std::thread([this, box = outbox_, url = content_url_, file = data_ + ContentFile, first = content_.empty()] {
        std::string text, error;
        if (first && read_text(file, text) && is_json(text))
            box->post([this, text] { show_content(text); });
        const bool fresh = http_text(url, text, error, 8000, 10000) && is_json(text);  // fail kecil: jangan buat pemain tunggu lama
        if (fresh)
            write_text(file, text);
        else
            mc_log("launcher.json failed: %s", error.empty() ? "not valid" : error.c_str());
        box->post([this, fresh, text] {
            loading_content_ = false;
            if (fresh)
                show_content(text);
            if (content_.empty())
                return emit("content", "{\"_error\":\"load\"}");
            Json now;
            Json::parse(content_, now);
            const std::string video = trimmed(now["background"]["video"].text());
            const bool on = video.rfind("https://", 0) == 0;
            emit("bg", on ? "{\"state\":\"ready\",\"url\":" + Json::quote(video) + ",\"src\":" + Json::quote(video) + "}" : "{\"state\":\"none\",\"url\":\"\"}");
        });
    }).detach();
}

void Launcher::show_content(const std::string &text)
{
    if (text == content_)
        return;
    content_ = text;
    emit("content", text);
}

void Launcher::query()  // bilangan pemain server yang PLAY akan masuk: alamat yang ditaip dulu, kemudian server manifest
{
    if (asking_server_)
        return;
    std::string host;
    int port = 0;
    if (!samp() || !split_address(address(), host, port))
    {
        const GameServer server = files_.server();
        host = server.host;
        port = server.port;
    }
    if (host.empty())
        return emit("query", "{\"online\":false}");
    asking_server_ = true;
    std::thread([this, box = outbox_, host, port] {
        const std::string answer = query_server(host, port, 2500);
        box->post([this, answer] {
            asking_server_ = false;
            emit("query", answer);
        });
    }).detach();
}
}  // namespace mcpc
