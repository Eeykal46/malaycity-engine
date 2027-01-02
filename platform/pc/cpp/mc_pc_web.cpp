// C++17, platform/pc/cpp/mc_pc_web.cpp, Windows (PC). Jambatan antara sistem cef (source/malaycity, mc_web.h) dan halaman WebView2
// (platform/pc/webview/web_pages.cpp). Arahan datang dari thread game; WebView2 hanya menerima thread tetingkap, jadi ia beratur di sini.
#include "mc_pc_web.h"

#include "mc_pc.h"
#include "mc_system.h"
#include "mc_web.h"

#include <cstdio>
#include <mutex>
#include <string>
#include <vector>

namespace
{
struct Order
{
    int command, page, value;
    std::string text;
};
std::mutex Lock;
std::vector<Order> Orders;  // dari thread game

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

void obey(const Order &o)
{
    mcpc::WebPages *const all = pages();
    if (!all)
    {
        if (o.command == MC_WEB_OPEN || o.command == MC_WEB_LOAD)
            mc_web_loaded(o.page, 0);
        return;
    }
    switch (o.command)
    {
    case MC_WEB_OPEN: all->open(o.page, o.text); break;
    case MC_WEB_CLOSE: all->close(o.page); break;
    case MC_WEB_LOAD: all->load(o.page, o.text); break;
    case MC_WEB_SHOW: all->show(o.page, o.value != 0); break;
    case MC_WEB_FOCUS: all->focus(o.page, o.value != 0); break;
    case MC_WEB_SCRIPT: all->script(o.page, o.text); break;
    case MC_WEB_SHOW_ALL: all->show_all(o.value != 0); break;
    case MC_WEB_TOOLS: all->tools(o.page, o.value != 0); break;
    case MC_WEB_ANSWER: all->answer(o.page, o.value != 0); break;
    }
}
}  // namespace

extern "C" void mc_web_command(int command, int page, int value, const char *text)
{
    const std::lock_guard<std::mutex> hold(Lock);
    Orders.push_back(Order{command, page, value, text ? text : ""});
}

void mc_pc_web_frame()
{
    std::vector<Order> now;
    {
        const std::lock_guard<std::mutex> hold(Lock);
        now.swap(Orders);
    }
    for (const Order &o : now)
        obey(o);
}
