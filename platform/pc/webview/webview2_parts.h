// C++17, platform/pc/webview/webview2_parts.h, Windows 10 1903 ke atas (PC).
// Yang dikongsi oleh lapisan mcui (web_layer.cpp) dan halaman dari server (web_pages.cpp): teks, panggilan balik WebView2, tetapan halaman.
#pragma once

#include "winrt_abi.h"

#include <WebView2.h>

#include <cwchar>
#include <functional>
#include <string>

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
namespace wuc = ABI::Windows::UI::Composition;

// Pelayar dan pokok visual lapisan mcui (WebLayer::host): halaman lain dibuat dengan pelayar yang sama dan digantung pada pokok yang sama
struct WebHost
{
    int browser = 0;  // bertambah setiap kali pelayar dibuka semula: halaman yang dibuat dengan yang lama sudah mati
    ICoreWebView2Environment3 *environment = nullptr;
    wuc::ICompositor *compositor = nullptr;
    wuc::IVisualCollection *pages = nullptr;
    wuc::IVisual *interface_page = nullptr;  // mcui
};

inline std::wstring wide(const std::string &text)
{
    const int n = MultiByteToWideChar(CP_UTF8, 0, text.data(), (int)text.size(), nullptr, 0);
    std::wstring out((size_t)n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), (int)text.size(), &out[0], n);
    return out;
}

inline std::string narrow(const wchar_t *text)
{
    if (!text)
        return {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
    std::string out((size_t)(n > 0 ? n : 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text, -1, &out[0], n, nullptr, nullptr);
    out.pop_back();
    return out;
}

inline std::string take(LPWSTR text)  // teks yang WebView2 suruh kita lepaskan
{
    std::string out = narrow(text);
    CoTaskMemFree(text);
    return out;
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

// Halaman dalam game, bukan pelayar: tiada menu klik kanan, pintasan, zum, simpan kata laluan atau SmartScreen
inline void page_rules(ICoreWebView2 *view, ICoreWebView2Controller *controller)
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
    Com<ICoreWebView2Controller4> drops;
    if (SUCCEEDED(controller->QueryInterface(IID_ICoreWebView2Controller4, drops.put_void())))
        drops->put_AllowExternalDrop(FALSE);
}
}  // namespace mcpc
