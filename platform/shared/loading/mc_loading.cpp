// C++17, platform/shared/loading/mc_loading.cpp, semua platform.
// Muatan GTA -> skrin muat MALAYCITY dalam lapisan UI (source/ui/mcui/loading.js, event "ld"). Dipanggil thread game sahaja, kecuali
// mc_loading_begin (thread utama, sebelum thread game wujud) dan mc_loading_left.
//
// GTA ada 140 tanda sepanjang muatan, tapi jarak masanya tak sama: 45 tanda pertama lalu dalam 0.4 saat, satu langkah lain makan
// beberapa saat. Bar yang ikut bilangan tanda melompat dan tersangkut. Jadi telefon ingat bila setiap tanda sampai dalam muatan yang
// lepas (mc_cache/loading_samp.txt, loading_gta.txt), dan halaman diberi tiga nombor setiap tanda:
//   p  = bahagian masa yang dah lalu, to = bahagian pada tanda besar seterusnya, in = jangkaan saat sampai ke situ
// Cahaya terus bergerak di antara dua tanda, dan tanda sebenar yang membetulkannya. Muatan pertama selepas pasang guna anggaran.
#include "mc_loading.h"

#include "mc_samp.h"
#include "mc_system.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <filesystem>

#ifdef MC_LOADING_CLOCK  // ujian (tools/loading_check): jam palsu
double MC_LOADING_CLOCK();
#else
static double MC_LOADING_CLOCK()
{
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
#endif

namespace
{
// Sebaik muatan mula, GTA menyuruh thread grafik menyusun ~150 shader (ProcessShaderCache, 1-6 saat di telefon). Frame pertama menunggu
// semuanya siap, jadi GTA tak melukis dulu: fail data dimuat serentak dengan shader. Tanda terakhir baru menunggu, supaya dunia yang
// siap terus nampak. Muatan yang sangat lama: satu frame sesaat selepas FIRST_FRAME, penimbal skrin terus bertukar.
const double FIRST_FRAME = 10, FRAME_SECONDS = 1;
const double STEP_SECONDS = .15;  // tanda yang lebih rapat daripada ni dikira satu langkah
const double SEND_SECONDS = .05;  // telefon laju: 140 tanda dalam sesaat, halaman tak perlu setiap satu
const double LONG_STEP = 1;       // langkah yang ditulis ke log
const int MARKS = 140;            // CLoadingScreen::m_nChunksToLoad
// tempat dalam jadual masa: 0 = skrin keluar, 1 = GTA mula mengira (0%), 1 + n = tanda ke-n
const int SLOTS = MARKS + 2;

struct Times
{
    float at[SLOTS];  // saat sejak skrin keluar, tak pernah menurun
    float total;
    bool from_file;
};

bool Shown;     // skrin muat sedang dipapar
bool Counting;  // GTA dah mula mengira muatan ni
bool Joined;    // frame tanda terakhir dah dilukis
int Slot;       // tempat terakhir yang dicapai
int Tens;       // peratus GTA dalam log, setiap 10
Times Known, Now;
double Started, Reached, Drawn, Speed;
double SentAt;
float SentFrom;
int SentNext;
char Step[48];
std::atomic<bool> Left;

const char *file_name()
{
    return mc_samp_active() ? "mc_cache/loading_samp.txt" : "mc_cache/loading_gta.txt";
}

// Muatan pertama di telefon ni: anggaran (tempat, saat). Satu langkah panjang, "Setup vehicle info data": tekstur pertama menunggu shader
// siap disusun. Yang lain laju: log iPhone 13 Pro (24-25 Dis 2026) 4.5 saat, hampir semuanya menunggu gambar muat GTA sendiri, yang
// sekarang tak dilukis. GTA asal: dari Start Game, satu tempat lebih awal, dan cerita baru makan masa di hujung ("Start script").
void guess(Times &times, bool samp)
{
    static const float Samp[][2] = {{0, 0}, {1, .5f}, {64, 1.3f}, {65, 3}, {71, 3.5f}, {99, 4}, {127, 4.5f}, {139, 5}, {141, 5.6f}};
    static const float Story[][2] = {{0, 0}, {1, 0}, {63, .7f}, {64, 2.4f}, {70, 2.9f}, {98, 3.4f}, {126, 3.9f}, {139, 4.4f}, {140, 6.6f}, {141, 6.8f}};
    const float(*points)[2] = samp ? Samp : Story;
    int p = 0;
    for (int i = 0; i < SLOTS; i++)
    {
        while (i > points[p + 1][0])
            p++;
        const float *a = points[p], *b = points[p + 1];
        times.at[i] = a[1] + (b[1] - a[1]) * (i - a[0]) / (b[0] - a[0]);
    }
    times.total = samp ? 6 : 7.2f;
    times.from_file = false;
}

void read_times(Times &times)
{
    guess(times, mc_samp_active() != 0);
    FILE *f = fopen(file_name(), "r");
    if (!f)
        return;
    Times read;
    int slots = 0;
    bool ok = fscanf(f, "MALAYCITY loading times 1 %d %f", &slots, &read.total) == 2 && slots == SLOTS;
    float last = 0;
    for (int i = 0; ok && i < SLOTS; i++)
    {
        ok = fscanf(f, "%f", &read.at[i]) == 1 && read.at[i] >= last && read.at[i] <= read.total;
        last = read.at[i];
    }
    fclose(f);
    read.from_file = true;
    if (ok && read.total > .3f && read.total < 600)
        times = read;
}

void write_times(const Times &times)
{
    std::error_code ec;
    std::filesystem::create_directories("mc_cache", ec);
    FILE *f = fopen(file_name(), "w");
    if (!f)
        return;
    fprintf(f, "MALAYCITY loading times 1 %d %.2f\n", SLOTS, times.total);
    for (int i = 0; i < SLOTS; i++)
        fprintf(f, "%.2f%c", times.at[i], i % 20 == 19 || i == SLOTS - 1 ? '\n' : ' ');
    fclose(f);
}

void send(bool always)
{
    // tanda besar seterusnya: yang pertama cukup jauh dari sekarang
    int next = Slot;
    while (next < SLOTS && Known.at[next] - Known.at[Slot] < STEP_SECONDS)
        next++;
    const float here = Known.at[Slot], there = next < SLOTS ? Known.at[next] : Known.total;
    const float from = here / Known.total;
    const double now = MC_LOADING_CLOCK();
    const bool same = next == SentNext && from - SentFrom < .004f;
    const bool soon = now - SentAt < SEND_SECONDS && there - here < 2 * STEP_SECONDS;  // langkah panjang yang bermula mesti sampai
    if (!always && (same || soon))
        return;
    SentAt = now;
    SentFrom = from;
    SentNext = next;
    char json[96];
    snprintf(json, sizeof(json), "{\"p\":%.3f,\"to\":%.3f,\"in\":%.1f,\"samp\":%d}", from, there / Known.total, (there - here) * Speed,
             mc_samp_active() ? 1 : 0);
    mc_ui_send("ld", json);
}

void show()
{
    Shown = true;
    Counting = Joined = false;
    Slot = Tens = 0;
    Speed = 1;
    Step[0] = 0;
    Left = false;
    Started = Reached = Drawn = MC_LOADING_CLOCK();
    read_times(Known);
}

void hide(const char *json)
{
    Shown = Counting = false;
    mc_ui_send("ld", json);
}

void keep_name(const unsigned short *step)
{
    size_t n = 0;
    for (; step && step[n] && n < sizeof(Step) - 1; n++)
        Step[n] = step[n] < 127 ? (char)step[n] : '?';
    Step[n] = 0;
}
}  // namespace

extern "C" void mc_loading_begin(void)
{
    show();
    if (mc_samp_active())
        send(true);
    else  // GTA asal buka menu utamanya dalam beberapa saat, tanpa mengira apa-apa
        mc_ui_send("ld", "{\"p\":0.000,\"to\":0.600,\"in\":3.0,\"samp\":0}");
}

extern "C" int mc_loading_progress(float percent, const unsigned short *step)
{
    const bool first = !Shown || !Counting;
    if (!Shown)
        show();
    const double now = MC_LOADING_CLOCK();
    const float time = (float)(now - Started);
    const int mark = percent > 0 ? std::min(MARKS, (int)(percent * MARKS / 99.999f + .5f)) : 0;
    if (first || 1 + mark > Slot)
    {
        if (!first && now - Reached > LONG_STEP)
            mc_log("loading screen: %.1f s for mark %d of %d%s%s", now - Reached, Slot, MARKS + 1, Step[0] ? ", " : "", Step);
        for (int i = first ? 1 : Slot + 1; i <= 1 + mark; i++)
            Now.at[i] = time;
        Now.at[0] = 0;
        Counting = true;
        Slot = 1 + mark;
        Reached = now;
        // telefon panas atau storan sejuk: langkah seterusnya dijangka selambat yang dah lepas
        if (!Left && Known.at[Slot] > 1)
            Speed = std::min(3., std::max(.4, (double)time / Known.at[Slot]));
        send(first);
        if ((int)percent / 10 > Tens)
        {
            Tens = (int)percent / 10;
            mc_log("loading screen: %d%% after %.1f s", std::min(Tens, 10) * 10, time);
        }
    }
    keep_name(step);
    if (mark == MARKS && !Joined)
        Joined = true;
    else if (now - Started < FIRST_FRAME || now - Drawn < FRAME_SECONDS)
        return 1;
    Drawn = now;
    return 0;
}

extern "C" int mc_loading_own(void)
{
    return Shown;
}

extern "C" void mc_loading_end(void)
{
    if (!Shown || !Counting)
        return;
    const int samp = mc_samp_active();
    Now.total = (float)(MC_LOADING_CLOCK() - Started);
    mc_log("loading screen: game loaded in %.1f s (expected %.1f s%s), %d of %d marks%s", Now.total, Known.total,
           Known.from_file ? "" : ", first time", Slot, MARKS + 1, samp ? ", waiting for the server" : "");
    if (!Left && Slot > MARKS / 2)
    {
        for (int i = Slot + 1; i < SLOTS; i++)
            Now.at[i] = Now.total;
        // satu muatan yang pelik tak menukar semuanya: dua pertiga yang baru, satu pertiga yang lama
        if (Known.from_file)
        {
            for (int i = 0; i < SLOTS; i++)
                Now.at[i] += (Known.at[i] - Now.at[i]) / 3;
            Now.total += (Known.total - Now.total) / 3;
        }
        write_times(Now);
    }
    hide(samp ? "{\"wait\":1}" : "{\"off\":1}");
}

extern "C" void mc_loading_menu(void)
{
    if (Shown && !Counting)
        hide("{\"off\":1}");
}

extern "C" void mc_loading_left(void)
{
    Left = true;
}
