// C++, platform/shared/oswrapper/os_device.inl, semua platform. Sebahagian daripada os_wrapper.inl (unity build).
// Soalan game tentang peranti (JNI dalam app Android asal).

static const char *McDeviceKind()
{
#ifdef MC_MOUSE
    return "PC";
#else
    return SDL_IsTablet() ? "tablet" : "phone";
#endif
}

int AND_DeviceType()
{
#ifdef MC_BEST_PICTURE
    // Tetapan gambar asal GTA ikut cip (MobileSettings::Initialize). Cip tak dikenali = 960 piksel lebar dan jarak pandang 55%: kabur di
    // skrin PC. PC dapat set tertinggi GTA (cip Apple terbaru: resolusi penuh, jarak 100%); fungsi lain game tak tanya cip ni
    deviceChip = OSDC_UnknownApple;
#endif
    // ANDMain: memori MB dari bit 6, bit 1 = lebih dari satu teras. ANDSystem: bit 0 set = telefon (OSDF_Phone),
    // kosong = tablet (iPad)
    int memoryMB = SDL_GetSystemRAM();
    int type = (memoryMB << 6) | (SDL_GetCPUCount() > 1 ? 2 : 0) | (SDL_IsTablet() ? 0 : 1);
    mc_log("AND_DeviceType: RAM %d MB, %d cores, %s", memoryMB, SDL_GetCPUCount(), McDeviceKind());
    return type;
}

int AND_GetDeviceInfo(int index)
{
    // 1: ada skrin sentuh (CloudSaves.cpp hasTouchScreen, HIDJoystick.cpp). Indeks lain: maksud belum diketahui
    return index == 1 ? 1 : 0;
}

const char *AND_GetAndroidBuildinfo(int index)
{
    // ANDSystem baca 0 pengeluar, 1 produk, 2 model (untuk kenal Amazon/NVIDIA sahaja)
    return McBuildInfo(index);
}

const char *AND_GetDeviceID()
{
    return "malaycity";
}

const char *AND_GetAppId()
{
    return "malaycity";
}

bool AND_DeviceIsTV()
{
    return false;
}

int AND_DeviceLocale()
{
    return 0;
}

int AND_GetSpecialBuildType()
{
    return 0;
}

void nvGetSystemCapabilities(NvSysCaps *syscaps, bool getGLESFeatures)
{
    memset(syscaps, 0, sizeof(*syscaps));
    syscaps->cpu_num_cores = SDL_GetCPUCount();
    syscaps->mem_total_mb = SDL_GetSystemRAM();
}
