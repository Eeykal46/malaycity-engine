// C++, source/samp/core/chat_log.cpp, semua platform (tiada kod GTA)
#include "chat_log.h"

#include "mc_samp.h"
#include "text.h"

#include <cstdio>
#include <ctime>
#include <string>

namespace mcsamp
{
namespace
{
constexpr long MaxBytes = 16L * 1024 * 1024;  // server yang banjirkan chat tak boleh penuhkan telefon
}

void chat_log_line(const char *name, const char *text)
{
    static FILE *file;
    static bool tried;
    if (!tried)
    {
        tried = true;
        char path[1024];
        file = mc_samp_platform_data_path("SAMP/chatlog.txt", path, sizeof(path)) ? fopen(path, "w") : nullptr;
        if (!file)
            mc_samp_log("chatlog.txt: cannot be written");
    }
    if (!file || !text)
        return;
    char stamp[16] = "";
    const time_t now = time(nullptr);
    if (const tm *t = localtime(&now))
        strftime(stamp, sizeof(stamp), "[%H:%M:%S]", t);
    std::string line = utf8_cp1252(text, 512);
    for (char &c : line)
        if ((unsigned char)c < 32)
            c = ' ';
    if (name)
        fprintf(file, "%s <%s> %s\r\n", stamp, utf8_cp1252(name, 64).c_str(), line.c_str());
    else
        fprintf(file, "%s %s\r\n", stamp, line.c_str());
    fflush(file);  // app boleh dimatikan bila-bila
    if (ftell(file) > MaxBytes)
    {
        mc_samp_log("chatlog.txt: %ld MB, stopped", MaxBytes >> 20);
        fclose(file);
        file = nullptr;
    }
}
}  // namespace mcsamp
