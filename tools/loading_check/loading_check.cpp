// C++17, tools/loading_check/loading_check.cpp, Linux.
// Ujian platform/shared/loading/mc_loading.cpp dengan urutan panggilan yang sama macam GTA (GameState.cpp, loadingscreen.cpp) dan jam palsu:
// skrin muat keluar sebelum GTA mula, Shutdown awal (DoGameRestart) tak menutupnya, menu utama menutupnya (SA-MP OFF), siap = tunggu server
// (ON) atau terus (OFF). Muatan kedua ikut masa muatan pertama: di setiap tanda, bahagian yang ditunjuk = bahagian masa yang dah lalu.
// Dijalankan oleh tools/net_test/offline_checks.sh.
#include "mc_loading.h"
#include "mc_samp.h"
#include "mc_system.h"

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <unistd.h>
#include <vector>

static std::vector<std::string> Sent, Logged;
static int Active, Failed;
static double Time = 100;

double test_clock()
{
    return Time;
}

extern "C" void mc_log(const char *format, ...)
{
    char line[300];
    va_list args;
    va_start(args, format);
    vsnprintf(line, sizeof(line), format, args);
    va_end(args);
    Logged.push_back(line);
}

extern "C" int mc_samp_active(void)
{
    return Active;
}

extern "C" void mc_ui_send(const char *ev, const char *json)
{
    Sent.push_back(std::string(ev) + " " + json);
}

static void yes(bool ok, const char *what)
{
    printf("%s %s\n", ok ? "ok  " : "FAIL", what);
    Failed += !ok;
}

static bool logged(const char *part)
{
    for (const std::string &l : Logged)
        if (l.find(part) != std::string::npos)
            return true;
    return false;
}

struct Seen
{
    float p = -1, to = -1, in = -1;
    int samp = -1;
};

static Seen last()
{
    Seen s;
    if (!Sent.empty())
        sscanf(Sent.back().c_str(), "ld {\"p\":%f,\"to\":%f,\"in\":%f,\"samp\":%d}", &s.p, &s.to, &s.in, &s.samp);
    return s;
}

static std::vector<unsigned short> text(const char *s)
{
    std::vector<unsigned short> out;
    for (; *s; s++)
        out.push_back((unsigned char)*s);
    out.push_back(0);
    return out;
}

static float percent(int mark)
{
    return mark * 99.999f / 140;
}

// Satu muatan seperti dalam emulator: 26 tanda dalam 0.3 saat, satu langkah `slow` saat, selebihnya laju, ekor 1.5 saat.
// Pulang beza terbesar antara bahagian yang dihantar dan bahagian masa sebenar, dalam `real_total` saat.
static float load(double slow, double speed, double real_total, bool finish = true)
{
    float worst = 0, before = -1;
    const double start = Time;
    for (int mark = 0; mark <= 140; mark++)
    {
        if (mark)
            Time += speed * (mark <= 26 ? .3 / 26 : mark == 27 ? slow : 3.4 / 113);
        mc_loading_progress(percent(mark), text(mark == 26 ? "Loading peds.ide" : "Loading").data());
        const Seen s = last();
        if (s.p < before)
            worst = 9;  // tak pernah turun
        before = s.p;
        worst = std::fmax(worst, std::fabs(s.p - (float)((Time - start) / real_total)));
    }
    Time += speed * 1.5;
    if (finish)
        mc_loading_end();
    return worst;
}

int main()
{
    char folder[] = "/tmp/mc_loading_XXXXXX";
    if (!mkdtemp(folder) || chdir(folder))
        return 2;

    // SA-MP ON, kali pertama: anggaran
    Active = 1;
    yes(!mc_loading_own(), "GTA draws its own picture while ours is not shown");
    mc_loading_begin();
    yes(last().p == 0 && last().to > 0 && last().in > 0 && last().samp == 1, "shown before GTA starts, and it already moves");
    yes(mc_loading_own(), "GTA draws black below it");
    size_t sent = Sent.size();
    mc_loading_end();  // DoGameRestart memanggil Shutdown sebelum muatan pertama
    yes(Sent.size() == sent && mc_loading_own(), "a Shutdown before the first percentage changes nothing");
    Time += .5;
    yes(load(8, 1, 13.7) < 2, "the first load only goes up");
    yes(Sent.back() == "ld {\"wait\":1}", "loaded: the screen waits for the server");
    yes(logged("8.0 s for mark 27 of 141, Loading peds.ide"), "the long step is in the log with its name");
    yes(logged("first time"), "the log tells that this phone had no times yet");
    sent = Sent.size();
    mc_loading_end();
    mc_loading_menu();
    yes(Sent.size() == sent && !mc_loading_own(), "told once, then GTA draws normally again");
    yes(access("mc_cache/loading_samp.txt", R_OK) == 0, "the phone keeps its loading times");

    // kali kedua: sama laju -> peratus = masa
    mc_loading_begin();
    Time += .5;
    Logged.clear();
    const float off = load(8, 1, 13.7);
    printf("       largest difference between the light and the real time: %.1f%%\n", off * 100);
    yes(off < .05, "the second load follows the real time at every mark");
    yes(!logged("first time") && logged("(expected 13.7 s)"), "the log compares it with the expected time");

    // langkah panjang: halaman diberi tujuan dan masa yang betul
    mc_loading_begin();
    Time += .5;
    for (int mark = 0; mark <= 26; mark++)
        mc_loading_progress(percent(mark), nullptr);
    yes(last().to - last().p > .5 && last().in > 7 && last().in < 9, "during the long step the page knows where to go and how long it takes");
    // telefon dua kali lebih perlahan hari ni: langkah seterusnya dijangka lebih lama
    Time += 24;
    mc_loading_progress(percent(27), nullptr);
    yes(last().in > .15, "a slower day stretches the next steps");
    mc_loading_end();

    // muatan yang ditinggalkan pemain tak dijadikan contoh
    FILE *f = fopen("mc_cache/loading_samp.txt", "r");
    char header_before[80] = "", header_after[80] = "";
    if (f && fgets(header_before, sizeof(header_before), f))
        fclose(f);
    mc_loading_begin();
    mc_loading_left();
    load(300, 1, 400);
    f = fopen("mc_cache/loading_samp.txt", "r");
    if (f && fgets(header_after, sizeof(header_after), f))
        fclose(f);
    yes(header_before[0] && !strcmp(header_before, header_after), "a load that the player left is not learned");

    // fail rosak: anggaran semula
    f = fopen("mc_cache/loading_samp.txt", "w");
    fprintf(f, "MALAYCITY loading times 1 142 13.70\n0 5 3 nonsense");
    fclose(f);
    Logged.clear();
    mc_loading_begin();
    load(8, 1, 13.7);
    yes(logged("first time"), "a broken file is ignored and written again");

    // bilangan pesan kecil, dan frame GTA jarang
    Sent.clear();
    mc_loading_begin();
    int early = 0, later = 0;
    for (int i = 0; i < 1500; i++)
    {
        Time += .01;
        (i < 990 ? early : later) += !mc_loading_progress(50, nullptr);  // Pump: peratus sama
    }
    yes(Sent.size() == 2, "the same percentage is not sent again");
    yes(!early, "GTA draws nothing while its shaders are compiled");
    yes(later >= 4 && later <= 6, "a very long load draws one frame a second");
    yes(!mc_loading_progress(100, nullptr) && mc_loading_progress(100, nullptr), "the last mark waits for the graphics once");
    mc_loading_progress(-3, nullptr);
    mc_loading_progress(140, nullptr);
    yes(last().p > .5 && last().p <= 1, "a percentage out of range is harmless");
    mc_loading_end();

    // SA-MP OFF: menu utama, Start Game, kemudian muat simpanan dari menu jeda
    Active = 0;
    mc_loading_begin();
    yes(last().samp == 0 && last().to > .3, "without SA-MP the light moves until the main menu");
    mc_loading_menu();
    yes(Sent.back() == "ld {\"off\":1}", "the main menu ends it");
    sent = Sent.size();
    mc_loading_menu();
    yes(Sent.size() == sent, "told once");
    for (int time = 0; time < 2; time++)
    {
        const float worst = load(4, 1, 9.2);
        yes(Sent.back() == "ld {\"off\":1}" && worst < (time ? .05 : 2), time ? "a loaded save follows the time of the last one" : "Start Game loads and opens the game");
    }
    mc_loading_progress(0, nullptr);
    mc_loading_menu();  // pintu menu dipanggil setiap frame: tak boleh menutup muatan yang sedang berjalan
    yes(mc_loading_own(), "the menu door does not end a running load");
    mc_loading_end();
    yes(access("mc_cache/loading_gta.txt", R_OK) == 0, "original GTA has its own times");

    printf("%d checks failed\n", Failed);
    return Failed ? 1 : 0;
}
