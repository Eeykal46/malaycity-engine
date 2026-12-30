// C++17, tools/pc/lan_check.cpp, Windows: carian server SA-MP dalam rangkaian yang sama (source/samp/core/lan_search.cpp sebenar) lawan server
// palsu lan_check.py. Cetak apa yang dijumpai.
//   lan_check.exe <port>
#include "lan_search.h"
#include "mc_samp.h"

#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <thread>

extern "C" void mc_samp_log(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    printf("\n");
    fflush(stdout);
}

int main(int count, char **arg)
{
    if (count < 2)
        return 2;
    mcsamp::lan_search_start(atoi(arg[1]));
    for (int i = 0; i < 200; i++)
    {
        mcsamp::LanServer s;
        if (mcsamp::lan_search_result(s))
        {
            printf("found %s:%d \"%s\" \"%s\" %d/%d password %d\n", s.ip, s.port, s.name, s.gamemode, s.players, s.max_players, (int)s.password);
            return 0;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    char status[200];
    mcsamp::lan_search_status(status, sizeof(status));
    printf("nothing found: %s\n", status);
    return 1;
}
