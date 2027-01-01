// C++17, platform/pc/webview/web_layer.cpp, Windows 10 1903 ke atas (PC). Lihat web_layer.h.
// WebView2 dalam "visual hosting" (ICoreWebView2CompositionController): halaman ditampal pada visual Windows.UI.Composition, tetikus kita
// sendiri yang hantar, jadi klik di tempat kosong tak pernah sampai ke halaman.
#include "web_layer.h"

#include "winrt_abi.h"

#include <WebView2.h>
#include <dispatcherqueue.h>
#include <roapi.h>
#include <winstring.h>

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// Header mingw-w64 (widl) menyebut jenis ni dalam ruang nama Composition tanpa takrifnya
namespace ABI::Windows::UI::Composition
{
struct Vector2
{
    FLOAT x, y;
};
enum DirectXAlphaMode : int;
enum DirectXPixelFormat : int;
}  // namespace ABI::Windows::UI::Composition
#include <windows.ui.composition.h>

namespace mcpc
{
namespace
{
namespace wuc = ABI::Windows::UI::Composition;

// WebView2 yang paling lama diterima. Runtime mengemas kini dirinya sendiri, jadi PC pemain hampir sentiasa jauh lebih baru
const wchar_t *const OldestRuntime = L"94.0.992.31";
// Halaman ialah UI game: bunyi tanpa klik dulu, dan jangan berhenti melukis bila Windows sangka tetingkap terlindung
const wchar_t *const Arguments =
    L"--autoplay-policy=no-user-gesture-required --disable-features=CalculateNativeWinOcclusion --disable-background-timer-throttling "
    L"--disable-backgrounding-occluded-windows --disable-renderer-backgrounding";
const wchar_t *const Host = L"malaycity.app";
const char *const HostUrl = "https://malaycity.app/";

// Jambatan yang sama dengan telefon (UiOverlay.java, MCUiOverlay.swift). Baris pertama mesej = jenis
const wchar_t *const Bridge =
    L"(function(){if(!window.chrome||!chrome.webview)return;var p=function(k,v){chrome.webview.postMessage(k+'\\n'+v)};"
    L"window.mcNative={send:function(e,j){p('s',e+'\\n'+(j==null?'[]':j))},setModal:function(b){p('m',b?1:0)},"
    L"setHot:function(x,y,w,h){p('h',w>0&&h>0?JSON.stringify([[x,y,w,h]]):'[]')},setHots:function(t){p('h',t)},"
    L"showIme:function(){p('k',1)},takeKeys:function(on){p('k',on)},setPointer:function(n){p('p',+n||0)}};"
    L"window.addEventListener('error',function(e){p('e',e.message+' ('+e.filename+':'+e.lineno+')')})})();";

std::wstring wide(const std::string &text)
{
    const int n = MultiByteToWideChar(CP_UTF8, 0, text.data(), (int)text.size(), nullptr, 0);
    std::wstring out((size_t)n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), (int)text.size(), &out[0], n);
    return out;
}

std::string narrow(const wchar_t *text)
{
    if (!text)
        return {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
    std::string out((size_t)(n > 0 ? n : 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text, -1, &out[0], n, nullptr, nullptr);
    out.pop_back();
    return out;
}

std::string take(LPWSTR text)  // teks yang WebView2 suruh kita lepaskan
{
    std::string out = narrow(text);
    CoTaskMemFree(text);
    return out;
}

std::wstring folder_path(std::string path)  // '/' -> '\', tanpa garis miring di hujung
{
    for (char &c : path)
        if (c == '/')
            c = '\\';
    while (path.size() > 3 && path.back() == '\\')
        path.pop_back();
    return wide(path);
}

std::string quoted(const std::string &text)
{
    std::string out = "\"";
    for (const char c : text)
    {
        if (c == '"' || c == '\\')
            out += '\\';
        out += c;
    }
    return out + "\"";
}

// Penerima panggilan balik WebView2: semuanya ada dua nilai
template <class Interface, class A, class B>
class Receiver final : public Interface
{
public:
    Receiver(REFIID iid, std::function<void(A, B)> call) : iid_(iid), call_(std::move(call)) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void **object) override
    {
        if (!object)
            return E_POINTER;
        if (!IsEqualIID(iid, iid_) && !IsEqualIID(iid, IID_IUnknown))
        {
            *object = nullptr;
            return E_NOINTERFACE;
        }
        *object = static_cast<Interface *>(this);
        AddRef();
        return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return (ULONG)InterlockedIncrement(&count_); }
    ULONG STDMETHODCALLTYPE Release() override
    {
        const LONG left = InterlockedDecrement(&count_);
        if (!left)
            delete this;
        return (ULONG)left;
    }
    HRESULT STDMETHODCALLTYPE Invoke(A a, B b) override
    {
        call_(a, b);
        return S_OK;
    }

private:
    const IID iid_;
    const std::function<void(A, B)> call_;
    LONG count_ = 1;
};

template <class Interface, class A, class B>
class On  // hidup sepanjang satu panggilan; WebView2 pegang rujukannya sendiri
{
public:
    On(REFIID iid, std::function<void(A, B)> call) { *object_.put() = new Receiver<Interface, A, B>(iid, std::move(call)); }
    operator Interface *() const { return object_.get(); }

private:
    Com<Interface> object_;
};

class Options final : public ICoreWebView2EnvironmentOptions
{
public:
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void **object) override
    {
        if (!object)
            return E_POINTER;
        const bool good = IsEqualIID(iid, IID_ICoreWebView2EnvironmentOptions) || IsEqualIID(iid, IID_IUnknown);
        *object = good ? static_cast<ICoreWebView2EnvironmentOptions *>(this) : nullptr;
        if (good)
            AddRef();
        return good ? S_OK : E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return (ULONG)InterlockedIncrement(&count_); }
    ULONG STDMETHODCALLTYPE Release() override
    {
        const LONG left = InterlockedDecrement(&count_);
        if (!left)
            delete this;
        return (ULONG)left;
    }
    HRESULT STDMETHODCALLTYPE get_AdditionalBrowserArguments(LPWSTR *value) override { return copy(Arguments, value); }
    HRESULT STDMETHODCALLTYPE put_AdditionalBrowserArguments(LPCWSTR) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE get_Language(LPWSTR *value) override { return copy(L"en-US", value); }
    HRESULT STDMETHODCALLTYPE put_Language(LPCWSTR) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE get_TargetCompatibleBrowserVersion(LPWSTR *value) override { return copy(OldestRuntime, value); }
    HRESULT STDMETHODCALLTYPE put_TargetCompatibleBrowserVersion(LPCWSTR) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE get_AllowSingleSignOnUsingOSPrimaryAccount(BOOL *allow) override
    {
        *allow = FALSE;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE put_AllowSingleSignOnUsingOSPrimaryAccount(BOOL) override { return E_NOTIMPL; }

private:
    static HRESULT copy(const wchar_t *text, LPWSTR *value)
    {
        const size_t size = (wcslen(text) + 1) * sizeof(wchar_t);
        *value = (LPWSTR)CoTaskMemAlloc(size);
        if (!*value)
            return E_OUTOFMEMORY;
        memcpy(*value, text, size);
        return S_OK;
    }
    LONG count_ = 1;
};

class Name  // HSTRING untuk satu panggilan
{
public:
    explicit Name(const wchar_t *text) { WindowsCreateStringReference(text, (UINT32)wcslen(text), &header_, &string_); }
    operator HSTRING() const { return string_; }

private:
    HSTRING_HEADER header_;
    HSTRING string_ = nullptr;
};

HMODULE loader()  // WebView2Loader.dll sebelah malaycity.exe
{
    static const HMODULE module = LoadLibraryW(L"WebView2Loader.dll");
    return module;
}

template <class Function>
Function loader_function(const char *name)
{
    return loader() ? reinterpret_cast<Function>(reinterpret_cast<void *>(GetProcAddress(loader(), name))) : nullptr;
}
}  // namespace

struct WebLayer::Parts : std::enable_shared_from_this<WebLayer::Parts>
{
    Setup setup;
    bool loaded = false, shown = false, modal = false, top = false, focused = false, wants_keyboard = false, hidden = false, stopped = false;
    int restarts = 0, lost = 0;
    std::vector<Area> hot;
    std::vector<std::string> waiting;

    Com<ABI::Windows::System::IDispatcherQueueController> queue;
    Com<wuc::ICompositor> compositor;
    Com<wuc::ICompositionTarget> target;
    Com<wuc::IVisual> root, page;
    std::vector<std::unique_ptr<Com<IInspectable>>> items;  // yang terakhir dipakai; yang lama disimpan, thread lukisan mungkin masih memegangnya
    Com<ICoreWebView2Environment3> environment;
    Com<ICoreWebView2CompositionController> composition;
    Com<ICoreWebView2Controller> controller;
    Com<ICoreWebView2> view;

    void log(const char *format, ...) const __attribute__((format(printf, 2, 3)))
    {
        char text[600];
        va_list args;
        va_start(args, format);
        vsnprintf(text, sizeof(text), format, args);
        va_end(args);
        if (setup.log)
            setup.log(text);
    }

    bool good(HRESULT result, const char *what) const
    {
        if (FAILED(result))
            log("page layer: %s failed, %#010lx", what, (unsigned long)result);
        return SUCCEEDED(result);
    }

    void give_up()
    {
        if (setup.ready)
            setup.ready(false);
    }

    // ---- Windows.UI.Composition

    bool new_box(Com<wuc::IContainerVisual> &box, Com<wuc::IVisual> &visual)
    {
        return good(compositor->CreateContainerVisual(box.put()), "a visual") &&
               good(box.as(__uuidof(wuc::IVisual), visual), "the visual interface");
    }

    bool make_visuals()
    {
        // barisan kerja untuk thread tetingkap: Compositor memerlukannya, dan ia jalan dalam gelung mesej biasa. Dicari masa jalan: exe mesti
        // tetap boleh dibuka di tempat yang tiada CoreMessaging.dll (Wine)
        const HMODULE messaging = LoadLibraryW(L"CoreMessaging.dll");
        const auto make_queue =
            messaging ? reinterpret_cast<decltype(&CreateDispatcherQueueController)>(
                            reinterpret_cast<void *>(GetProcAddress(messaging, "CreateDispatcherQueueController")))
                      : nullptr;
        const DispatcherQueueOptions options = {sizeof(options), DQTYPE_THREAD_CURRENT, DQTAT_COM_STA};
        if (!queue && !good(make_queue ? make_queue(options, queue.put()) : E_NOTIMPL, "the dispatcher queue"))
            return false;
        Com<IInspectable> made;
        if (!good(RoActivateInstance(Name(L"Windows.UI.Composition.Compositor"), made.put()), "the compositor") ||
            !good(made.as(__uuidof(wuc::ICompositor), compositor), "the compositor interface"))
            return false;
        Com<wuc::IContainerVisual> root_box, page_box;
        Com<wuc::IVisualCollection> children;
        if (!new_box(root_box, root) || !new_box(page_box, page) || !good(root_box->get_Children(children.put()), "the visual tree") ||
            !good(children->InsertAtTop(page.get()), "the page visual"))
            return false;
        set_sizes();
        make_item();
        return true;
    }

    void make_item()  // gambar halaman pada saiz sekarang
    {
        Com<CaptureItemStatics> maker;
        std::unique_ptr<Com<IInspectable>> made(new Com<IInspectable>);
        if (good(RoGetActivationFactory(Name(L"Windows.Graphics.Capture.GraphicsCaptureItem"), IID_CaptureItemStatics, maker.put_void()),
                 "the capture factory") &&
            good(maker->CreateFromVisual(root.get(), made->put()), "the capture of the page"))
            items.push_back(std::move(made));
    }

    void set_sizes()
    {
        const wuc::Vector2 size = {(float)setup.width, (float)setup.height};
        if (root)
            root->put_Size(size);
        if (page)
            page->put_Size(size);
    }

    void show_on_top()
    {
        if (!compositor || !root)
            return;
        if (top && !target)
        {
            Com<CompositorDesktopInterop> desktop;
            Com<IInspectable> made;
            if (!good(compositor.as(IID_CompositorDesktopInterop, desktop), "the window compositor") ||
                !good(desktop->CreateDesktopWindowTarget(setup.window, TRUE, made.put()), "the window target") ||
                !good(made.as(__uuidof(wuc::ICompositionTarget), target), "the window target interface"))
                return;
        }
        if (target)
            good(target->put_Root(top ? root.get() : nullptr), "the page on the window");
    }

    // ---- WebView2

    bool make_browser()
    {
        typedef HRESULT(STDAPICALLTYPE * Create)(PCWSTR, PCWSTR, ICoreWebView2EnvironmentOptions *,
                                                 ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *);
        const auto create = loader_function<Create>("CreateCoreWebView2EnvironmentWithOptions");
        if (!create)
        {
            log("page layer: WebView2Loader.dll is missing next to malaycity.exe");
            return false;
        }
        Com<Options> options;
        *options.put() = new Options;
        const std::weak_ptr<Parts> weak = weak_from_this();
        const HRESULT result = create(
            nullptr, folder_path(setup.browser_files).c_str(), options.get(),
            On<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler, HRESULT, ICoreWebView2Environment *>(
                IID_ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler, [weak](HRESULT error, ICoreWebView2Environment *made) {
                    const auto self = weak.lock();
                    if (self && !self->stopped)
                        self->browser_made(error, made);
                }));
        return good(result, "opening WebView2");
    }

    void browser_made(HRESULT error, ICoreWebView2Environment *made)
    {
        LPWSTR version = nullptr;
        if (!good(error, "WebView2") || !made ||
            !good(made->QueryInterface(IID_ICoreWebView2Environment3, environment.put_void()), "this version of WebView2"))
            return give_up();
        made->get_BrowserVersionString(&version);
        log("page layer: WebView2 %s", take(version).c_str());
        const std::weak_ptr<Parts> weak = weak_from_this();
        const HRESULT result =
            setup.whole_window
                ? environment->CreateCoreWebView2Controller(
                      setup.window, On<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler, HRESULT, ICoreWebView2Controller *>(
                                        IID_ICoreWebView2CreateCoreWebView2ControllerCompletedHandler,
                                        [weak](HRESULT failed, ICoreWebView2Controller *controller_made) {
                                            const auto self = weak.lock();
                                            if (self && !self->stopped)
                                                self->page_made(failed, controller_made);
                                        }))
                : environment->CreateCoreWebView2CompositionController(
                      setup.window,
                      On<ICoreWebView2CreateCoreWebView2CompositionControllerCompletedHandler, HRESULT, ICoreWebView2CompositionController *>(
                          IID_ICoreWebView2CreateCoreWebView2CompositionControllerCompletedHandler,
                          [weak](HRESULT failed, ICoreWebView2CompositionController *composition_made) {
                              const auto self = weak.lock();
                              if (!self || self->stopped)
                                  return;
                              Com<ICoreWebView2Controller> controller_made;
                              self->composition.keep(composition_made);
                              self->composition.as(IID_ICoreWebView2Controller, controller_made);
                              self->page_made(failed, controller_made.get());
                          }));
        if (!good(result, "the page"))
            give_up();
    }

    void page_made(HRESULT error, ICoreWebView2Controller *made)
    {
        if (!good(error, "the page") || !made)
            return give_up();
        controller.keep(made);
        log("page layer: the view is there");
        if ((composition && !good(composition->put_RootVisualTarget(page.get()), "the page on its visual")) ||
            !good(controller->get_CoreWebView2(view.put()), "the page itself"))
            return give_up();
        Com<ICoreWebView2Controller2> colour;
        if (SUCCEEDED(controller.as(IID_ICoreWebView2Controller2, colour)))  // launcher: warna latarnya sendiri, bukan kelipan putih
            good(colour->put_DefaultBackgroundColor(composition ? COREWEBVIEW2_COLOR{0, 0, 0, 0} : COREWEBVIEW2_COLOR{255, 11, 5, 8}),
                 "the page colour");
        place();
        set_rules();
        listen();
        const std::weak_ptr<Parts> weak = weak_from_this();
        good(view->AddScriptToExecuteOnDocumentCreated(
                 (Bridge + wide(setup.script)).c_str(),
                 On<ICoreWebView2AddScriptToExecuteOnDocumentCreatedCompletedHandler, HRESULT, LPCWSTR>(
                             IID_ICoreWebView2AddScriptToExecuteOnDocumentCreatedCompletedHandler,
                             [weak](HRESULT, LPCWSTR) {
                                 const auto self = weak.lock();
                                 if (self && !self->stopped)
                                     self->go(self->setup.first);
                             })),
             "the bridge");
    }

    void place()
    {
        set_sizes();
        if (!controller)
            return;
        Com<ICoreWebView2Controller3> sizes;
        if (SUCCEEDED(controller.as(IID_ICoreWebView2Controller3, sizes)))
        {
            sizes->put_ShouldDetectMonitorScaleChanges(FALSE);
            sizes->put_BoundsMode(COREWEBVIEW2_BOUNDS_MODE_USE_RAW_PIXELS);
            sizes->put_RasterizationScale(setup.scale);
        }
        controller->put_Bounds(RECT{0, 0, setup.width, setup.height});
        controller->put_IsVisible(!hidden);
    }

    void set_rules()  // halaman UI, bukan pelayar: tiada menu klik kanan, pintasan, zum, simpan kata laluan atau SmartScreen
    {
        Com<ICoreWebView2Settings> all;
        if (FAILED(view->get_Settings(all.put())))
            return;
        all->put_AreDefaultContextMenusEnabled(FALSE);
        all->put_AreDevToolsEnabled(FALSE);
        all->put_IsStatusBarEnabled(FALSE);
        all->put_IsZoomControlEnabled(FALSE);
        all->put_IsBuiltInErrorPageEnabled(FALSE);
        Com<ICoreWebView2Settings3> keys;
        if (SUCCEEDED(all.as(IID_ICoreWebView2Settings3, keys)))
            keys->put_AreBrowserAcceleratorKeysEnabled(FALSE);
        Com<ICoreWebView2Settings4> forms;
        if (SUCCEEDED(all.as(IID_ICoreWebView2Settings4, forms)))
        {
            forms->put_IsPasswordAutosaveEnabled(FALSE);
            forms->put_IsGeneralAutofillEnabled(FALSE);
        }
        Com<ICoreWebView2Settings5> pinch;
        if (SUCCEEDED(all.as(IID_ICoreWebView2Settings5, pinch)))
            pinch->put_IsPinchZoomEnabled(FALSE);
        Com<ICoreWebView2Settings6> swipe;
        if (SUCCEEDED(all.as(IID_ICoreWebView2Settings6, swipe)))
            swipe->put_IsSwipeNavigationEnabled(FALSE);
        Com<ICoreWebView2Settings8> reputation;
        if (SUCCEEDED(all.as(IID_ICoreWebView2Settings8, reputation)))
            reputation->put_IsReputationCheckingRequired(FALSE);
        Com<ICoreWebView2Settings9> regions;
        if (setup.whole_window && SUCCEEDED(all.as(IID_ICoreWebView2Settings9, regions)))
            regions->put_IsNonClientRegionSupportEnabled(TRUE);  // CSS app-region: bar atas halaman menyeret tetingkap
        Com<ICoreWebView2Controller4> drops;
        if (SUCCEEDED(controller.as(IID_ICoreWebView2Controller4, drops)))
            drops->put_AllowExternalDrop(FALSE);
        Com<ICoreWebView2_3> files;
        if (good(view.as(IID_ICoreWebView2_3, files), "the page folder"))
            good(files->SetVirtualHostNameToFolderMapping(Host, folder_path(setup.pages).c_str(), COREWEBVIEW2_HOST_RESOURCE_ACCESS_KIND_ALLOW),
                 "the page folder");
    }

    void listen()
    {
        EventRegistrationToken token;
        const std::weak_ptr<Parts> weak = weak_from_this();
        const auto with = [weak](auto call) {
            return [weak, call](auto *, auto *args) {
                const auto self = weak.lock();
                if (self && !self->stopped)
                    call(*self, args);
            };
        };
        view->add_WebMessageReceived(On<ICoreWebView2WebMessageReceivedEventHandler, ICoreWebView2 *, ICoreWebView2WebMessageReceivedEventArgs *>(
                                         IID_ICoreWebView2WebMessageReceivedEventHandler,
                                         with([](Parts &self, ICoreWebView2WebMessageReceivedEventArgs *args) {
                                             LPWSTR text = nullptr;
                                             if (SUCCEEDED(args->TryGetWebMessageAsString(&text)))
                                                 self.message(take(text));
                                         })),
                                     &token);
        view->add_NavigationCompleted(On<ICoreWebView2NavigationCompletedEventHandler, ICoreWebView2 *, ICoreWebView2NavigationCompletedEventArgs *>(
                                          IID_ICoreWebView2NavigationCompletedEventHandler,
                                          with([](Parts &self, ICoreWebView2NavigationCompletedEventArgs *args) {
                                              BOOL good = FALSE;
                                              COREWEBVIEW2_WEB_ERROR_STATUS why = COREWEBVIEW2_WEB_ERROR_STATUS_UNKNOWN;
                                              args->get_IsSuccess(&good);
                                              args->get_WebErrorStatus(&why);
                                              self.arrived(good != FALSE, (int)why);
                                          })),
                                      &token);
        // fail kita sahaja; pautan luar dibuka dalam pelayar oleh yang memakai lapisan ni
        view->add_NavigationStarting(On<ICoreWebView2NavigationStartingEventHandler, ICoreWebView2 *, ICoreWebView2NavigationStartingEventArgs *>(
                                         IID_ICoreWebView2NavigationStartingEventHandler,
                                         with([](Parts &self, ICoreWebView2NavigationStartingEventArgs *args) {
                                             LPWSTR address = nullptr;
                                             if (FAILED(args->get_Uri(&address)) || take(address).rfind(HostUrl, 0) == 0)
                                                 return;
                                             self.log("page layer: the page tried to leave, refused");
                                             args->put_Cancel(TRUE);
                                         })),
                                     &token);
        view->add_NewWindowRequested(On<ICoreWebView2NewWindowRequestedEventHandler, ICoreWebView2 *, ICoreWebView2NewWindowRequestedEventArgs *>(
                                         IID_ICoreWebView2NewWindowRequestedEventHandler,
                                         with([](Parts &, ICoreWebView2NewWindowRequestedEventArgs *args) { args->put_Handled(TRUE); })),
                                     &token);
        view->add_ProcessFailed(On<ICoreWebView2ProcessFailedEventHandler, ICoreWebView2 *, ICoreWebView2ProcessFailedEventArgs *>(
                                    IID_ICoreWebView2ProcessFailedEventHandler,
                                    with([](Parts &self, ICoreWebView2ProcessFailedEventArgs *args) {
                                        COREWEBVIEW2_PROCESS_FAILED_KIND kind = COREWEBVIEW2_PROCESS_FAILED_KIND_UNKNOWN_PROCESS_EXITED;
                                        args->get_ProcessFailedKind(&kind);
                                        self.process_ended(kind);
                                    })),
                                &token);
        if (composition)
            composition->add_CursorChanged(On<ICoreWebView2CursorChangedEventHandler, ICoreWebView2CompositionController *, IUnknown *>(
                                               IID_ICoreWebView2CursorChangedEventHandler, with([](Parts &self, IUnknown *) { self.show_cursor(); })),
                                           &token);
        const auto focus = [&](bool now) {
            return On<ICoreWebView2FocusChangedEventHandler, ICoreWebView2Controller *, IUnknown *>(
                IID_ICoreWebView2FocusChangedEventHandler, with([now](Parts &self, IUnknown *) {
                    self.focused = now;
                    if (now && self.wants_keyboard)
                        self.keyboard_is_at(true);
                    else if (now && self.composition)
                        SetFocus(self.setup.window);
                }));
        };
        controller->add_GotFocus(focus(true), &token);
        controller->add_LostFocus(focus(false), &token);
        // papan kekunci pada halaman: ALT+F4 sampai ke tetingkap Edge, bukan tetingkap game
        controller->add_AcceleratorKeyPressed(
            On<ICoreWebView2AcceleratorKeyPressedEventHandler, ICoreWebView2Controller *, ICoreWebView2AcceleratorKeyPressedEventArgs *>(
                IID_ICoreWebView2AcceleratorKeyPressedEventHandler,
                with([](Parts &self, ICoreWebView2AcceleratorKeyPressedEventArgs *args) {
                    COREWEBVIEW2_KEY_EVENT_KIND kind = COREWEBVIEW2_KEY_EVENT_KIND_KEY_UP;
                    UINT key = 0;
                    args->get_KeyEventKind(&kind);
                    args->get_VirtualKey(&key);
                    if (kind != COREWEBVIEW2_KEY_EVENT_KIND_SYSTEM_KEY_DOWN || key != VK_F4)
                        return;
                    args->put_Handled(TRUE);
                    PostMessageW(self.setup.window, WM_SYSCOMMAND, SC_CLOSE, 0);
                })),
            &token);
    }

    void go(const std::string &where)
    {
        forget_page();
        setup.first = where;
        if (view)
            good(view->Navigate(wide(HostUrl + where).c_str()), "opening the page file");
    }

    void forget_page()
    {
        loaded = modal = wants_keyboard = false;
        hot.clear();
        if (setup.pointer)
            setup.pointer(0);
    }

    void arrived(bool good_page, int why)
    {
        if (!good_page)
        {
            log("page layer: %s could not be opened, error %d", setup.first.c_str(), why);
            return give_up();
        }
        loaded = shown = true;
        restarts = 0;
        log("page layer: %s is open, %u scripts were waiting", setup.first.c_str(), (unsigned)waiting.size());
        std::vector<std::string> now;
        now.swap(waiting);
        for (const std::string &js : now)
            run(js);
        if (setup.ready)
            setup.ready(true);
    }

    void run(const std::string &js)
    {
        if (!loaded || !view)
        {
            if (waiting.size() < 256)
                waiting.push_back(js);
            return;
        }
        // Event yang hilang tak nampak dari mana-mana pun: butang yang tak keluar hanya dapat diterangkan oleh baris ni
        const auto result = [weak = weak_from_this(), what = js.substr(0, 48)](HRESULT code, LPCWSTR) {
            const auto self = weak.lock();
            if (self && FAILED(code) && self->lost++ < 20)
                self->log("page layer: the page did not take %s, 0x%08lX", what.c_str(), (unsigned long)code);
        };
        const HRESULT sent = view->ExecuteScript(
            wide(js).c_str(), On<ICoreWebView2ExecuteScriptCompletedHandler, HRESULT, LPCWSTR>(IID_ICoreWebView2ExecuteScriptCompletedHandler, result));
        if (FAILED(sent))
            result(sent, nullptr);
    }

    void message(const std::string &text)
    {
        const size_t line = text.find('\n');
        if (line != 1)
            return;
        const std::string body = text.substr(2);
        switch (text[0])
        {
        case 's':
        {
            const size_t end = body.find('\n');
            if (end != std::string::npos && setup.receive)
                setup.receive(body.substr(0, end), body.substr(end + 1));
            break;
        }
        case 'm':
            modal = body == "1";
            give_keyboard(modal);
            if (setup.modal)
                setup.modal(modal);
            break;
        case 'h':
            read_areas(body);
            break;
        case 'k':
            give_keyboard(modal || body != "0");
            break;
        case 'p':
            if (setup.pointer)
                setup.pointer(atoi(body.c_str()));
            break;
        case 'e':
            log("page error: %.500s", body.c_str());
            break;
        }
    }

    void read_areas(const std::string &json)  // [[x, y, w, h], ...]
    {
        hot.clear();
        float value[4];
        int n = 0;
        for (const char *c = json.c_str(); *c;)
        {
            if (strchr("0123456789.-", *c))
            {
                char *end;
                value[n++] = strtof(c, &end);
                c = end > c ? end : c + 1;
                if (n == 4)
                {
                    hot.push_back(Area{value[0], value[1], value[2], value[3]});
                    n = 0;
                }
            }
            else
                ++c;
        }
    }

    void keyboard_is_at(bool page)
    {
        if (setup.keyboard)
            setup.keyboard(page);
    }

    void give_keyboard(bool to_page)
    {
        const bool had = wants_keyboard;
        wants_keyboard = to_page;
        if (to_page && controller)
        {
            good(controller->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC), "the keyboard for the page");
            if (focused)  // selain tu GotFocus yang memberitahu
                keyboard_is_at(true);
        }
        else if (!to_page)
        {
            SetFocus(setup.window);
            if (had)
                keyboard_is_at(false);
        }
    }

    void show_cursor()
    {
        UINT32 id = 0;
        HCURSOR cursor = nullptr;
        if (setup.cursor && SUCCEEDED(composition->get_SystemCursorId(&id)))
            setup.cursor(id);
        else if (SUCCEEDED(composition->get_Cursor(&cursor)) && cursor)
            SetCursor(cursor);
    }

    // Proses Edge mati (memori penuh, pemacu grafik): halaman dibuka semula. mcui hantar "ready" dan SA-MP hantar keadaannya semula
    void process_ended(COREWEBVIEW2_PROCESS_FAILED_KIND kind)
    {
        log("page layer: an Edge process ended (%d)", (int)kind);
        if (kind != COREWEBVIEW2_PROCESS_FAILED_KIND_BROWSER_PROCESS_EXITED && kind != COREWEBVIEW2_PROCESS_FAILED_KIND_RENDER_PROCESS_EXITED)
            return;  // proses GPU, bunyi: Edge mulakan semula sendiri
        forget_page();
        if (setup.modal)
            setup.modal(false);
        if (++restarts > 5)
        {
            log("page layer: it keeps ending, giving up");
            return give_up();
        }
        // bukan dari dalam panggilan balik ni
        Again *again = new Again{weak_from_this(), kind == COREWEBVIEW2_PROCESS_FAILED_KIND_BROWSER_PROCESS_EXITED};
        SetTimer(message_window(), reinterpret_cast<UINT_PTR>(again), 500, open_again);
    }

    struct Again
    {
        std::weak_ptr<Parts> parts;
        bool all;
    };

    static HWND message_window()
    {
        static const HWND window = CreateWindowExW(0, L"Message", nullptr, 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr);
        return window;
    }

    static void CALLBACK open_again(HWND window, UINT, UINT_PTR id, DWORD)
    {
        KillTimer(window, id);
        const std::unique_ptr<Again> again(reinterpret_cast<Again *>(id));
        const auto self = again->parts.lock();
        if (!self || self->stopped)
            return;
        if (!again->all && self->view)
            return self->go(self->setup.first);
        self->close_browser();
        if (!self->make_browser())
            self->give_up();
    }

    void close_browser()
    {
        if (controller)
            controller->Close();
        view.reset();
        controller.reset();
        composition.reset();
        environment.reset();
        focused = false;
    }
};

WebLayer::WebLayer() : p_(std::make_shared<Parts>())
{
}

WebLayer::~WebLayer()
{
    stop();
}

std::string WebLayer::runtime_version()
{
    typedef HRESULT(STDAPICALLTYPE * Version)(PCWSTR, LPWSTR *);
    const auto version = loader_function<Version>("GetAvailableCoreWebView2BrowserVersionString");
    LPWSTR text = nullptr;
    return version && SUCCEEDED(version(nullptr, &text)) ? take(text) : std::string();
}

bool WebLayer::start(const Setup &setup)
{
    p_->setup = setup;
    if ((!setup.whole_window && !p_->make_visuals()) || !p_->make_browser())
        return false;
    p_->show_on_top();
    return true;
}

void WebLayer::stop()
{
    if (p_->stopped)
        return;
    p_->stopped = true;
    p_->close_browser();
    if (p_->target)
        p_->target->put_Root(nullptr);
}

void WebLayer::resize(int width, int height, double scale)
{
    const bool other = width != p_->setup.width || height != p_->setup.height;
    p_->setup.width = width;
    p_->setup.height = height;
    p_->setup.scale = scale;
    p_->place();
    if (other && p_->root)
        p_->make_item();
}

void WebLayer::open(const std::string &page)
{
    p_->go(page);
}

void WebLayer::script(const std::string &javascript)
{
    p_->run(javascript);
}

void WebLayer::send(const char *event, const char *json)
{
    p_->run("window.MC&&MC.recv(" + quoted(event) + "," + (json && *json ? json : "null") + ")");
}

void WebLayer::ask(const std::string &javascript, std::function<void(bool yes)> answer)
{
    if (p_->loaded && p_->view &&
        SUCCEEDED(p_->view->ExecuteScript(wide(javascript).c_str(),
                                          On<ICoreWebView2ExecuteScriptCompletedHandler, HRESULT, LPCWSTR>(
                                              IID_ICoreWebView2ExecuteScriptCompletedHandler,
                                              [answer](HRESULT, LPCWSTR json) { answer(json && !wcscmp(json, L"true")); }))))
        return;
    answer(false);
}

void WebLayer::visible(bool on)
{
    p_->hidden = !on;
    if (p_->root)
        p_->root->put_IsVisible(on);
    if (p_->controller)
        p_->controller->put_IsVisible(on);
}

void WebLayer::on_top(bool on)
{
    p_->top = on;
    p_->show_on_top();
}

bool WebLayer::takes(int x, int y) const
{
    if (!p_->loaded || p_->hidden || p_->setup.width <= 0 || p_->setup.height <= 0)
        return false;
    if (p_->modal)
        return true;
    const float fx = (float)x / (float)p_->setup.width, fy = (float)y / (float)p_->setup.height;
    for (const Area &a : p_->hot)
        if (fx >= a.x && fx < a.x + a.w && fy >= a.y && fy < a.y + a.h)
            return true;
    return false;
}

void WebLayer::mouse(UINT message, unsigned keys, unsigned data, int x, int y)
{
    if (p_->composition)
        p_->composition->SendMouseInput((COREWEBVIEW2_MOUSE_EVENT_KIND)message, (COREWEBVIEW2_MOUSE_EVENT_VIRTUAL_KEYS)keys, data, POINT{x, y});
}

void WebLayer::keyboard(bool page)
{
    p_->give_keyboard(page);
}

bool WebLayer::has_keyboard() const
{
    return p_->focused;
}

IInspectable *WebLayer::capture_item() const
{
    return p_->shown && !p_->items.empty() ? p_->items.back()->get() : nullptr;
}
}  // namespace mcpc
