// C++17, platform/pc/webview/web_picture.cpp, Windows 10 1903 ke atas (PC). Lihat web_picture.h.
#include "web_picture.h"

#include "winrt_abi.h"

#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES2/gl2.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <roapi.h>
#include <windows.graphics.directx.direct3d11.h>
#include <winstring.h>

#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <vector>

#ifndef EGL_D3D_TEXTURE_2D_SHARE_HANDLE_ANGLE
#define EGL_D3D_TEXTURE_2D_SHARE_HANDLE_ANGLE 0x3200
#endif
#ifndef EGL_D3D11_DEVICE_ANGLE
#define EGL_D3D11_DEVICE_ANGLE 0x33A1
#endif
#ifndef EGL_DEVICE_EXT
#define EGL_DEVICE_EXT 0x322C
#endif

extern "C" HRESULT WINAPI CreateDirect3D11DeviceFromDXGIDevice(IDXGIDevice *device, IInspectable **made);

namespace mcpc
{
namespace
{
const int Buffers = 2;  // gambar yang Windows simpan untuk kita
const int Slots = 3;    // satu sedang dilukis, satu sudah siap, satu sedang disalin

double now_ms()
{
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

struct Slot
{
    Com<ID3D11Texture2D> texture;
    Com<ID3D11Query> done;
    EGLSurface surface = EGL_NO_SURFACE;
    GLuint name = 0;
};

// Keadaan GL yang lukisan ni ubah. Renderer game ingat keadaannya sendiri dan tak bertanya semula kepada GL
class KeepState
{
public:
    KeepState()
    {
        glGetIntegerv(GL_CURRENT_PROGRAM, &program_);
        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &framebuffer_);
        glGetIntegerv(GL_VIEWPORT, viewport_);
        glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &buffer_);
        glGetIntegerv(GL_ACTIVE_TEXTURE, &active_);
        glActiveTexture(GL_TEXTURE0);
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &texture_);
        glGetIntegerv(GL_BLEND_SRC_RGB, &blend_[0]);
        glGetIntegerv(GL_BLEND_DST_RGB, &blend_[1]);
        glGetIntegerv(GL_BLEND_SRC_ALPHA, &blend_[2]);
        glGetIntegerv(GL_BLEND_DST_ALPHA, &blend_[3]);
        glGetIntegerv(GL_BLEND_EQUATION_RGB, &equation_[0]);
        glGetIntegerv(GL_BLEND_EQUATION_ALPHA, &equation_[1]);
        glGetBooleanv(GL_COLOR_WRITEMASK, mask_);
        for (int i = 0; i < Switches; ++i)
            on_[i] = glIsEnabled(Switch[i]);
        glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_ENABLED, &attrib_[0]);
        glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_SIZE, &attrib_[1]);
        glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_TYPE, &attrib_[2]);
        glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_NORMALIZED, &attrib_[3]);
        glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_STRIDE, &attrib_[4]);
        glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING, &attrib_[5]);
        glGetVertexAttribPointerv(0, GL_VERTEX_ATTRIB_ARRAY_POINTER, &pointer_);
    }

    ~KeepState()
    {
        glBindBuffer(GL_ARRAY_BUFFER, (GLuint)attrib_[5]);
        glVertexAttribPointer(0, attrib_[1], (GLenum)attrib_[2], (GLboolean)attrib_[3], attrib_[4], pointer_);
        if (attrib_[0])
            glEnableVertexAttribArray(0);
        else
            glDisableVertexAttribArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, (GLuint)buffer_);
        for (int i = 0; i < Switches; ++i)
            if (on_[i])
                glEnable(Switch[i]);
            else
                glDisable(Switch[i]);
        glColorMask(mask_[0], mask_[1], mask_[2], mask_[3]);
        glBlendEquationSeparate((GLenum)equation_[0], (GLenum)equation_[1]);
        glBlendFuncSeparate((GLenum)blend_[0], (GLenum)blend_[1], (GLenum)blend_[2], (GLenum)blend_[3]);
        glBindTexture(GL_TEXTURE_2D, (GLuint)texture_);
        glActiveTexture((GLenum)active_);
        glViewport(viewport_[0], viewport_[1], viewport_[2], viewport_[3]);
        glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)framebuffer_);
        glUseProgram((GLuint)program_);
    }
    KeepState(const KeepState &) = delete;
    KeepState &operator=(const KeepState &) = delete;

private:
    static const int Switches = 5;
    static constexpr GLenum Switch[Switches] = {GL_BLEND, GL_DEPTH_TEST, GL_STENCIL_TEST, GL_SCISSOR_TEST, GL_CULL_FACE};
    GLint program_, framebuffer_, viewport_[4], buffer_, active_, texture_, blend_[4], equation_[2], attrib_[6];
    GLboolean mask_[4], on_[Switches];
    void *pointer_;
};

GLuint compile(GLenum kind, const char *text)
{
    const GLuint shader = glCreateShader(kind);
    glShaderSource(shader, 1, &text, nullptr);
    glCompileShader(shader);
    return shader;
}
}  // namespace

struct WebPicture::Parts
{
    std::function<void(const char *)> say;
    IInspectable *item = nullptr;  // milik WebLayer
    bool broken = false;
    PictureSize size = {0, 0};
    int latest = -1, copying = -1;  // slot yang sedia dilukis, slot yang GPU sedang isi
    Numbers sums = {0, 0, 0, 0};

    EGLDisplay display = EGL_NO_DISPLAY;
    Com<ID3D11Device> device;
    Com<ID3D11DeviceContext> context;
    Com<IInspectable> capture_device;
    Com<CaptureFramePool> pool;
    Com<IInspectable> session;
    Slot slots[Slots];
    GLuint program = 0, corners = 0;

    void log(const char *format, ...) const __attribute__((format(printf, 2, 3)))
    {
        char text[400];
        va_list args;
        va_start(args, format);
        vsnprintf(text, sizeof(text), format, args);
        va_end(args);
        if (say)
            say(text);
    }

    bool good(HRESULT result, const char *what) const
    {
        if (FAILED(result))
            log("page picture: %s failed, %#010lx", what, (unsigned long)result);
        return SUCCEEDED(result);
    }

    // GPU yang ANGLE guna: tekstur kongsi hanya boleh antara peranti pada GPU yang sama (laptop dengan dua GPU)
    void angle_gpu(Com<IDXGIAdapter> &gpu) const
    {
        const auto display_attrib = (PFNEGLQUERYDISPLAYATTRIBEXTPROC)eglGetProcAddress("eglQueryDisplayAttribEXT");
        const auto device_attrib = (PFNEGLQUERYDEVICEATTRIBEXTPROC)eglGetProcAddress("eglQueryDeviceAttribEXT");
        EGLAttrib angle = 0, d3d = 0;
        if (!display_attrib || !device_attrib || !display_attrib(display, EGL_DEVICE_EXT, &angle) ||
            !device_attrib((EGLDeviceEXT)angle, EGL_D3D11_DEVICE_ANGLE, &d3d) || !d3d)
            return;  // ANGLE atas Direct3D 9: GPU utama
        Com<IDXGIDevice> dxgi;
        if (SUCCEEDED(reinterpret_cast<ID3D11Device *>(d3d)->QueryInterface(__uuidof(IDXGIDevice), dxgi.put_void())))
            dxgi->GetAdapter(gpu.put());
    }

    bool open_device()
    {
        display = eglGetCurrentDisplay();
        RoInitialize(RO_INIT_MULTITHREADED);  // thread lukisan game: belum pernah guna COM
        Com<IDXGIAdapter> gpu;
        angle_gpu(gpu);
        if (!good(D3D11CreateDevice(gpu.get(), gpu ? D3D_DRIVER_TYPE_UNKNOWN : D3D_DRIVER_TYPE_HARDWARE, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT,
                                    nullptr, 0, D3D11_SDK_VERSION, device.put(), nullptr, context.put()),
                  "a Direct3D 11 device"))
            return false;
        Com<IDXGIDevice> dxgi;
        Com<IInspectable> made;
        return good(device.as(__uuidof(IDXGIDevice), dxgi), "the DXGI device") &&
               good(CreateDirect3D11DeviceFromDXGIDevice(dxgi.get(), made.put()), "the capture device") &&
               good(made.as(__uuidof(ABI::Windows::Graphics::DirectX::Direct3D11::IDirect3DDevice), capture_device), "the capture device interface");
    }

    bool open_capture()
    {
        HSTRING_HEADER header;
        HSTRING name;
        const wchar_t class_name[] = L"Windows.Graphics.Capture.Direct3D11CaptureFramePool";
        WindowsCreateStringReference(class_name, ARRAYSIZE(class_name) - 1, &header, &name);
        Com<CaptureFramePoolStatics2> pools;
        if (!good(RoGetActivationFactory(name, IID_CaptureFramePoolStatics2, pools.put_void()), "the capture pool factory") ||
            !good(pools->CreateFreeThreaded(capture_device.get(), PixelFormatBGRA8, Buffers, size, pool.put()), "the capture pool") ||
            !good(pool->CreateCaptureSession(item, session.put()), "the capture session"))
            return false;
        Com<CaptureSession2> pointer;
        if (SUCCEEDED(session.as(IID_CaptureSession2, pointer)))
            pointer->put_IsCursorCaptureEnabled(FALSE);
        Com<CaptureSession> start;
        return good(session.as(IID_CaptureSession, start), "the capture session interface") && good(start->StartCapture(), "the capture");
    }

    bool open_drawing()
    {
        const GLuint vertex = compile(GL_VERTEX_SHADER, "attribute vec2 at;varying vec2 uv;"
                                                        "void main(){uv=vec2(at.x*.5+.5,.5-at.y*.5);gl_Position=vec4(at,0.,1.);}");
        const GLuint fragment = compile(GL_FRAGMENT_SHADER, "precision mediump float;varying vec2 uv;uniform sampler2D page;"
                                                            "void main(){gl_FragColor=texture2D(page,uv);}");
        program = glCreateProgram();
        glAttachShader(program, vertex);
        glAttachShader(program, fragment);
        glBindAttribLocation(program, 0, "at");
        glLinkProgram(program);
        glDeleteShader(vertex);
        glDeleteShader(fragment);
        GLint linked = 0;
        glGetProgramiv(program, GL_LINK_STATUS, &linked);
        if (!linked)
        {
            log("page picture: the shader could not be made");
            return false;
        }
        glUseProgram(program);
        glUniform1i(glGetUniformLocation(program, "page"), 0);
        static const GLfloat at[] = {-1, -1, 1, -1, -1, 1, 1, 1};
        glGenBuffers(1, &corners);
        glBindBuffer(GL_ARRAY_BUFFER, corners);
        glBufferData(GL_ARRAY_BUFFER, sizeof(at), at, GL_STATIC_DRAW);
        return true;
    }

    void drop_slots()
    {
        for (Slot &s : slots)
        {
            if (s.surface != EGL_NO_SURFACE)
            {
                eglReleaseTexImage(display, s.surface, EGL_BACK_BUFFER);
                eglDestroySurface(display, s.surface);
                s.surface = EGL_NO_SURFACE;
            }
            if (s.name)
                glDeleteTextures(1, &s.name);
            s.name = 0;
            s.texture.reset();
            s.done.reset();
        }
        latest = copying = -1;
    }

    // Tekstur Direct3D yang peranti ANGLE buka sebagai tekstur GL. Cara pemegang kongsi jalan pada ANGLE Direct3D 11 dan Direct3D 9
    bool make_slot(Slot &s)
    {
        D3D11_TEXTURE2D_DESC what = {};
        what.Width = (UINT)size.width;
        what.Height = (UINT)size.height;
        what.MipLevels = what.ArraySize = what.SampleDesc.Count = 1;
        what.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        what.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
        what.MiscFlags = D3D11_RESOURCE_MISC_SHARED;
        const D3D11_QUERY_DESC question = {D3D11_QUERY_EVENT, 0};
        Com<IDXGIResource> shared;
        HANDLE handle = nullptr;
        if (!good(device->CreateTexture2D(&what, nullptr, s.texture.put()), "a shared texture") ||
            !good(device->CreateQuery(&question, s.done.put()), "a query") || !good(s.texture.as(__uuidof(IDXGIResource), shared), "the shared texture") ||
            !good(shared->GetSharedHandle(&handle), "the handle of the shared texture"))
            return false;

        const EGLint wanted[] = {EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8, EGL_SURFACE_TYPE, EGL_PBUFFER_BIT,
                                 EGL_BIND_TO_TEXTURE_RGBA, EGL_TRUE, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT, EGL_NONE};
        const EGLint picture[] = {EGL_WIDTH, size.width, EGL_HEIGHT, size.height, EGL_TEXTURE_TARGET, EGL_TEXTURE_2D, EGL_TEXTURE_FORMAT,
                                  EGL_TEXTURE_RGBA, EGL_NONE};
        EGLConfig configs[64];
        EGLint count = 0;
        eglChooseConfig(display, wanted, configs, 64, &count);
        // satu senarai untuk BGRA dan RGBA: hanya yang susunan warnanya sama dengan tekstur kita diterima
        for (EGLint i = 0; i < count && s.surface == EGL_NO_SURFACE; ++i)
            s.surface = eglCreatePbufferFromClientBuffer(display, EGL_D3D_TEXTURE_2D_SHARE_HANDLE_ANGLE, (EGLClientBuffer)handle, configs[i], picture);
        const EGLint error = eglGetError();
        if (s.surface == EGL_NO_SURFACE)
        {
            log("page picture: ANGLE could not open the shared texture, %d configurations, error %#x", count, (unsigned)error);
            return false;
        }
        glGenTextures(1, &s.name);
        glBindTexture(GL_TEXTURE_2D, s.name);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        if (eglBindTexImage(display, s.surface, EGL_BACK_BUFFER))
            return true;
        log("page picture: ANGLE could not use the shared texture, error %#x", (unsigned)eglGetError());
        return false;
    }

    bool make_slots()
    {
        drop_slots();
        for (Slot &s : slots)
            if (!make_slot(s))
                return false;
        log("page picture: %d x %d", size.width, size.height);
        return true;
    }

    bool open(IInspectable *wanted, int width, int height)
    {
        item = wanted;
        size = {width, height};
        return open_device() && open_drawing() && make_slots() && open_capture();
    }

    static void finish(CaptureFrame *frame)  // tanpa Close Windows kehabisan penimbal dan berhenti menghantar gambar
    {
        Com<ABI::Windows::Foundation::IClosable> close;
        if (SUCCEEDED(frame->QueryInterface(__uuidof(ABI::Windows::Foundation::IClosable), close.put_void())))
            close->Close();
    }

    void take_picture()
    {
        if (copying >= 0)
        {
            if (context->GetData(slots[copying].done.get(), nullptr, 0, 0) == S_OK)
            {
                latest = copying;
                copying = -1;
            }
            else
                return;  // GPU belum habis menyalin: gambar lama dilukis sekali lagi
        }
        Com<CaptureFrame> newest, next;
        while (SUCCEEDED(pool->TryGetNextFrame(next.put())) && next)
        {
            if (newest)
                finish(newest.get());
            newest.swap(next);
        }
        if (!newest)
            return;
        PictureSize now = size;
        newest->get_ContentSize(&now);
        Com<IInspectable> surface;
        Com<Direct3DDxgiInterfaceAccess> access;
        Com<ID3D11Texture2D> from;
        if (SUCCEEDED(newest->get_Surface(surface.put())) && SUCCEEDED(surface.as(IID_Direct3DDxgiInterfaceAccess, access)) &&
            SUCCEEDED(access->GetInterface(__uuidof(ID3D11Texture2D), from.put_void())))
        {
            D3D11_TEXTURE2D_DESC what;
            from->GetDesc(&what);
            if ((INT32)what.Width == size.width && (INT32)what.Height == size.height)
            {
                copying = (latest + 1) % Slots;
                context->CopyResource(slots[copying].texture.get(), from.get());
                context->End(slots[copying].done.get());
                context->Flush();
                sums.pictures++;
            }
        }
        finish(newest.get());
        if (now.width > 0 && now.height > 0 && (now.width != size.width || now.height != size.height))
        {
            size = now;  // tetingkap bertukar saiz
            if (!make_slots() || !good(pool->Recreate(capture_device.get(), PixelFormatBGRA8, Buffers, size), "the new picture size"))
                broken = true;
        }
    }

    void paint(int width, int height) const
    {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, width, height);
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_STENCIL_TEST);
        glDisable(GL_SCISSOR_TEST);
        glDisable(GL_CULL_FACE);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glEnable(GL_BLEND);
        glBlendEquation(GL_FUNC_ADD);
        glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);  // warna halaman dah didarab dengan lutsinarnya
        glUseProgram(program);
        glBindTexture(GL_TEXTURE_2D, slots[latest].name);
        glBindBuffer(GL_ARRAY_BUFFER, corners);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, nullptr);
        glEnableVertexAttribArray(0);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    }
};

WebPicture::WebPicture(std::function<void(const char *)> log) : p_(new Parts)
{
    p_->say = std::move(log);
}

WebPicture::~WebPicture() = default;

bool WebPicture::draw(IInspectable *item, int width, int height)
{
    if (p_->broken || !item || width <= 0 || height <= 0)
        return false;
    const double start = now_ms();
    KeepState keep;
    if (!p_->pool && !p_->open(item, width, height))
    {
        p_->broken = true;
        return false;
    }
    p_->take_picture();
    const double taken = now_ms();
    if (p_->latest >= 0)
        p_->paint(width, height);
    p_->sums.frames++;
    p_->sums.take_ms += taken - start;
    p_->sums.draw_ms += now_ms() - taken;
    return p_->latest >= 0;
}

bool WebPicture::failed() const
{
    return p_->broken;
}

void WebPicture::close()
{
    if (!p_->device)
        return;
    p_->drop_slots();
    glDeleteProgram(p_->program);
    glDeleteBuffers(1, &p_->corners);
    for (IInspectable *part : {p_->session.get(), static_cast<IInspectable *>(p_->pool.get())})
    {
        Com<ABI::Windows::Foundation::IClosable> close;
        if (part && SUCCEEDED(part->QueryInterface(__uuidof(ABI::Windows::Foundation::IClosable), close.put_void())))
            close->Close();
    }
    p_->session.reset();
    p_->pool.reset();
    p_->capture_device.reset();
    p_->context.reset();
    p_->device.reset();
}

WebPicture::Numbers WebPicture::numbers()
{
    Numbers n = p_->sums;
    p_->sums = Numbers{0, 0, 0, 0};
    if (n.frames)
    {
        n.take_ms /= n.frames;
        n.draw_ms /= n.frames;
    }
    return n;
}
}  // namespace mcpc
