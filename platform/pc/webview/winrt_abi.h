// C++17, platform/pc/webview/winrt_abi.h, Windows 10 1903 ke atas (PC).
// Antara muka Windows Runtime yang belum ada dalam header llvm-mingw 20240619. IID dan susunan fungsi disalin dari sumber Microsoft:
// microsoft/windows-rs commit aaee081bb898 (crates/libs/windows/src/Windows: Graphics/Capture, Win32/System/WinRT/Composition, .../Direct3D11).
#pragma once

#include <windows.h>

#include <inspectable.h>

namespace mcpc
{
struct PictureSize  // Windows.Graphics.SizeInt32
{
    INT32 width, height;
};

const INT32 PixelFormatBGRA8 = 87;  // DirectXPixelFormat_B8G8R8A8UIntNormalized = DXGI_FORMAT_B8G8R8A8_UNORM

const IID IID_CompositorDesktopInterop = {0x29e691fa, 0x4567, 0x4dca, {0xb3, 0x19, 0xd0, 0xf2, 0x07, 0xeb, 0x68, 0x07}};
struct CompositorDesktopInterop : IUnknown
{
    virtual HRESULT STDMETHODCALLTYPE CreateDesktopWindowTarget(HWND window, BOOL topmost, IInspectable **target) = 0;
    virtual HRESULT STDMETHODCALLTYPE EnsureOnThread(DWORD thread) = 0;
};

const IID IID_CaptureItemStatics = {0xa87ebea5, 0x457c, 0x5788, {0xab, 0x47, 0x0c, 0xf1, 0xd3, 0x63, 0x7e, 0x74}};
struct CaptureItemStatics : IInspectable
{
    virtual HRESULT STDMETHODCALLTYPE CreateFromVisual(IInspectable *visual, IInspectable **item) = 0;
};

const IID IID_CaptureItem = {0x79c3f95b, 0x31f7, 0x4ec2, {0xa4, 0x64, 0x63, 0x2e, 0xf5, 0xd3, 0x07, 0x60}};
struct CaptureItem : IInspectable
{
    virtual HRESULT STDMETHODCALLTYPE get_DisplayName(HSTRING *name) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Size(PictureSize *size) = 0;  // saiz masa item dibuat; tak ikut visual yang bertukar saiz
    virtual HRESULT STDMETHODCALLTYPE add_Closed(IUnknown *handler, INT64 *token) = 0;
    virtual HRESULT STDMETHODCALLTYPE remove_Closed(INT64 token) = 0;
};

const IID IID_CaptureFrame = {0xfa50c623, 0x38da, 0x4b32, {0xac, 0xf3, 0xfa, 0x97, 0x34, 0xad, 0x80, 0x0e}};
struct CaptureFrame : IInspectable
{
    virtual HRESULT STDMETHODCALLTYPE get_Surface(IInspectable **surface) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_SystemRelativeTime(INT64 *time) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_ContentSize(PictureSize *size) = 0;
};

const IID IID_CaptureFramePool = {0x24eb6d22, 0x1975, 0x422e, {0x82, 0xe7, 0x78, 0x0d, 0xbd, 0x8d, 0xdf, 0x24}};
struct CaptureFramePool : IInspectable
{
    virtual HRESULT STDMETHODCALLTYPE Recreate(IInspectable *device, INT32 format, INT32 buffers, PictureSize size) = 0;
    virtual HRESULT STDMETHODCALLTYPE TryGetNextFrame(CaptureFrame **frame) = 0;
    virtual HRESULT STDMETHODCALLTYPE add_FrameArrived(IUnknown *handler, INT64 *token) = 0;
    virtual HRESULT STDMETHODCALLTYPE remove_FrameArrived(INT64 token) = 0;
    virtual HRESULT STDMETHODCALLTYPE CreateCaptureSession(IInspectable *item, IInspectable **session) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_DispatcherQueue(IInspectable **queue) = 0;
};

const IID IID_CaptureFramePoolStatics2 = {0x589b103f, 0x6bbc, 0x5df5, {0xa9, 0x91, 0x02, 0xe2, 0x8b, 0x3b, 0x66, 0xd5}};
struct CaptureFramePoolStatics2 : IInspectable
{
    virtual HRESULT STDMETHODCALLTYPE CreateFreeThreaded(IInspectable *device, INT32 format, INT32 buffers, PictureSize size,
                                                         CaptureFramePool **pool) = 0;
};

const IID IID_CaptureSession = {0x814e42a9, 0xf70f, 0x4ad7, {0x93, 0x9b, 0xfd, 0xdc, 0xc6, 0xeb, 0x88, 0x0d}};
struct CaptureSession : IInspectable
{
    virtual HRESULT STDMETHODCALLTYPE StartCapture() = 0;
};

const IID IID_CaptureSession2 = {0x2c39ae40, 0x7d2e, 0x5044, {0x80, 0x4e, 0x8b, 0x67, 0x99, 0xd4, 0xcf, 0x9e}};
struct CaptureSession2 : IInspectable  // Windows 10 2004
{
    virtual HRESULT STDMETHODCALLTYPE get_IsCursorCaptureEnabled(boolean *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE put_IsCursorCaptureEnabled(boolean value) = 0;
};

const IID IID_Direct3DDxgiInterfaceAccess = {0xa9b3d012, 0x3df2, 0x4ee3, {0xb8, 0xd1, 0x86, 0x95, 0xf4, 0x57, 0xd3, 0xc1}};
struct Direct3DDxgiInterfaceAccess : IUnknown
{
    virtual HRESULT STDMETHODCALLTYPE GetInterface(REFIID iid, void **object) = 0;
};

// Penunjuk COM yang melepaskan dirinya sendiri
template <class T>
class Com
{
public:
    Com() = default;
    Com(const Com &) = delete;
    Com &operator=(const Com &) = delete;
    ~Com() { reset(); }

    void reset()
    {
        T *old = object_;
        object_ = nullptr;
        if (old)
            old->Release();
    }
    void keep(T *object)  // rujukan baru kepada objek orang lain
    {
        if (object)
            object->AddRef();
        reset();
        object_ = object;
    }
    void swap(Com &other)
    {
        T *mine = object_;
        object_ = other.object_;
        other.object_ = mine;
    }
    T *get() const { return object_; }
    T *operator->() const { return object_; }
    explicit operator bool() const { return object_ != nullptr; }
    T **put()  // untuk parameter keluar
    {
        reset();
        return &object_;
    }
    void **put_void() { return reinterpret_cast<void **>(put()); }
    template <class U>
    HRESULT as(REFIID iid, Com<U> &other) const
    {
        return object_ ? object_->QueryInterface(iid, other.put_void()) : E_POINTER;
    }

private:
    T *object_ = nullptr;
};
}  // namespace mcpc
