// C++17, tools/cef_check/pipe_web.cpp, Linux. Platform palsu untuk halaman (source/malaycity/include/mc_web.h): setiap arahan ditulis ke stdout
// dan jawapan dibaca dari stdin, jadi server_check.py boleh memapar halaman dalam Chromium sebenar.
//   ke server_check.py:  WEB <arahan> <halaman> <nilai> <teks heksadesimal>
//   dari server_check.py: loaded <halaman> <status>      said <halaman> <teks heksadesimal>      key <kod kekunci> <huruf> <turun>
#include "mc_samp.h"
#include "mc_web.h"

#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>

namespace
{
std::string from_hex(const std::string &hex)
{
    std::string out;
    for (size_t i = 0; i + 1 < hex.size(); i += 2)
        out += (char)strtol(hex.substr(i, 2).c_str(), nullptr, 16);
    return out;
}

void read_answers()
{
    for (std::string line; std::getline(std::cin, line);)
    {
        std::istringstream in(line);
        std::string what, rest;
        int page = 0;
        in >> what >> page >> rest;
        if (what == "loaded")
            mc_web_loaded(page, atoi(rest.c_str()));
        else if (what == "said")
            mc_web_said(page, from_hex(rest).c_str());
        else if (what == "key")
        {
            int down = 0;
            in >> down;
            mc_samp_keyboard(page, atoi(rest.c_str()), 0, down, 0);
        }
    }
    std::_Exit(3);  // server_check.py sudah tamat
}
}  // namespace

extern "C" void mc_web_command(int command, int page, int value, const char *text)
{
    static std::thread reader(read_answers);
    static const char *const names[] = {"?", "open", "close", "load", "show", "focus", "script", "show_all", "tools", "answer"};
    std::string hex;
    for (const char *c = text ? text : ""; *c; ++c)
    {
        char part[3];
        snprintf(part, sizeof(part), "%02x", (unsigned)(unsigned char)*c);
        hex += part;
    }
    printf("WEB %s %d %d %s\n", names[command], page, value, hex.c_str());
    fflush(stdout);
}
