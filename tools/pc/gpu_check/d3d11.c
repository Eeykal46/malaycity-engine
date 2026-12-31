// C, tools/pc/gpu_check/d3d11.c, Windows. d3d11.dll UJIAN, diletak sebelah exe yang diuji (tools/pc/gpu_check.py), tak pernah dalam app.
// Semuanya diserahkan kepada d3d11.dll Windows, kecuali:
//   MC_TEST_LEVEL=10.0 (atau 10.1, 11.0)   kad grafik lama: peranti dibuat pada tahap Direct3D tu paling tinggi
//   acara Windows "MALAYCITY-test-gpu-lost" diisyaratkan   pemacu dimulakan semula: setiap Present dalam proses ni gagal macam yang sebenar
//   MC_TEST_NO_DRAW=1   setiap lukisan dibuang sebaik sampai ke Direct3D: tinggal kerja CPU (GTA, ANGLE), macam kad grafik yang sangat laju
#define COBJMACROS
#include <windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <stdlib.h>

static HMODULE Real;
static ID3D11Device *Device;

static FARPROC real(const char *name)
{
    if (!Real)
    {
        WCHAR path[MAX_PATH];
        const UINT n = GetSystemDirectoryW(path, MAX_PATH - 16);
        lstrcpyW(path + n, L"\\d3d11.dll");
        Real = LoadLibraryW(path);
    }
    return GetProcAddress(Real, name);
}

static HRESULT WINAPI removed_present(IDXGISwapChain *chain, UINT interval, UINT flags)
{
    return DXGI_ERROR_DEVICE_REMOVED;
}

static HRESULT WINAPI removed_present1(IDXGISwapChain1 *chain, UINT interval, UINT flags, const DXGI_PRESENT_PARAMETERS *how)
{
    return DXGI_ERROR_DEVICE_REMOVED;
}

static HRESULT WINAPI removed_reason(ID3D11Device *device)
{
    return DXGI_ERROR_DEVICE_HUNG;
}

static void replace(void *slot, void *with)
{
    DWORD before;
    if (VirtualProtect(slot, sizeof(void *), PAGE_READWRITE, &before))
    {
        *(void **)slot = with;
        VirtualProtect(slot, sizeof(void *), before, &before);
    }
}

// Jadual fungsi dikongsi semua rantai gambar (swap chain) dalam proses: satu yang kecil cukup untuk menjumpainya
static void lose_the_device(void)
{
    IDXGIDevice *dxgi = NULL;
    IDXGIAdapter *gpu = NULL;
    IDXGIFactory *factory = NULL;
    IDXGISwapChain *chain = NULL;
    IDXGISwapChain1 *chain1 = NULL;
    DXGI_SWAP_CHAIN_DESC want = {{16, 16, {0, 1}, DXGI_FORMAT_R8G8B8A8_UNORM}, {1, 0}, DXGI_USAGE_RENDER_TARGET_OUTPUT, 1};
    want.Windowed = TRUE;
    want.OutputWindow = CreateWindowExW(0, L"STATIC", L"", WS_POPUP, 0, 0, 16, 16, NULL, NULL, NULL, NULL);
    if (Device && SUCCEEDED(ID3D11Device_QueryInterface(Device, &IID_IDXGIDevice, (void **)&dxgi)) && SUCCEEDED(IDXGIDevice_GetAdapter(dxgi, &gpu)) &&
        SUCCEEDED(IDXGIAdapter_GetParent(gpu, &IID_IDXGIFactory, (void **)&factory)) &&
        SUCCEEDED(IDXGIFactory_CreateSwapChain(factory, (IUnknown *)Device, &want, &chain)))
    {
        replace((void *)&Device->lpVtbl->GetDeviceRemovedReason, (void *)removed_reason);
        if (SUCCEEDED(IDXGISwapChain_QueryInterface(chain, &IID_IDXGISwapChain1, (void **)&chain1)))
        {
            replace((void *)&chain1->lpVtbl->Present1, (void *)removed_present1);
            replace((void *)&chain1->lpVtbl->Present, (void *)removed_present);
        }
        replace((void *)&chain->lpVtbl->Present, (void *)removed_present);
    }
}

static DWORD WINAPI wait_for_the_test(void *event)
{
    WaitForSingleObject(event, INFINITE);
    lose_the_device();
    return 0;
}

// Fungsi terus kembali kepada pemanggilnya. Kodnya yang ditukar, bukan jadualnya: Direct3D sendiri menukar-nukar jadual tu semasa jalan
static void do_nothing(void *function, int arguments)
{
#ifdef _WIN64
    const BYTE code[] = {0xC3};
    (void)arguments;
#else
    const BYTE code[] = {0xC2, (BYTE)(4 * (arguments + 1)), 0};
#endif
    DWORD before;
    if (*(const BYTE *)function == code[0] || !VirtualProtect(function, sizeof(code), PAGE_EXECUTE_READWRITE, &before))
        return;
    memcpy(function, code, sizeof(code));
    VirtualProtect(function, sizeof(code), before, &before);
    FlushInstructionCache(GetCurrentProcess(), function, sizeof(code));
}

static DWORD WINAPI draw_nothing(void *context)
{
    for (;; Sleep(5))
    {
        const ID3D11DeviceContextVtbl *table = ((ID3D11DeviceContext *)context)->lpVtbl;
        do_nothing((void *)table->Draw, 2);
        do_nothing((void *)table->DrawIndexed, 3);
        do_nothing((void *)table->DrawInstanced, 4);
        do_nothing((void *)table->DrawIndexedInstanced, 5);
    }
}

static D3D_FEATURE_LEVEL most(void)
{
    char text[16];
    const DWORD n = GetEnvironmentVariableA("MC_TEST_LEVEL", text, sizeof(text));
    const double level = n && n < sizeof(text) ? atof(text) : 0;
    return level == 10.0 ? D3D_FEATURE_LEVEL_10_0 : level == 10.1 ? D3D_FEATURE_LEVEL_10_1 : level == 11.0 ? D3D_FEATURE_LEVEL_11_0 : 0;
}

HRESULT WINAPI D3D11CreateDevice(IDXGIAdapter *gpu, D3D_DRIVER_TYPE type, HMODULE software, UINT flags, const D3D_FEATURE_LEVEL *levels, UINT count,
                                 UINT sdk, ID3D11Device **device, D3D_FEATURE_LEVEL *level, ID3D11DeviceContext **context)
{
    static const D3D_FEATURE_LEVEL usual[] = {D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0};
    const PFN_D3D11_CREATE_DEVICE create = (PFN_D3D11_CREATE_DEVICE)real("D3D11CreateDevice");
    const D3D_FEATURE_LEVEL limit = most();
    D3D_FEATURE_LEVEL allowed[16];
    UINT n = 0;
    if (limit)
    {
        if (!levels || !count)
            levels = usual, count = 3;
        for (UINT i = 0; i < count && n < 16; ++i)
            if (levels[i] <= limit)
                allowed[n++] = levels[i];
        if (!n)
            return DXGI_ERROR_UNSUPPORTED;
        levels = allowed, count = n;
    }
    ID3D11Device *made = NULL;
    const HRESULT result = create(gpu, type, software, flags, levels, count, sdk, device ? device : &made, level, context);
    if (SUCCEEDED(result) && !Device && (device ? *device : made))
    {
        Device = device ? *device : made;
        ID3D11Device_AddRef(Device);
        CloseHandle(CreateThread(NULL, 0, wait_for_the_test, CreateEventA(NULL, FALSE, FALSE, "MALAYCITY-test-gpu-lost"), 0, NULL));
        char text[4];
        ID3D11DeviceContext *now = NULL;
        if (GetEnvironmentVariableA("MC_TEST_NO_DRAW", text, sizeof(text)))
        {
            ID3D11Device_GetImmediateContext(Device, &now);
            CloseHandle(CreateThread(NULL, 0, draw_nothing, now, 0, NULL));
        }
    }
    return result;
}

HRESULT WINAPI D3D11CreateDeviceAndSwapChain(IDXGIAdapter *gpu, D3D_DRIVER_TYPE type, HMODULE software, UINT flags, const D3D_FEATURE_LEVEL *levels,
                                             UINT count, UINT sdk, const DXGI_SWAP_CHAIN_DESC *want, IDXGISwapChain **chain, ID3D11Device **device,
                                             D3D_FEATURE_LEVEL *level, ID3D11DeviceContext **context)
{
    return ((PFN_D3D11_CREATE_DEVICE_AND_SWAP_CHAIN)real("D3D11CreateDeviceAndSwapChain"))(gpu, type, software, flags, levels, count, sdk, want, chain,
                                                                                           device, level, context);
}

// dxgi.dll Wine mencari dua yang ni dengan nama d3d11.dll
HRESULT WINAPI D3D11CoreRegisterLayers(void)
{
    return ((HRESULT(WINAPI *)(void))real("D3D11CoreRegisterLayers"))();
}

HRESULT WINAPI D3D11CoreCreateDevice(IDXGIFactory *factory, IDXGIAdapter *gpu, UINT flags, const D3D_FEATURE_LEVEL *levels, UINT count, ID3D11Device **device)
{
    return ((HRESULT(WINAPI *)(IDXGIFactory *, IDXGIAdapter *, UINT, const D3D_FEATURE_LEVEL *, UINT, ID3D11Device **))real("D3D11CoreCreateDevice"))(
        factory, gpu, flags, levels, count, device);
}

HRESULT WINAPI CreateDirect3D11DeviceFromDXGIDevice(IDXGIDevice *dxgi, IUnknown **device)
{
    return ((HRESULT(WINAPI *)(IDXGIDevice *, IUnknown **))real("CreateDirect3D11DeviceFromDXGIDevice"))(dxgi, device);
}

HRESULT WINAPI CreateDirect3D11SurfaceFromDXGISurface(IDXGISurface *dxgi, IUnknown **surface)
{
    return ((HRESULT(WINAPI *)(IDXGISurface *, IUnknown **))real("CreateDirect3D11SurfaceFromDXGISurface"))(dxgi, surface);
}
