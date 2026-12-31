// C++17, tools/pc/setup_proof/setup_proof.cpp, Windows atau Wine: rupa pemasang (platform/pc/setup/setup_page.cpp) dilukis ke fail PNG pada setiap
// skala Windows, tanpa tetingkap. Dibandingkan dengan reka bentuk yang dipilih oleh tools/pc/setup_look.py.
//   setup_proof.exe <folder yang dah ada>
#include "setup_page.h"

#include <wincodec.h>
#include <wrl/client.h>

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <string>

using Microsoft::WRL::ComPtr;

extern "C" void mc_log(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    putchar('\n');
}

namespace
{
bool save(IWICImagingFactory *pictures, IWICBitmap *picture, const std::wstring &file, UINT w, UINT h)
{
    ComPtr<IWICStream> stream;
    ComPtr<IWICBitmapEncoder> encoder;
    ComPtr<IWICBitmapFrameEncode> frame;
    WICPixelFormatGUID format = GUID_WICPixelFormat32bppBGRA;
    return SUCCEEDED(pictures->CreateStream(&stream)) && SUCCEEDED(stream->InitializeFromFilename(file.c_str(), GENERIC_WRITE)) &&
           SUCCEEDED(pictures->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder)) &&
           SUCCEEDED(encoder->Initialize(stream.Get(), WICBitmapEncoderNoCache)) && SUCCEEDED(encoder->CreateNewFrame(&frame, nullptr)) &&
           SUCCEEDED(frame->Initialize(nullptr)) && SUCCEEDED(frame->SetSize(w, h)) && SUCCEEDED(frame->SetPixelFormat(&format)) &&
           SUCCEEDED(frame->WriteSource(picture, nullptr)) && SUCCEEDED(frame->Commit()) && SUCCEEDED(encoder->Commit());
}
}  // namespace

int wmain(int argc, wchar_t **argv)
{
    using namespace setup;
    if (argc != 2)
        return 2;
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    ComPtr<IWICImagingFactory> pictures;
    Page page;
    if (!page.open() || FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&pictures))))
        return 1;

    View start;
    start.folder = L"C:\\Users\\Haikal\\AppData\\Local\\Programs\\MALAYCITY";
    start.size = L"45 MB now, 2 GB of game files later";
    View installing;
    installing.step = Step::Installing;
    installing.doing = L"malaycity.exe";
    installing.part = .64;
    View ready;
    ready.step = Step::Ready;
    ready.ready = L"MALAYCITY is on your desktop.";
    View other = start;  // tanpa shortcut, tetikus atas Change, papan kekunci di INSTALL, laluan terlalu panjang
    other.shortcut = false;
    other.under = Control::Change;
    other.focus = Control::Main;
    other.folder = L"D:\\Permainan yang saya suka\\Koleksi GTA San Andreas\\Pelayan Malaysia\\Versi baru\\MALAYCITY";
    View pressed = start;
    pressed.under = pressed.pressed = Control::Main;
    pressed.focus = Control::Shortcut;
    pressed.folder = L"C:\\Users\\\x4f60\x597d\\AppData\\Local\\Programs\\MALAYCITY";
    View empty = installing;
    empty.part = 0;
    empty.under = Control::Close;
    View full = installing;
    full.part = 1;
    full.doing = L"Microsoft WebView2";
    const struct
    {
        const wchar_t *name;
        const View &view;
    } all[] = {{L"start", start}, {L"installing", installing}, {L"ready", ready}, {L"other", other}, {L"pressed", pressed}, {L"empty", empty}, {L"full", full}};

    int made = 0;
    for (const float scale : {1.0f, 1.25f, 1.5f, 1.75f, 2.0f, 2.5f, 3.0f, .8f})
    {
        const UINT w = (UINT)std::lround(PageWidth * scale), h = (UINT)std::lround(PageHeight * scale);
        for (const auto &one : all)
        {
            ComPtr<IWICBitmap> picture;
            ComPtr<ID2D1RenderTarget> target;
            const auto kind = D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_SOFTWARE, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96, 96);
            HRESULT r = pictures->CreateBitmap(w, h, GUID_WICPixelFormat32bppPBGRA, WICBitmapCacheOnLoad, &picture);
            if (SUCCEEDED(r))
                r = page.factory()->CreateWicBitmapRenderTarget(picture.Get(), kind, &target);
            if (SUCCEEDED(r))
            {
                page.forget();
                target->BeginDraw();
                page.draw(target.Get(), scale, one.view);
                r = target->EndDraw();
            }
            wchar_t file[600];
            swprintf(file, 600, L"%ls\\%ls_%d.png", argv[1], one.name, (int)std::lround(scale * 100));
            if (FAILED(r) || !save(pictures.Get(), picture.Get(), file, w, h))
            {
                printf("FAIL %ls at %.2f: error %#lx\n", one.name, scale, r);
                return 1;
            }
            ++made;
        }
    }
    printf("%d pictures\n", made);
    return 0;
}
