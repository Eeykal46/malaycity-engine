// C++17, tools/loading_check/loading_check.cpp, Linux.
// Ujian platform/shared/loading/mc_loading.cpp dengan urutan panggilan yang sama macam GTA (GameState.cpp, loadingscreen.cpp): skrin muat
// keluar sebelum GTA mula, peratus tak pernah turun, Shutdown awal (DoGameRestart) tak menutupnya, menu utama menutupnya (SA-MP OFF),
// siap = tunggu server (ON) atau terus (OFF), dan setiap muatan bermula dari kosong. Dijalankan oleh tools/net_test/offline_checks.sh.
#include "mc_loading.h"
#include "mc_samp.h"
#include "mc_system.h"

#include <chrono>
#include <cstdio>
#include <string>
#include <thread>
#include <vector>

static std::vector<std::string> Sent;
static int Active, Failed;

extern "C" void mc_log(const char *, ...)
{
}

extern "C" int mc_samp_active(void)
{
    return Active;
}

extern "C" void mc_ui_send(const char *ev, const char *json)
{
    Sent.push_back(std::string(ev) + " " + json);
}

static void check(const std::vector<std::string> &want, const char *what)
{
    const bool ok = Sent == want;
    printf("%s %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok)
        for (const std::string &s : Sent)
            printf("       got %s\n", s.c_str());
    Failed += !ok;
    Sent.clear();
}

static void yes(bool ok, const char *what)
{
    printf("%s %s\n", ok ? "ok  " : "FAIL", what);
    Failed += !ok;
}

static void sleep_ms(int ms)
{
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

int main()
{
    // SA-MP ON: PLAY sampai bersambung
    Active = 1;
    yes(!mc_loading_own(), "GTA draws its own picture while ours is not shown");
    mc_loading_begin();
    check({"ld {\"p\":0.00,\"samp\":1}"}, "shown before GTA starts");
    yes(mc_loading_own(), "GTA draws black below it");
    mc_loading_end();  // DoGameRestart memanggil Shutdown sebelum muatan pertama
    check({}, "a Shutdown before the first percentage changes nothing");
    int skipped = mc_loading_progress(0);
    skipped += mc_loading_progress(0.7f);
    check({}, "zero is not sent twice");
    skipped += mc_loading_progress(12.9f);
    skipped += mc_loading_progress(5);
    skipped += mc_loading_progress(12.1f);
    skipped += mc_loading_progress(-0.7f);
    skipped += mc_loading_progress(57);
    skipped += mc_loading_progress(140);
    check({"ld {\"p\":0.12,\"samp\":1}", "ld {\"p\":0.57,\"samp\":1}", "ld {\"p\":1.00,\"samp\":1}"}, "the percentage only goes up and ends at 100");
    yes(skipped == 8, "GTA does not draw these frames");
    sleep_ms(420);
    yes(mc_loading_progress(140) == 0 && mc_loading_progress(140) == 1, "one frame every 0.4 s keeps the screen buffers moving");
    mc_loading_end();
    check({"ld {\"wait\":1}"}, "loaded: the screen waits for the server");
    mc_loading_end();
    mc_loading_menu();
    check({}, "told once");
    yes(!mc_loading_own(), "GTA draws normally again");

    // SA-MP OFF: menu utama, Start Game, kemudian muat simpanan dari menu jeda
    Active = 0;
    mc_loading_begin();
    mc_loading_menu();
    mc_loading_menu();
    check({"ld {\"p\":0.00,\"samp\":0}", "ld {\"off\":1}"}, "without SA-MP the main menu ends it");
    for (int load = 0; load < 2; load++)
    {
        mc_loading_progress(0);
        mc_loading_menu();  // pintu menu dipanggil setiap frame: tak boleh menutup muatan yang sedang berjalan
        mc_loading_progress(33.3f);
        mc_loading_end();
        check({"ld {\"p\":0.00,\"samp\":0}", "ld {\"p\":0.33,\"samp\":0}", "ld {\"off\":1}"}, load ? "a loaded save begins at zero again" : "Start Game loads and opens the game");
    }
    printf("%d checks failed\n", Failed);
    return Failed ? 1 : 0;
}
