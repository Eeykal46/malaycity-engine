// C++17, platform/pc/setup/setup_window.cpp, Windows (PC). Lihat setup_window.h.
#include "setup_window.h"

#include "mc_system.h"
#include "places.h"

#include <windowsx.h>

#include <dwmapi.h>
#include <shobjidl.h>

#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>

using Microsoft::WRL::ComPtr;

namespace setup
{
namespace
{
constexpr UINT RunJob = WM_APP + 1;
constexpr UINT_PTR ProgressTimer = 1;
// Windows 11: bucu bulat, dan garis luar yang Windows lukis di atas piksel paling tepi kad. Dijadikan bucu siku dan warna garis kad sendiri
constexpr DWORD CornerPreference = 33, BorderColor = 34;  // DWMWA_WINDOW_CORNER_PREFERENCE, DWMWA_BORDER_COLOR
constexpr double SmallestPart = .46;    // tinggi kad pada skrin besar tanpa skala Windows

UINT dpi_of(HWND window)  // GetDpiForWindow: Windows 10 1607
{
    using Ask = UINT(WINAPI *)(HWND);
    const auto ask = (Ask)(void *)GetProcAddress(GetModuleHandleW(L"user32.dll"), "GetDpiForWindow");
    if (ask)
        return ask(window);
    const HDC dc = GetDC(nullptr);
    const int dpi = GetDeviceCaps(dc, LOGPIXELSY);
    ReleaseDC(nullptr, dc);
    return (UINT)dpi;
}

std::wstring megabytes(int64_t bytes)
{
    return std::to_wstring(std::max<int64_t>(1, (bytes + 512 * 1024) / (1024 * 1024))) + L" MB now";
}
}  // namespace

SetupWindow::SetupWindow(std::string versions, std::string folder) : installer_(versions), versions_(std::move(versions)), folder_(std::move(folder)) {}

SetupWindow::~SetupWindow()
{
    installer_.cancel();
    if (work_.joinable())
        work_.join();
    target_.Reset();
    if (window_)
        DestroyWindow(window_);
}

bool SetupWindow::open()
{
    WNDCLASSEXW c;
    memset(&c, 0, sizeof(c));
    c.cbSize = sizeof(c);
    c.lpfnWndProc = window_proc;
    c.hInstance = GetModuleHandleW(nullptr);
    c.hIcon = LoadIconW(c.hInstance, MAKEINTRESOURCEW(1));
    c.lpszClassName = L"MALAYCITY setup";
    RegisterClassExW(&c);
    if (!page_.open())
        return false;
    // Bingkai biasa yang disorok (WM_NCCALCSIZE), sama dengan launcher: Windows tetap beri bayang dan animasi minimize
    window_ = CreateWindowExW(0, c.lpszClassName, L"MALAYCITY Setup", WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, 0, 0, (int)PageWidth, (int)PageHeight, nullptr, nullptr,
                              c.hInstance, this);
    if (!window_)
    {
        mc_log("setup: no window, Windows error %lu", GetLastError());
        return false;
    }
    const MARGINS shadow = {0, 0, 0, 1};
    DwmExtendFrameIntoClientArea(window_, &shadow);
    const DWORD square = 1, border = RGB(144, 28, 47);  // DWMWCP_DONOTROUND; Red 55% atas Night (setup_page.cpp)
    DwmSetWindowAttribute(window_, CornerPreference, &square, sizeof(square));
    DwmSetWindowAttribute(window_, BorderColor, &border, sizeof(border));
    look_at_folder();
    place(true);
    ShowWindow(window_, SW_SHOWNORMAL);
    SetForegroundWindow(window_);
    UpdateWindow(window_);
    return true;
}

void SetupWindow::run()
{
    MSG message;
    while (window_ && GetMessageW(&message, nullptr, 0, 0) > 0)
    {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
}

// Saiz ikut skala Windows, tak lebih kecil daripada hampir separuh skrin (4K tanpa skala), tak pernah lebih besar daripada skrin
void SetupWindow::place(bool first)
{
    POINT pointer = {0, 0};
    GetCursorPos(&pointer);
    MONITORINFO monitor;
    monitor.cbSize = sizeof(monitor);
    GetMonitorInfoW(first ? MonitorFromPoint(pointer, MONITOR_DEFAULTTOPRIMARY) : MonitorFromWindow(window_, MONITOR_DEFAULTTONEAREST), &monitor);
    const RECT &work = monitor.rcWork;
    const double room_w = work.right - work.left, room_h = work.bottom - work.top;
    if (first)  // ke monitor tu dulu, supaya skala yang dibaca ialah skala monitor tu
        SetWindowPos(window_, nullptr, work.left, work.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    const double wanted = std::max(dpi_of(window_) / 96.0, room_h * SmallestPart / PageHeight);
    scale_ = (float)std::min({wanted, room_h * .95 / PageHeight, room_w * .95 / PageWidth});
    const int w = (int)std::lround(PageWidth * scale_), h = (int)std::lround(PageHeight * scale_);
    SetWindowPos(window_, nullptr, (int)(work.left + (room_w - w) / 2), (int)(work.top + (room_h - h) / 2), w, h, SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    mc_log("setup: window %d x %d, %.2f screen pixels per page pixel", w, h, scale_);
}

LRESULT CALLBACK SetupWindow::window_proc(HWND window, UINT message, WPARAM w, LPARAM l)
{
    if (message == WM_NCCREATE)
    {
        const auto *created = reinterpret_cast<const CREATESTRUCTW *>(l);
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(created->lpCreateParams));
        static_cast<SetupWindow *>(created->lpCreateParams)->window_ = window;
    }
    SetupWindow *self = reinterpret_cast<SetupWindow *>(GetWindowLongPtrW(window, GWLP_USERDATA));
    return self ? self->handle(message, w, l) : DefWindowProcW(window, message, w, l);
}

Control SetupWindow::under(LPARAM client) const
{
    return control_at(view_.step, (float)GET_X_LPARAM(client) / scale_, (float)GET_Y_LPARAM(client) / scale_);
}

LRESULT SetupWindow::handle(UINT message, WPARAM w, LPARAM l)
{
    switch (message)
    {
    case WM_NCCALCSIZE:
        if (w)
            return 0;
        break;
    case WM_NCACTIVATE:
        return DefWindowProcW(window_, message, w, -1);
    case WM_NCHITTEST:  // selain butang, seluruh kad ialah bar tajuk
    {
        POINT at = {GET_X_LPARAM(l), GET_Y_LPARAM(l)};
        ScreenToClient(window_, &at);
        return under(MAKELPARAM(at.x, at.y)) == Control::None ? HTCAPTION : HTCLIENT;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
        paint();
        return 0;
    case WM_SETCURSOR:
        if (LOWORD(l) == HTCLIENT)
            return SetCursor(LoadCursorW(nullptr, (LPCWSTR)IDC_HAND)), TRUE;
        break;
    case WM_MOUSEMOVE:
        if (!tracking_)
        {
            TRACKMOUSEEVENT track = {sizeof(track), TME_LEAVE, window_, 0};
            tracking_ = TrackMouseEvent(&track) != FALSE;
        }
        hover(under(l));
        return 0;
    case WM_MOUSELEAVE:
        tracking_ = false;
        hover(Control::None);
        return 0;
    case WM_LBUTTONDOWN:
    case WM_LBUTTONDBLCLK:
        view_.pressed = view_.under = under(l);
        view_.focus = Control::None;
        SetCapture(window_);
        redraw();
        return 0;
    case WM_LBUTTONUP:
    {
        const Control c = std::exchange(view_.pressed, Control::None);
        ReleaseCapture();
        redraw();
        if (c != Control::None && c == under(l))
            click(c);
        return 0;
    }
    case WM_CAPTURECHANGED:
        view_.pressed = Control::None;
        redraw();
        return 0;
    case WM_KEYDOWN:
        key(w);
        return 0;
    case WM_TIMER:
    {
        double part;
        std::string what;
        installer_.progress(what, part);
        view_.doing = wide(what);
        const int before = (int)(view_.part * 100);
        view_.part += (std::max(part, view_.part) - view_.part) * .35;  // bergerak licin; tak pernah berundur
        if (const int now = (int)(view_.part * 100); now != before)
            SetWindowTextW(window_, (L"MALAYCITY Setup - " + std::to_wstring(now) + L"%").c_str());
        redraw();
        return 0;
    }
    case WM_DPICHANGED:
        place(false);
        redraw();
        return 0;
    case WM_CLOSE:
        click(Control::Close);
        return 0;
    case WM_NCDESTROY:
        SetWindowLongPtrW(window_, GWLP_USERDATA, 0);
        PostQuitMessage(0);
        return DefWindowProcW(std::exchange(window_, nullptr), message, w, l);
    case RunJob:
    {
        const std::unique_ptr<std::function<void()>> job(reinterpret_cast<std::function<void()> *>(l));
        (*job)();
        return 0;
    }
    }
    return DefWindowProcW(window_, message, w, l);
}

void SetupWindow::paint()
{
    RECT r;
    GetClientRect(window_, &r);
    const D2D1_SIZE_U size = {(UINT32)r.right, (UINT32)r.bottom};
    if (target_ && (target_->GetPixelSize().width != size.width || target_->GetPixelSize().height != size.height))
    {
        page_.forget();
        target_.Reset();
    }
    // Direct2D memilih kad grafik, atau CPU kalau tiada
    if (!target_ && FAILED(page_.factory()->CreateHwndRenderTarget(D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT, D2D1::PixelFormat(), 96, 96),
                                                                   D2D1::HwndRenderTargetProperties(window_, size), &target_)))
        mc_log("setup: Direct2D cannot draw in the window");
    if (target_)
    {
        target_->BeginDraw();
        page_.draw(target_.Get(), scale_, view_);
        if (FAILED(target_->EndDraw()))  // pemacu grafik dimulakan semula: buat semula pada lukisan seterusnya
        {
            page_.forget();
            target_.Reset();
            redraw();
        }
    }
    ValidateRect(window_, nullptr);
}

// ---- tetikus dan papan kekunci

void SetupWindow::hover(Control c)
{
    if (c == view_.under)
        return;
    view_.under = c;
    redraw();
}

void SetupWindow::key(WPARAM code)
{
    if (code == VK_ESCAPE)
        return click(Control::Close);
    if (code == VK_RETURN)
        return click(view_.focus == Control::None ? Control::Main : view_.focus);
    if (code == VK_SPACE && view_.focus != Control::None)
        return click(view_.focus);
    if (code != VK_TAB)
        return;
    const int step = GetKeyState(VK_SHIFT) < 0 ? -1 : 1, all = (int)Control::Close + 1;
    int c = (int)view_.focus;
    do
        c = (c + step + all) % all;
    while (c && box_of((Control)c, view_.step).right <= 0);
    view_.focus = (Control)c;
    redraw();
}

void SetupWindow::click(Control c)
{
    if (c != Control::Close && box_of(c, view_.step).right <= 0)
        return;
    if (c == Control::Change)
        change_folder();
    else if (c == Control::Shortcut)
    {
        view_.shortcut = !view_.shortcut;
        redraw();
    }
    else if (c == Control::Main)
        view_.step == Step::Ready ? play() : install();
    else if (c == Control::Close)
    {
        installer_.cancel();
        DestroyWindow(window_);
    }
}

// ---- kerja

template <class F> void SetupWindow::later(F job)
{
    auto *const one = new std::function<void()>(std::move(job));
    if (!PostMessageW(window_, RunJob, 0, reinterpret_cast<LPARAM>(one)))
        delete one;
}

void SetupWindow::look_at_folder()
{
    view_.folder = wide(windows_path(folder_));
    const bool game_files = !exists(folder_ + "data/.mc_index.json");
    const std::wstring rest = game_files ? L"2 GB of game files later" : L"";
    view_.size.clear();
    std::thread([this, window = window_, versions = versions_, folder = folder_, rest, number = ++looked_] {
        const int64_t bytes = Installer(versions).bytes(folder);
        auto *const job = new std::function<void()>([this, bytes, rest, number] {
            if (number != looked_)
                return;  // folder dah bertukar lagi
            view_.size = bytes < 0 ? rest : megabytes(bytes) + (rest.empty() ? L"" : L", " + rest);
            redraw();
        });
        if (!PostMessageW(window, RunJob, 0, reinterpret_cast<LPARAM>(job)))  // tetingkap dah ditutup
            delete job;
    }).detach();
}

void SetupWindow::change_folder()
{
    ComPtr<IFileOpenDialog> dialog;
    ComPtr<IShellItem> item;
    PWSTR path = nullptr;
    FILEOPENDIALOGOPTIONS options = 0;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dialog))))
        return;
    dialog->GetOptions(&options);
    dialog->SetOptions(options | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST);
    dialog->SetTitle(L"Choose the folder for MALAYCITY");
    if (SUCCEEDED(dialog->Show(window_)) && SUCCEEDED(dialog->GetResult(&item)) && SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)))
    {
        folder_ = chosen_folder(narrow(path));
        look_at_folder();
        redraw();
    }
    CoTaskMemFree(path);
}

void SetupWindow::install()
{
    if (work_.joinable())
        work_.join();
    view_.step = Step::Installing;
    view_.part = 0;
    view_.doing = wide(Program);
    view_.focus = view_.under = Control::None;
    SetTimer(window_, ProgressTimer, 33, nullptr);
    redraw();
    work_ = std::thread([this, folder = folder_, desktop = view_.shortcut] {
        CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        std::string error;
        const Installer::End end = installer_.run(folder, desktop, error);
        CoUninitialize();
        later([this, end, error] { installed(end, error); });
    });
}

void SetupWindow::installed(Installer::End end, const std::string &error)
{
    KillTimer(window_, ProgressTimer);
    SetWindowTextW(window_, L"MALAYCITY Setup");
    view_.step = end == Installer::End::Done ? Step::Ready : Step::Start;
    view_.ready = view_.shortcut ? L"MALAYCITY is on your desktop." : L"MALAYCITY is in the Start menu.";
    redraw();
    if (end == Installer::End::Failed)
        MessageBoxW(window_, wide(error).c_str(), L"MALAYCITY Setup", MB_OK | MB_ICONWARNING);
}

void SetupWindow::play()
{
    const std::string program = windows_path(folder_ + Program), folder = windows_path(folder_);
    std::string line = "\"" + program + "\"";
    STARTUPINFOA start;
    PROCESS_INFORMATION made;
    memset(&start, 0, sizeof(start));
    start.cb = sizeof(start);
    if (!CreateProcessA(program.c_str(), line.data(), nullptr, nullptr, FALSE, 0, nullptr, folder.c_str(), &start, &made))
    {
        mc_log("setup: %s was not started, Windows error %lu", program.c_str(), GetLastError());
        MessageBoxW(window_, L"MALAYCITY could not be started. Open it from the Start menu.", L"MALAYCITY Setup", MB_OK | MB_ICONWARNING);
        return;
    }
    AllowSetForegroundWindow(made.dwProcessId);
    CloseHandle(made.hThread);
    CloseHandle(made.hProcess);
    DestroyWindow(window_);
}
}  // namespace setup
