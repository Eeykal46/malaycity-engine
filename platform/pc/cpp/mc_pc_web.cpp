// C++17, platform/pc/cpp/mc_pc_web.cpp, Windows (PC). Jambatan antara sistem cef (source/malaycity, mc_web.h) dan halaman WebView2
// (platform/pc/webview/web_pages.cpp). Thread game ialah thread tetingkap, jadi arahan terus dijalankan.
#include "mc_pc_web.h"

#include "mc_pc.h"
#include "mc_system.h"
#include "mc_web.h"

#include <cstdio>

namespace
{
std::string page_script()
{
    std::string out;
    FILE *file = fopen((std::string(mc_pc_assets_folder()) + "cef/cef.js").c_str(), "rb");
    if (!file)
    {
        mc_log("cef: assets/cef/cef.js is missing");
        return out;
    }
    char part[4096];
    for (size_t n; (n = fread(part, 1, sizeof(part), file)) > 0;)
        out.append(part, n);
    fclose(file);
    return out;
}

mcpc::WebPages *pages()
{
    static mcpc::WebPages *made;
    if (made)
        return made;
    mcpc::WebPages::Setup setup;
    setup.script = page_script();
    setup.loaded = mc_web_loaded;
    setup.said = [](int page, const std::string &message) { mc_web_said(page, message.c_str()); };
    return made = mc_pc_ui_pages(setup);
}
}  // namespace

extern "C" void mc_web_command(int command, int page, int value, const char *text)
{
    mcpc::WebPages *const all = pages();
    if (!all)
    {
        if (command == MC_WEB_OPEN || command == MC_WEB_LOAD)
            mc_web_loaded(page, 0);
        return;
    }
    switch (command)
    {
    case MC_WEB_OPEN: all->open(page, text); break;
    case MC_WEB_CLOSE: all->close(page); break;
    case MC_WEB_LOAD: all->load(page, text); break;
    case MC_WEB_SHOW: all->show(page, value != 0); break;
    case MC_WEB_FOCUS: all->focus(page, value != 0); break;
    case MC_WEB_SCRIPT: all->script(page, text); break;
    case MC_WEB_SHOW_ALL: all->show_all(value != 0); break;
    }
}
