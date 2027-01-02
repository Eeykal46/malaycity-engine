// C++17, source/malaycity/cef/questions.cpp, semua platform. Lihat questions.h.
#include "questions.h"

#include "mc_samp.h"
#include "mc_web.h"
#include "script.h"

#include <algorithm>
#include <deque>
#include <map>

namespace
{
using namespace malaycity;

struct Question
{
    int page;
    std::string site;
};
std::deque<Question> Waiting;  // yang pertama sedang ditanya
std::map<std::string, bool> Answers;

// "https://malaycity.com/" -> "malaycity.com"
std::string short_name(const std::string &site)
{
    const size_t start = site.find("://");
    std::string name = start == std::string::npos ? site : site.substr(start + 3);
    while (!name.empty() && name.back() == '/')
        name.pop_back();
    return name;
}

void show()
{
    mc_ui_send("web_ask", Waiting.empty() ? "null" : ("{\"site\":" + script_text(short_name(Waiting.front().site)) + "}").c_str());
}

void answer(int page, bool yes)
{
    mc_web_command(MC_WEB_ANSWER, page, yes, nullptr);
}
}  // namespace

namespace malaycity
{
void page_asks(int page, const std::string &what, const std::string &site)
{
    const auto known = Answers.find(site);
    if (what != "microphone" || known != Answers.end())
        return answer(page, what == "microphone" && known->second);
    if (std::any_of(Waiting.begin(), Waiting.end(), [&](const Question &q) { return q.page == page && q.site == site; }))
        return;
    Waiting.push_back({page, site});
    if (Waiting.size() == 1)
        show();
}

void page_asks_no_more(int page)
{
    if (Waiting.empty())
        return;
    const bool on_screen = Waiting.front().page == page;
    Waiting.erase(std::remove_if(Waiting.begin(), Waiting.end(), [&](const Question &q) { return q.page == page; }), Waiting.end());
    if (on_screen)
        show();
}

bool questions_ui(const std::string &event, const std::string &args)
{
    if (event == "ready" && !Waiting.empty())
        show();  // halaman mcui baru
    if (event != "web_ask")
        return false;
    if (Waiting.empty())
        return true;
    const std::string site = Waiting.front().site;
    const bool yes = args.find('1') != std::string::npos;
    mc_samp_log("cef: %.100s may%s use the microphone", site.c_str(), yes ? "" : " not");
    Answers[site] = yes;
    std::deque<Question> others;
    for (const Question &q : Waiting)
        q.site == site ? answer(q.page, yes) : others.push_back(q);
    Waiting.swap(others);
    show();
    return true;
}
}  // namespace malaycity
