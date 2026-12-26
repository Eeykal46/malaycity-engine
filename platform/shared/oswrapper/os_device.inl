// C++, platform/shared/oswrapper/os_device.inl, semua platform. Sebahagian daripada os_wrapper.inl (unity build).
// Soalan game tentang peranti (JNI dalam app Android asal).

int AND_DeviceType()
{
    // ANDMain: memori MB dari bit 6, bit 1 = lebih dari satu teras. ANDSystem: bit 0 set = telefon (OSDF_Phone),
    // kosong = tablet (iPad)
    int memoryMB = SDL_GetSystemRAM();
    int type = (memoryMB << 6) | (SDL_GetCPUCount() > 1 ? 2 : 0) | (SDL_IsTablet() ? 0 : 1);
    mc_log("AND_DeviceType: RAM %d MB, %d cores, %s", memoryMB, SDL_GetCPUCount(), SDL_IsTablet() ? "tablet" : "phone");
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
