// C++17, platform/pc/cpp/mc_pc_picture.cpp, Windows (PC). Gambar skrin F8, macam SA-MP PC: SAMP/screens/sa-mp-000.png sampai 999, nombor kosong
// yang pertama. Gambar = apa yang game lukis, jadi UI (chat, dialog) nampak bila halaman berada dalam gambar game (mc_pc_ui.cpp).
#include "mc_pc.h"
#include "mc_samp.h"
#include "mc_system.h"

#include <windows.h>

#include <wincodec.h>

#include <GLES2/gl2.h>

#include <atomic>
#include <cstdio>
#include <memory>
#include <string>
#include <thread>
#include <vector>

namespace
{
std::atomic<bool> Asked{false}, Busy{false};

struct Release
{
    void operator()(IUnknown *p) const
    {
        p->Release();
    }
};
template <typename T> using Com = std::unique_ptr<T, Release>;

template <typename T, typename Make> Com<T> made(Make make)
{
    T *p = nullptr;
    return Com<T>(SUCCEEDED(make(&p)) ? p : nullptr);
}

std::wstring wide(const char *text)
{
    std::wstring out((size_t)MultiByteToWideChar(CP_UTF8, 0, text, -1, nullptr, 0), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text, -1, &out[0], (int)out.size());
    return out;
}

bool free_name(char *name, size_t name_size, char *path, size_t path_size)
{
    for (int n = 0; n < 1000; ++n)
    {
        snprintf(name, name_size, "SAMP/screens/sa-mp-%03d.png", n);
        if (!mc_samp_platform_data_path(name, path, path_size))
            return false;
        if (GetFileAttributesW(wide(path).c_str()) == INVALID_FILE_ATTRIBUTES)
            return true;
    }
    return true;  // penuh: 999 ditulis semula
}

// rgba: baris bawah dahulu (OpenGL)
bool write_png(const char *path, const unsigned char *rgba, UINT width, UINT height)
{
    std::vector<unsigned char> row(width * 3);
    const auto factory = made<IWICImagingFactory>(
        [](auto p) { return CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_IWICImagingFactory, (void **)p); });
    if (!factory)
        return false;
    const auto stream = made<IWICStream>([&](auto p) { return factory->CreateStream(p); });
    const auto encoder = made<IWICBitmapEncoder>([&](auto p) { return factory->CreateEncoder(GUID_ContainerFormatPng, nullptr, p); });
    if (!stream || !encoder || FAILED(stream->InitializeFromFilename(wide(path).c_str(), GENERIC_WRITE)) ||
        FAILED(encoder->Initialize(stream.get(), WICBitmapEncoderNoCache)))
        return false;
    const auto frame = made<IWICBitmapFrameEncode>([&](auto p) { return encoder->CreateNewFrame(p, nullptr); });
    WICPixelFormatGUID format = GUID_WICPixelFormat24bppBGR;
    if (!frame || FAILED(frame->Initialize(nullptr)) || FAILED(frame->SetSize(width, height)) || FAILED(frame->SetPixelFormat(&format)) ||
        format != GUID_WICPixelFormat24bppBGR)
        return false;
    for (UINT y = height; y-- > 0;)
    {
        const unsigned char *from = rgba + (size_t)y * width * 4;
        for (UINT x = 0; x < width; ++x, from += 4)
        {
            row[x * 3] = from[2];
            row[x * 3 + 1] = from[1];
            row[x * 3 + 2] = from[0];
        }
        if (FAILED(frame->WritePixels(1, (UINT)row.size(), (UINT)row.size(), row.data())))
            return false;
    }
    return SUCCEEDED(frame->Commit()) && SUCCEEDED(encoder->Commit());
}

void save(std::vector<unsigned char> rgba, int width, int height)
{
    char name[64] = "", path[1024];
    const bool com = SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED));
    const bool good = com && free_name(name, sizeof(name), path, sizeof(path)) && write_png(path, rgba.data(), (UINT)width, (UINT)height);
    if (com)
        CoUninitialize();
    mc_log("F8: %dx%d picture %s %s", width, height, name, good ? "saved" : "could NOT be saved");
    mc_samp_note(good ? "Screenshot saved" : "Screenshot could not be saved", name);
    Busy = false;
}
}  // namespace

void mc_pc_picture_ask(void)
{
    Asked = true;
}

void mc_pc_picture_frame(int width, int height)
{
    if (!Asked.exchange(false) || Busy.exchange(true))
        return;
    std::vector<unsigned char> rgba((size_t)width * (size_t)height * 4);
    GLint bound = 0;  // game mungkin sudah memilih gambar dalamannya untuk frame seterusnya
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &bound);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
    glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)bound);
    std::thread(save, std::move(rgba), width, height).detach();
}
