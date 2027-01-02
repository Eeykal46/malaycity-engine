// C++, platform/shared/oswrapper/os_run.inl, semua platform. Sebahagian daripada os_wrapper.inl (unity build).
// Dari launcher (PLAY) ke enjin GTA. Urutan sama di semua platform: folder data -> cache muat -> indeks fail -> data lengkap? ->
// SA-MP ON / OFF + server -> SDL -> bunyi -> NVEventAppMain (gelung utama asal).

// Fail penanda: assetfile.txt (fail APK dalam app), dan pangkalan tekstur menu PVR (data launcher): game paksa format PVR untuk
// "menu" dan "player" (MobileMenu.cpp, Init_overlay.cpp) di semua GPU
#define MC_MARKER_APK "assetfile.txt"
#define MC_MARKER_DATA "texdb/menu/menu.pvr.dat"

static const char *MissingData(const char *asset_folder)
{
    if (!mc_files_asset(MC_MARKER_APK))
    {
        mc_log("no %s in %s: GTA APK files are not bundled in this build", MC_MARKER_APK, asset_folder);
        return "This build of the app does not contain the GTA files from the APK yet, so the game cannot start.";
    }
    if (!mc_files_data(MC_MARKER_DATA))
    {
        mc_log("no %s in the launcher data folder", MC_MARKER_DATA);
        return "The game data is not complete. Let the launcher finish the download, then press PLAY again.";
    }
    return NULL;
}

// Selepas PLAY (mc_launcher_save dah dipanggil). asset_folder = fail APK dalam app (mc_files_index). NULL = sedia untuk RunEngine;
// kalau tak, mesej untuk pemain, dan launcher dibuka semula.
static const char *PrepareData(const char *asset_folder)
{
    snprintf(DataPath, sizeof(DataPath), "%s/", mc_launcher_folder_data());
    // Macam Android: folder game (getExternalFilesDir, WarMedia.GetGameBaseDirectory) ialah folder muat turun
    // launcher DAN folder fail user. Jadi simpanan (GTASAsf*.b), gta_sa.set dan Adjustable.cfg (keep=true dalam
    // manifest, dibaca dari kawasan user oleh CTouchInterface::LoadFromFile) duduk di situ juga.
    snprintf(StorageRootBuffer, sizeof(StorageRootBuffer), "%s", mc_launcher_folder_data());
    // NvFOpen letak ni di depan laluan mutlak (fail arkib), yang relatif kepadanya di Android asal
    StorageBaseRootBuffer[0] = 0;
    mc_log("data + saves: %s", DataPath);
    mc_log("player: %s, server %s, server version %s", mc_launcher_name(), mc_launcher_host()[0] ? "set" : "MISSING",
           mc_launcher_server_version());
    // cache muat GTA ikut suis SA-MP + cop data (platform/shared/cache), sebelum indeks: cache lapuk dibuang dulu
    Uint32 cacheStart = SDL_GetTicks();
    char cache[320];
    mc_cache_check(DataPath, mc_launcher_samp(), cache, sizeof(cache));
    mc_log("%s (%u ms)", cache, SDL_GetTicks() - cacheStart);
    Uint32 indexStart = SDL_GetTicks();
    mc_files_clear();
    mc_files_index(asset_folder, DataPath);
    mc_log("data index: %u ms", SDL_GetTicks() - indexStart);
    char list[600];
    snprintf(list, sizeof(list), "%sfiles.txt", DataPath);
    mc_files_report(list);
    const char *missing = MissingData(asset_folder);
    if (!missing && chdir(DataPath) != 0)
        missing = "The game data folder cannot be opened.";
    if (missing)
        mc_log("game data incomplete: back to launcher");
    return missing;
}

// Enjin GTA sampai app ditutup. Dipanggil dari SDL_main (thread utama game) selepas PrepareData pulang NULL.
static int RunEngine(char *argv[])
{
    // SA-MP (source/samp): suis launcher. ON = terus masuk dunia SA-MP, OFF = GTA asal tanpa SA-MP (asingkan bug)
    mc_samp_setup(mc_launcher_samp(), mc_launcher_name());
#ifdef MC_MALAYCITY
#if defined(_WIN32)
    mc_malaycity_start(MC_PLATFORM_PC, atoi(mc_sys_build()));
#elif defined(__APPLE__)
    mc_malaycity_start(MC_PLATFORM_IPHONE, atoi(mc_sys_build()));
#else
    mc_malaycity_start(MC_PLATFORM_ANDROID, atoi(mc_sys_build()));
#endif
#endif
    // S20: alamat server awam dari launcher (tab SA-MP), versi client biasa 0.3.7. Kosong = S1 (uji): cari server SA-MP dalam WiFi
    // yang sama (server ujian di laptop user, port 7777). Server MALAYCITY sebenar (host manifest) belum disambung sampai user setuju.
    if (mc_launcher_samp() && !mc_samp_server_address(mc_launcher_address(), NULL))
        mc_samp_server_lan(7777, mc_launcher_server_version());

    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");  // sentuhan terus sebagai sentuhan, bukan tetikus palsu
    SDL_SetHint(SDL_HINT_ACCELEROMETER_AS_JOYSTICK, "0");
    SDL_SetHint(SDL_HINT_IOS_HIDE_HOME_INDICATOR, "2");  // leret pertama cuma tunjuk bar, kedua baru ke Home
    SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");  // butang Back = ESC dalam game (os_input.inl), bukan tutup app
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0)
    {
        mc_log("SDL_Init failed: %s", SDL_GetError());
        return 1;
    }

    SDL_version linked;
    SDL_GetVersion(&linked);
    mc_log("SDL %d.%d.%d, RAM %d MB, %d cores, %s", linked.major, linked.minor, linked.patch, SDL_GetSystemRAM(),
           SDL_GetCPUCount(), McDeviceKind());

    // bunyi: subsistem SDL di thread utama, log OpenAL ke log app; peranti dibuka bila game buat konteks OpenAL
    mc_audio_setup();

    SDL_AddEventWatch(AppEvents, NULL);
    OpenControllers();
    LoadAssetNames();
    mc_log("assets listed (assetfile.txt): %u", AssetNames.n());

    mc_loading_begin();
    mc_log("NVEventAppMain start");
    NVEventAppMain(1, argv);

    mc_log("exit");
    SDL_Quit();
    return 0;
}
