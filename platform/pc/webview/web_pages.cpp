// C++17, platform/pc/webview/web_pages.cpp, Windows 10 1903 ke atas (PC). Lihat web_pages.h.
#include "web_pages.h"

#include "web_layer.h"
#include "webview2_parts.h"

#include <cstdarg>
#include <cstdio>
#include <vector>

namespace mcpc
{
namespace
{
const int MostRestarts = 5;
const DWORD RestartWait = 500;  // ms

struct Page : std::enable_shared_from_this<Page>
{
    struct Asking  // mikrofon: halaman menunggu jawapan pemain
    {
        Com<ICoreWebView2PermissionRequestedEventArgs> request;
        Com<ICoreWebView2Deferral> wait;
    };

    const WebPages::Setup &setup;
    const int number;
    std::string address;
    bool shown = false, covered = false, away = false, broken = false, making = false, stopped = false, focused = false, given_up = false;
    int browser = 0;       // WebHost::browser yang membuatnya
    int restarts = 0;
    DWORD again = 0;       // proses halaman mati: bila ia dibuka semula
    UINT64 navigation = 0;  // muatan halaman utama yang terbaru
    Com<wuc::IVisual> visual;
    Com<ICoreWebView2CompositionController> composition;
    Com<ICoreWebView2Controller> controller;
    Com<ICoreWebView2> view;
    std::vector<std::unique_ptr<Asking>> asking;

    Page(const WebPages::Setup &s, int n, std::string a) : setup(s), number(n), address(std::move(a)) {}

    void log(const char *format, ...) const __attribute__((format(printf, 2, 3)))
    {
        char text[600];
        va_list args;
        va_start(args, format);
        vsnprintf(text, sizeof(text), format, args);
        va_end(args);
        setup.log(text);
    }

    bool good(HRESULT result, const char *what) const
    {
        if (FAILED(result))
            log("cef: page %d: %s failed, %#010lx", number, what, (unsigned long)result);
        return SUCCEEDED(result);
    }

    void fail()
    {
        broken = true;
        apply();
        setup.loaded(number, 0);
    }

    // ---- dibuat dengan pelayar mcui

    void make(const WebHost &host)
    {
        making = true;
        browser = host.browser;
        Com<wuc::IContainerVisual> box;
        if (!visual && (!good(host.compositor->CreateContainerVisual(box.put()), "a visual") ||
                        !good(box.as(__uuidof(wuc::IVisual), visual), "the visual interface") ||
                        !good(host.pages->InsertBelow(visual.get(), host.interface_page), "the visual in the tree")))
            return give_up();
        const std::weak_ptr<Page> weak = weak_from_this();
        if (!good(host.environment->CreateCoreWebView2CompositionController(
                      setup.window,
                      On<ICoreWebView2CreateCoreWebView2CompositionControllerCompletedHandler, HRESULT, ICoreWebView2CompositionController *>(
                          IID_ICoreWebView2CreateCoreWebView2CompositionControllerCompletedHandler,
                          [weak](HRESULT failed, ICoreWebView2CompositionController *made) {
                              const auto self = weak.lock();
                              if (self && !self->stopped)
                                  self->made(failed, made);
                          })),
                  "the page"))
            give_up();
    }

    void give_up()
    {
        given_up = true;
        fail();
    }

    void made(HRESULT error, ICoreWebView2CompositionController *object)
    {
        making = false;
        if (!good(error, "the page") || !object)
            return give_up();
        composition.keep(object);
        Com<ICoreWebView2Controller2> colour;
        if (!good(composition.as(IID_ICoreWebView2Controller, controller), "the page control") ||
            !good(composition->put_RootVisualTarget(visual.get()), "the page on its visual") || !good(controller->get_CoreWebView2(view.put()), "the page itself") ||
            !good(controller.as(IID_ICoreWebView2Controller2, colour), "the page colour") ||
            !good(colour->put_DefaultBackgroundColor(COREWEBVIEW2_COLOR{0, 0, 0, 0}), "the page colour"))
            return give_up();
        place();
        page_rules(view.get(), controller.get());
        listen();
        const std::weak_ptr<Page> weak = weak_from_this();
        if (!good(view->AddScriptToExecuteOnDocumentCreated(
                      wide(setup.script).c_str(), On<ICoreWebView2AddScriptToExecuteOnDocumentCreatedCompletedHandler, HRESULT, LPCWSTR>(
                                                      IID_ICoreWebView2AddScriptToExecuteOnDocumentCreatedCompletedHandler,
                                                      [weak](HRESULT, LPCWSTR) {
                                                          const auto self = weak.lock();
                                                          if (self && !self->stopped)
                                                              self->go();
                                                      })),
                  "cef.js"))
            give_up();
    }

    void place()
    {
        if (visual)
            visual->put_Size(wuc::Vector2{(float)setup.width, (float)setup.height});
        if (!controller)
            return;
        Com<ICoreWebView2Controller3> sizes;
        if (SUCCEEDED(controller.as(IID_ICoreWebView2Controller3, sizes)))
        {
            sizes->put_ShouldDetectMonitorScaleChanges(FALSE);
            sizes->put_BoundsMode(COREWEBVIEW2_BOUNDS_MODE_USE_RAW_PIXELS);
            sizes->put_RasterizationScale(1.0);
        }
        controller->put_Bounds(RECT{0, 0, setup.width, setup.height});
        apply();
    }

    void apply()
    {
        const bool seen = shown && !covered && !broken;
        if (visual)
            visual->put_IsVisible(seen);
        if (!controller)
            return;
        controller->put_IsVisible(seen);
        Com<ICoreWebView2_8> sound;
        if (SUCCEEDED(view.as(IID_ICoreWebView2_8, sound)))
            sound->put_IsMuted(!shown || covered || away);
    }

    // ---- kebenaran

    // Papan keratan selepas klik atau kekunci pemain (butang "Paste" halaman) dibenarkan, mikrofon ditanya, yang lain tidak. Jawapannya tak disimpan
    // dalam profil Edge: app yang mengingatnya
    void wants(ICoreWebView2PermissionRequestedEventArgs *args)
    {
        COREWEBVIEW2_PERMISSION_KIND kind = COREWEBVIEW2_PERMISSION_KIND_UNKNOWN_PERMISSION;
        BOOL pressed = FALSE;
        args->get_PermissionKind(&kind);
        args->get_IsUserInitiated(&pressed);
        Com<ICoreWebView2PermissionRequestedEventArgs3> memory;
        if (SUCCEEDED(args->QueryInterface(IID_ICoreWebView2PermissionRequestedEventArgs3, memory.put_void())))
            memory->put_SavesInProfile(FALSE);
        std::unique_ptr<Asking> question(new Asking);
        LPWSTR site = nullptr;
        if (kind == COREWEBVIEW2_PERMISSION_KIND_MICROPHONE && SUCCEEDED(args->GetDeferral(question->wait.put())) && SUCCEEDED(args->get_Uri(&site)))
        {
            question->request.keep(args);
            asking.push_back(std::move(question));
            setup.said(number, "ask\nmicrophone\n" + take(site));
            return;
        }
        const bool yes = kind == COREWEBVIEW2_PERMISSION_KIND_AUTOPLAY || (kind == COREWEBVIEW2_PERMISSION_KIND_CLIPBOARD_READ && pressed);
        args->put_State(yes ? COREWEBVIEW2_PERMISSION_STATE_ALLOW : COREWEBVIEW2_PERMISSION_STATE_DENY);
    }

    void answer(bool yes)
    {
        for (const auto &question : asking)
        {
            question->request->put_State(yes ? COREWEBVIEW2_PERMISSION_STATE_ALLOW : COREWEBVIEW2_PERMISSION_STATE_DENY);
            question->wait->Complete();
        }
        asking.clear();
    }

    // WebView2 membuka tetingkap alat pembangun tapi tak memberi cara menutupnya: dicari di antara tetingkap proses pelayarnya
    void tools(bool on) const
    {
        if (!view)
            return;
        if (on)
        {
            good(view->OpenDevToolsWindow(), "the developer tools");
            return;
        }
        struct Search
        {
            DWORD process;
            std::wstring page;
        } search = {0, wide(address.substr(address.find("://") == std::string::npos ? 0 : address.find("://") + 3))};
        UINT32 process = 0;
        view->get_BrowserProcessId(&process);
        search.process = process;
        EnumWindows(
            [](HWND window, LPARAM data) -> BOOL {
                const Search &s = *reinterpret_cast<const Search *>(data);
                DWORD owner = 0;
                wchar_t title[600] = L"";
                GetWindowThreadProcessId(window, &owner);
                if (owner == s.process && GetWindowTextW(window, title, 600) && wcsncmp(title, L"DevTools", 8) == 0 && wcsstr(title, s.page.c_str()))
                    PostMessageW(window, WM_CLOSE, 0, 0);
                return TRUE;
            },
            reinterpret_cast<LPARAM>(&search));
    }

    // ---- muatan

    void go()
    {
        if (view && !good(view->Navigate(wide(address).c_str()), "opening the address"))
            fail();
    }

    void listen()
    {
        EventRegistrationToken token;
        const std::weak_ptr<Page> weak = weak_from_this();
        const auto with = [weak](auto call) {
            return [weak, call](auto *, auto *args) {
                const auto self = weak.lock();
                if (self && !self->stopped)
                    call(*self, args);
            };
        };
        view->add_WebMessageReceived(On<ICoreWebView2WebMessageReceivedEventHandler, ICoreWebView2 *, ICoreWebView2WebMessageReceivedEventArgs *>(
                                         IID_ICoreWebView2WebMessageReceivedEventHandler,
                                         with([](Page &self, ICoreWebView2WebMessageReceivedEventArgs *args) {
                                             LPWSTR text = nullptr;
                                             if (SUCCEEDED(args->TryGetWebMessageAsString(&text)))
                                                 self.setup.said(self.number, take(text));
                                         })),
                                     &token);
        view->add_NavigationStarting(On<ICoreWebView2NavigationStartingEventHandler, ICoreWebView2 *, ICoreWebView2NavigationStartingEventArgs *>(
                                         IID_ICoreWebView2NavigationStartingEventHandler,
                                         with([](Page &self, ICoreWebView2NavigationStartingEventArgs *args) {
                                             args->get_NavigationId(&self.navigation);
                                             self.broken = false;
                                             self.apply();
                                         })),
                                     &token);
        view->add_NavigationCompleted(On<ICoreWebView2NavigationCompletedEventHandler, ICoreWebView2 *, ICoreWebView2NavigationCompletedEventArgs *>(
                                          IID_ICoreWebView2NavigationCompletedEventHandler,
                                          with([](Page &self, ICoreWebView2NavigationCompletedEventArgs *args) { self.arrived(args); })),
                                      &token);
        view->add_NewWindowRequested(On<ICoreWebView2NewWindowRequestedEventHandler, ICoreWebView2 *, ICoreWebView2NewWindowRequestedEventArgs *>(
                                         IID_ICoreWebView2NewWindowRequestedEventHandler,
                                         with([](Page &, ICoreWebView2NewWindowRequestedEventArgs *args) { args->put_Handled(TRUE); })),
                                     &token);
        view->add_PermissionRequested(On<ICoreWebView2PermissionRequestedEventHandler, ICoreWebView2 *, ICoreWebView2PermissionRequestedEventArgs *>(
                                          IID_ICoreWebView2PermissionRequestedEventHandler,
                                          with([](Page &self, ICoreWebView2PermissionRequestedEventArgs *args) { self.wants(args); })),
                                      &token);
        view->add_ProcessFailed(On<ICoreWebView2ProcessFailedEventHandler, ICoreWebView2 *, ICoreWebView2ProcessFailedEventArgs *>(
                                    IID_ICoreWebView2ProcessFailedEventHandler,
                                    with([](Page &self, ICoreWebView2ProcessFailedEventArgs *args) {
                                        COREWEBVIEW2_PROCESS_FAILED_KIND kind = COREWEBVIEW2_PROCESS_FAILED_KIND_UNKNOWN_PROCESS_EXITED;
                                        args->get_ProcessFailedKind(&kind);
                                        if (kind == COREWEBVIEW2_PROCESS_FAILED_KIND_RENDER_PROCESS_EXITED)
                                            self.process_ended();  // proses pelayar: WebLayer membukanya semula, kemudian frame()
                                    })),
                                &token);
        composition->add_CursorChanged(On<ICoreWebView2CursorChangedEventHandler, ICoreWebView2CompositionController *, IUnknown *>(
                                           IID_ICoreWebView2CursorChangedEventHandler, with([](Page &self, IUnknown *) { self.show_cursor(); })),
                                       &token);
        const auto focus = [&](bool now) {
            return On<ICoreWebView2FocusChangedEventHandler, ICoreWebView2Controller *, IUnknown *>(
                IID_ICoreWebView2FocusChangedEventHandler, with([now](Page &self, IUnknown *) {
                    self.focused = now;
                    if (now)
                        self.setup.keyboard(true);
                }));
        };
        controller->add_GotFocus(focus(true), &token);
        controller->add_LostFocus(focus(false), &token);
        controller->add_AcceleratorKeyPressed(
            On<ICoreWebView2AcceleratorKeyPressedEventHandler, ICoreWebView2Controller *, ICoreWebView2AcceleratorKeyPressedEventArgs *>(
                IID_ICoreWebView2AcceleratorKeyPressedEventHandler, with([](Page &self, ICoreWebView2AcceleratorKeyPressedEventArgs *args) {
                    COREWEBVIEW2_KEY_EVENT_KIND kind = COREWEBVIEW2_KEY_EVENT_KIND_KEY_UP;
                    UINT key = 0;
                    args->get_KeyEventKind(&kind);
                    args->get_VirtualKey(&key);
                    if ((kind == COREWEBVIEW2_KEY_EVENT_KIND_KEY_DOWN || kind == COREWEBVIEW2_KEY_EVENT_KIND_SYSTEM_KEY_DOWN) && self.setup.key(key))
                        args->put_Handled(TRUE);
                })),
            &token);
    }

    // IsSuccess juga palsu untuk 404: kod HTTP yang menentukan. Halaman tanpa http (data:, about:blank) tiada kod
    void arrived(ICoreWebView2NavigationCompletedEventArgs *args)
    {
        UINT64 id = 0;
        args->get_NavigationId(&id);
        if (id != navigation)
            return;  // alamat lain diminta semasa yang ni masih dimuat
        BOOL success = FALSE;
        int code = 0;
        COREWEBVIEW2_WEB_ERROR_STATUS why = COREWEBVIEW2_WEB_ERROR_STATUS_UNKNOWN;
        args->get_IsSuccess(&success);
        args->get_WebErrorStatus(&why);
        Com<ICoreWebView2NavigationCompletedEventArgs2> more;
        if (SUCCEEDED(args->QueryInterface(IID_ICoreWebView2NavigationCompletedEventArgs2, more.put_void())))
            more->get_HttpStatusCode(&code);
        if (!code && success)
            code = 200;
        if (!code)
        {
            log("cef: page %d: cannot load %.300s, error %d", number, address.c_str(), (int)why);
            return fail();
        }
        restarts = 0;
        setup.loaded(number, code);
    }

    void process_ended()
    {
        if (++restarts > MostRestarts)
        {
            log("cef: page %d: its process keeps ending, page given up", number);
            return fail();
        }
        log("cef: page %d: its process ended, page opened again", number);
        again = GetTickCount() + RestartWait;  // bukan dari dalam panggilan balik ni
    }

    void lost_browser()
    {
        asking.clear();
        view.reset();
        controller.reset();
        composition.reset();
        focused = false;
    }

    void show_cursor() const
    {
        UINT32 id = 0;
        if (SUCCEEDED(composition->get_SystemCursorId(&id)))
            setup.cursor(id);
    }

    void run(const std::string &js) const
    {
        if (view)
            view->ExecuteScript(wide(js).c_str(), nullptr);
    }

    void stop(const WebHost &host)
    {
        answer(false);
        stopped = true;
        if (controller)
            controller->Close();
        if (visual && host.pages)
            host.pages->Remove(visual.get());
    }
};
}  // namespace

struct WebPages::Parts
{
    Setup setup;
    std::vector<std::shared_ptr<Page>> pages;  // ikut susunan dibuka
    Page *holder = nullptr;
    bool covered = false;  // menu GTA terbuka
    bool panel = false;    // panel mcui terbuka
    bool away = false;     // tetingkap lain di depan
    bool had_keyboard = false;
    POINT corner = {0, 0};  // tetingkap game di skrin

    Page *find(int number) const
    {
        for (const auto &page : pages)
            if (page->number == number)
                return page.get();
        return nullptr;
    }

    // Halaman di bawah mcui ikut susunan dibuka; yang memegang input paling atas
    void arrange() const
    {
        const WebHost host = setup.layer->host();
        if (!host.pages)
            return;
        for (const auto &page : pages)
        {
            if (!page->visual)
                continue;
            host.pages->Remove(page->visual.get());
            if (page.get() == holder && !panel)
                host.pages->InsertAtTop(page->visual.get());
            else
                host.pages->InsertBelow(page->visual.get(), host.interface_page);
        }
    }

    void focus(Page *page)
    {
        if (holder == page)
            return;
        holder = page;
        arrange();
        if (holds())
            take_keyboard();
        else
            give_keyboard();
        setup.cursor(0);
    }

    bool holds() const { return holder && !panel && !covered && holder->controller; }

    void take_keyboard()
    {
        if (!holds())
            return;
        had_keyboard = true;
        holder->good(holder->controller->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC), "the keyboard for the page");
    }

    void give_keyboard()  // ke tetingkap game; panel mcui yang terbuka sudah memegangnya sendiri
    {
        if (!had_keyboard)
            return;
        had_keyboard = false;
        if (panel)
            return;
        SetFocus(setup.window);
        setup.keyboard(false);
    }
};

WebPages::WebPages(const Setup &setup) : p_(new Parts)
{
    p_->setup = setup;
}

WebPages::~WebPages()
{
    for (const auto &page : p_->pages)
        page->stop(p_->setup.layer->host());
}

void WebPages::open(int number, const std::string &address)
{
    p_->pages.push_back(std::make_shared<Page>(p_->setup, number, address));
    p_->pages.back()->covered = p_->covered;
    p_->pages.back()->away = p_->away;
    frame();
}

void WebPages::close(int number)
{
    Page *page = p_->find(number);
    if (!page)
        return;
    if (p_->holder == page)
        p_->focus(nullptr);
    page->stop(p_->setup.layer->host());
    for (size_t i = 0; i < p_->pages.size(); ++i)
        if (p_->pages[i].get() == page)
        {
            p_->pages.erase(p_->pages.begin() + (ptrdiff_t)i);
            break;
        }
}

void WebPages::load(int number, const std::string &address)
{
    Page *page = p_->find(number);
    if (!page)
        return;
    page->address = address;
    if (page->given_up)
        page->fail();
    else
        page->go();  // belum siap dibuat: made() yang membukanya
}

void WebPages::show(int number, bool on)
{
    if (Page *page = p_->find(number))
    {
        page->shown = on;
        page->apply();
    }
}

void WebPages::focus(int number, bool on)
{
    Page *page = p_->find(number);
    if (on && page)
        p_->focus(page);
    else if (page && p_->holder == page)
        p_->focus(nullptr);
}

void WebPages::script(int number, const std::string &javascript)
{
    if (const Page *page = p_->find(number))
        page->run(javascript);
}

void WebPages::show_all(bool on)
{
    p_->covered = !on;
    for (const auto &page : p_->pages)
    {
        page->covered = !on;
        page->apply();
    }
    if (on)
        p_->take_keyboard();
    else
        p_->give_keyboard();
}

void WebPages::tools(int number, bool on)
{
    if (const Page *page = p_->find(number))
        page->tools(on);
}

void WebPages::answer(int number, bool yes)
{
    if (Page *page = p_->find(number))
        page->answer(yes);
}

void WebPages::frame()
{
    if (p_->pages.empty())
        return;
    POINT corner = {0, 0};
    ClientToScreen(p_->setup.window, &corner);
    if (corner.x != p_->corner.x || corner.y != p_->corner.y)
    {
        p_->corner = corner;
        for (const auto &page : p_->pages)
            if (page->controller)
                page->controller->NotifyParentWindowPositionChanged();  // senarai <select> ialah tetingkap sendiri
    }
    const WebHost host = p_->setup.layer->host();
    const DWORD now = GetTickCount();
    for (size_t i = 0; i < p_->pages.size(); ++i)  // open() dan panggilan balik boleh menambah halaman
    {
        const std::shared_ptr<Page> page = p_->pages[i];
        if (page->given_up)
            continue;
        if (page->browser && page->browser != host.browser && host.environment)
        {
            page->lost_browser();
            if (p_->holder == page.get())
                p_->had_keyboard = false;
        }
        if (host.environment && page->browser != host.browser)
        {
            page->make(host);
            p_->arrange();
            page->place();
        }
        else if (page->again && (LONG)(now - page->again) >= 0)
        {
            page->again = 0;
            page->go();
        }
    }
    if (p_->holds() && !p_->had_keyboard)
        p_->take_keyboard();  // difokus sebelum siap dibuat
}

void WebPages::resize(int width, int height)
{
    p_->setup.width = width;
    p_->setup.height = height;
    for (const auto &page : p_->pages)
        page->place();
}

void WebPages::panel(bool open)
{
    if (p_->panel == open)
        return;
    p_->panel = open;
    p_->arrange();
    if (!open)
        p_->take_keyboard();
}

void WebPages::away(bool on)
{
    p_->away = on;
    for (const auto &page : p_->pages)
    {
        page->away = on;
        page->apply();
    }
}

bool WebPages::holds() const
{
    return p_->holds();
}

void WebPages::mouse(UINT message, unsigned keys, unsigned data, int x, int y)
{
    if (p_->holder && p_->holder->composition)
        p_->holder->composition->SendMouseInput((COREWEBVIEW2_MOUSE_EVENT_KIND)message, (COREWEBVIEW2_MOUSE_EVENT_VIRTUAL_KEYS)keys, data, POINT{x, y});
}

void WebPages::take_keyboard()
{
    p_->take_keyboard();
}
}  // namespace mcpc
