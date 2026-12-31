// C++17, tools/pc/ui_proof/ui_proof.cpp, Windows (CI: pc_ui.yml). Bukan sebahagian daripada malaycity.exe.
// Bukti lapisan UI PC (platform/pc/webview) tanpa game dan tanpa data: tetingkap SDL2 + ANGLE dengan dua thread macam game (tetingkap + acara,
// lukisan), gambar bergerak ganti dunia, dan halaman web lutsinar di atasnya. Dipandu oleh tools/pc/ui_check.py: arahan sebaris masuk lewat
// stdin, jawapan keluar lewat stdout.
//   ui_proof.exe <folder halaman> <halaman pertama> <folder tulis WebView2> [lebar tinggi]
#include "web_layer.h"
#include "web_picture.h"

#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <SDL.h>
#include <SDL_syswm.h>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdarg>
#include <cstdio>
#include <deque>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

namespace
{
using Clock = std::chrono::steady_clock;
const Clock::time_point Start = Clock::now();

SDL_Window *Window;
SDL_GLContext Context;
HWND Handle;
double Scale = 1;
mcpc::WebLayer Page;
std::mutex Say;

void say(const char *format, ...) __attribute__((format(printf, 1, 2)));
void say(const char *format, ...)
{
    const std::lock_guard<std::mutex> lock(Say);
    printf("%8.3f ", std::chrono::duration<double>(Clock::now() - Start).count());
    va_list args;
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    putchar('\n');
    fflush(stdout);
}

// ---- thread lukisan

struct Picture  // yang thread tetingkap minta daripada thread lukisan
{
    std::atomic<int> width{0}, height{0};
    std::atomic<bool> show{true}, frozen{false}, quit{false};
    std::atomic<IInspectable *> item{nullptr};
    std::atomic<unsigned> frames{0};
    std::mutex lock;
    std::condition_variable drawn;
    std::vector<unsigned char> background;  // gambar BMP 24-bit ganti dunia, BGR, baris bawah dulu
    int background_w = 0, background_h = 0;
    bool background_new = false;
    std::deque<std::string> shots;        // fail BMP
    int ask_x = -1, ask_y = -1;           // satu titik
    unsigned char colour[4] = {0, 0, 0, 0};
    unsigned asked = 0, answered = 0;
    bool numbers = false;
    mcpc::WebPicture::Numbers result = {0, 0, 0, 0};
} Draw;

void put32(std::vector<unsigned char> &out, unsigned value)
{
    for (int i = 0; i < 4; ++i)
        out.push_back((unsigned char)(value >> (8 * i)));
}

void write_bmp(const std::string &file, int w, int h)
{
    std::vector<unsigned char> pixels((size_t)w * (size_t)h * 4);
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    const size_t row = ((size_t)w * 3 + 3) & ~(size_t)3;
    std::vector<unsigned char> out = {'B', 'M'};
    put32(out, (unsigned)(54 + row * (size_t)h));
    put32(out, 0);
    put32(out, 54);
    put32(out, 40);
    put32(out, (unsigned)w);
    put32(out, (unsigned)h);
    put32(out, 1 | (24 << 16));
    for (int i = 0; i < 6; ++i)
        put32(out, 0);
    out.resize(54 + row * (size_t)h);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
            for (int c = 0; c < 3; ++c)
                out[54 + row * (size_t)y + (size_t)x * 3 + (size_t)c] = pixels[((size_t)y * (size_t)w + (size_t)x) * 4 + (size_t)(2 - c)];
    FILE *f = fopen(file.c_str(), "wb");
    if (f)
    {
        fwrite(out.data(), 1, out.size(), f);
        fclose(f);
    }
    say("SHOT %s %d %d %s", file.c_str(), w, h, f ? "written" : "FAILED");
}

class World  // kiri: satu warna yang diketahui. Kanan: jalur bergerak. Atau satu gambar penuh
{
public:
    void draw(int w, int h, double seconds)
    {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, w, h);
        glDisable(GL_SCISSOR_TEST);
        {
            const std::lock_guard<std::mutex> lock(Draw.lock);
            if (Draw.background_new)
                take_background();
        }
        if (texture_)
            return draw_background();
        glClearColor(40 / 255.f, 120 / 255.f, 200 / 255.f, 1);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glEnable(GL_SCISSOR_TEST);
        const int step = w / 16, shift = (int)(seconds * w / 4) % (2 * step);
        for (int x = w / 2 - 2 * step + shift; x < w; x += 2 * step)
        {
            const int left = SDL_max(x, w / 2), right = SDL_min(x + step, w);
            if (right <= left)
                continue;
            glScissor(left, 0, right - left, h);
            glClearColor(.12f, .16f, .2f, 1);
            glClear(GL_COLOR_BUFFER_BIT);
        }
        glDisable(GL_SCISSOR_TEST);
    }

private:
    GLuint texture_ = 0, program_ = 0;

    static GLuint shader(GLenum kind, const char *text)
    {
        const GLuint s = glCreateShader(kind);
        glShaderSource(s, 1, &text, nullptr);
        glCompileShader(s);
        return s;
    }

    void take_background()
    {
        Draw.background_new = false;
        if (!program_)
        {
            program_ = glCreateProgram();
            glAttachShader(program_, shader(GL_VERTEX_SHADER, "attribute vec2 at;varying vec2 uv;void main(){uv=at*.5+.5;gl_Position=vec4(at,0.,1.);}"));
            glAttachShader(program_, shader(GL_FRAGMENT_SHADER, "precision mediump float;varying vec2 uv;uniform sampler2D t;"
                                                                "void main(){gl_FragColor=vec4(texture2D(t,uv).bgr,1.);}"));
            glBindAttribLocation(program_, 0, "at");
            glLinkProgram(program_);
            glGenTextures(1, &texture_);
        }
        glBindTexture(GL_TEXTURE_2D, texture_);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, Draw.background_w, Draw.background_h, 0, GL_RGB, GL_UNSIGNED_BYTE, Draw.background.data());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }

    void draw_background()
    {
        static const GLfloat at[] = {-1, -1, 1, -1, -1, 1, 1, 1};
        glDisable(GL_BLEND);
        glUseProgram(program_);
        glBindTexture(GL_TEXTURE_2D, texture_);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, at);
        glEnableVertexAttribArray(0);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    }
};

void drawing()
{
    SDL_GL_MakeCurrent(Window, Context);
    say("GL %s", (const char *)glGetString(GL_RENDERER));
    const int interval = SDL_GL_SetSwapInterval(1);
    say("vsync %s", interval ? SDL_GetError() : "on");
    mcpc::WebPicture page([](const char *text) { say("LOG %s", text); });
    World world;
    bool first = false;
    while (!Draw.quit)
    {
        if (Draw.frozen)  // game yang sedang memuat tak menghantar frame
        {
            SDL_Delay(2);
            continue;
        }
        const int w = Draw.width, h = Draw.height;
        world.draw(w, h, std::chrono::duration<double>(Clock::now() - Start).count());
        const bool there = Draw.show && page.draw(Draw.item, w, h);
        if (there && !first)
        {
            first = true;
            say("PAGE IN THE PICTURE");
        }
        std::string shot;
        {
            const std::lock_guard<std::mutex> lock(Draw.lock);
            if (Draw.asked != Draw.answered)
            {
                glReadPixels(Draw.ask_x, h - 1 - Draw.ask_y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, Draw.colour);
                Draw.answered = Draw.asked;
            }
            if (Draw.numbers)
            {
                Draw.result = page.numbers();
                Draw.numbers = false;
            }
            if (!Draw.shots.empty())
            {
                shot = Draw.shots.front();
                Draw.shots.pop_front();
            }
        }
        Draw.drawn.notify_all();
        if (!shot.empty())
            write_bmp(shot, w, h);
        const GLenum error = glGetError();
        if (error)
            say("GL ERROR %#x", error);
        SDL_GL_SwapWindow(Window);
        Draw.frames++;
    }
    page.close();
    SDL_GL_MakeCurrent(Window, nullptr);
}

void ask_pixel(int x, int y, unsigned char *out)
{
    std::unique_lock<std::mutex> lock(Draw.lock);
    Draw.ask_x = x;
    Draw.ask_y = y;
    const unsigned mine = ++Draw.asked;
    Draw.drawn.wait_for(lock, std::chrono::seconds(5), [&] { return Draw.answered >= mine; });
    memcpy(out, Draw.colour, 3);
}

mcpc::WebPicture::Numbers ask_numbers()
{
    std::unique_lock<std::mutex> lock(Draw.lock);
    Draw.numbers = true;
    Draw.drawn.wait_for(lock, std::chrono::seconds(5), [] { return !Draw.numbers; });
    return Draw.result;
}

bool read_background(const std::string &file)
{
    FILE *f = fopen(file.c_str(), "rb");
    if (!f)
        return false;
    unsigned char head[54];
    const bool good = fread(head, 1, 54, f) == 54 && head[0] == 'B' && head[28] == 24;
    if (good)
    {
        const std::lock_guard<std::mutex> lock(Draw.lock);
        memcpy(&Draw.background_w, head + 18, 4);
        memcpy(&Draw.background_h, head + 22, 4);
        Draw.background.resize((((size_t)Draw.background_w * 3 + 3) & ~(size_t)3) * (size_t)Draw.background_h);
        Draw.background_new = fread(Draw.background.data(), 1, Draw.background.size(), f) == Draw.background.size();
    }
    fclose(f);
    return good;
}

// ---- arahan

std::mutex OrderLock;
std::deque<std::string> Orders;

void read_orders()
{
    char line[4096];
    while (fgets(line, sizeof(line), stdin))
    {
        std::string text = line;
        while (!text.empty() && (text.back() == '\n' || text.back() == '\r'))
            text.pop_back();
        const std::lock_guard<std::mutex> lock(OrderLock);
        Orders.push_back(text);
    }
}

void pump(double seconds);

// Dari skrip menukar warna satu kotak sampai warna tu ada dalam gambar game
void latency(int times, int x, int y)
{
    double sum = 0, worst = 0;
    int seen = 0;
    for (int i = 0; i < times; ++i)
    {
        const bool white = i % 2 == 0;
        const Clock::time_point from = Clock::now();
        Page.script(white ? "flip(1)" : "flip(0)");
        for (;;)
        {
            pump(0);
            unsigned char c[3];
            ask_pixel(x, y, c);
            const double ms = std::chrono::duration<double, std::milli>(Clock::now() - from).count();
            if ((c[0] > 128) == white)
            {
                sum += ms;
                worst = SDL_max(worst, ms);
                seen++;
                break;
            }
            if (ms > 3000)
                break;
        }
        pump(.05);
    }
    say("LATENCY seen %d of %d, average %.1f ms, worst %.1f ms", seen, times, seen ? sum / seen : 0, worst);
}

void speed(double seconds)
{
    ask_numbers();
    const unsigned before = Draw.frames;
    const Clock::time_point from = Clock::now();
    pump(seconds);
    const double took = std::chrono::duration<double>(Clock::now() - from).count();
    const unsigned frames = Draw.frames - before;
    const mcpc::WebPicture::Numbers n = ask_numbers();
    say("SPEED %.1f frames/s, %.1f page pictures/s, take %.3f ms, draw %.3f ms per frame", frames / took, n.pictures / took, n.take_ms, n.draw_ms);
}

bool obey(const std::string &order)  // false = tamat
{
    std::istringstream in(order);
    std::string what;
    in >> what;
    if (what == "quit")
        return false;
    if (what == "shot")
    {
        std::string file;
        in >> file;
        const std::lock_guard<std::mutex> lock(Draw.lock);
        Draw.shots.push_back(file);
    }
    else if (what == "pixel")
    {
        int x = 0, y = 0;
        unsigned char c[3] = {0, 0, 0};
        in >> x >> y;
        ask_pixel(x, y, c);
        say("PIXEL %d %d = %d %d %d", x, y, c[0], c[1], c[2]);
    }
    else if (what == "size")
    {
        int w = 0, h = 0;
        in >> w >> h;
        SDL_SetWindowSize(Window, w, h);
    }
    else if (what == "scale")
    {
        in >> Scale;
        Page.resize(Draw.width, Draw.height, Scale);
    }
    else if (what == "script")
        Page.script(order.substr(7));
    else if (what == "send")
    {
        std::string event, json;
        in >> event;
        std::getline(in, json);
        Page.send(event.c_str(), json.c_str());
    }
    else if (what == "open")
    {
        std::string page;
        in >> page;
        Page.open(page);
    }
    else if (what == "keyboard")
    {
        std::string who;
        in >> who;
        Page.keyboard(who == "page");
    }
    else if (what == "top" || what == "show")
    {
        int on = 0;
        in >> on;
        if (what == "top")
            Page.on_top(on != 0);
        else
            Draw.show = on != 0;
        say("%s %d", what.c_str(), on);
    }
    else if (what == "freeze")  // macam GTA memuat: thread tetingkap dan lukisan sama-sama berhenti
    {
        int ms = 0;
        in >> ms;
        Draw.frozen = true;
        SDL_Delay(50);
        const unsigned before = Draw.frames;
        say("FROZEN");
        SDL_Delay((Uint32)ms);
        say("THAWED, %u game frames meanwhile", Draw.frames - before);
        Draw.frozen = false;
    }
    else if (what == "background")
    {
        std::string file;
        in >> file;
        say("BACKGROUND %s", read_background(file) ? "read" : "FAILED");
    }
    else if (what == "latency")
    {
        int times = 20, x = 0, y = 0;
        in >> times >> x >> y;
        latency(times, x, y);
    }
    else if (what == "speed")
    {
        double seconds = 5;
        in >> seconds;
        speed(seconds);
    }
    else
        say("UNKNOWN ORDER %s", order.c_str());
    return true;
}

// ---- thread tetingkap

const char *owner(int x, int y)
{
    return Page.takes(x, y) ? "PAGE" : "GAME";
}

unsigned mouse_keys()
{
    const Uint32 b = SDL_GetMouseState(nullptr, nullptr);
    return (b & SDL_BUTTON_LMASK ? MK_LBUTTON : 0u) | (b & SDL_BUTTON_RMASK ? MK_RBUTTON : 0u) | (b & SDL_BUTTON_MMASK ? MK_MBUTTON : 0u);
}

bool PageHasMouse;

bool event(const SDL_Event &e)  // false = tamat
{
    switch (e.type)
    {
    case SDL_QUIT:
        say("WINDOW CLOSED");
        return false;
    case SDL_WINDOWEVENT:
        if (e.window.event == SDL_WINDOWEVENT_SIZE_CHANGED)
        {
            Draw.width = e.window.data1;
            Draw.height = e.window.data2;
            Page.resize(e.window.data1, e.window.data2, Scale);
            Draw.item = Page.capture_item();
            say("SIZE %d %d", e.window.data1, e.window.data2);
        }
        else if (e.window.event == SDL_WINDOWEVENT_FOCUS_LOST || e.window.event == SDL_WINDOWEVENT_FOCUS_GAINED)
            say("GAME FOCUS %s", e.window.event == SDL_WINDOWEVENT_FOCUS_GAINED ? "gained" : "lost");
        break;
    case SDL_MOUSEMOTION:
        if (Page.takes(e.motion.x, e.motion.y))
        {
            Page.mouse(WM_MOUSEMOVE, mouse_keys(), 0, e.motion.x, e.motion.y);
            PageHasMouse = true;
        }
        else if (PageHasMouse)
        {
            Page.mouse(WM_MOUSELEAVE, 0, 0, 0, 0);
            PageHasMouse = false;
        }
        break;
    case SDL_MOUSEBUTTONDOWN:
    case SDL_MOUSEBUTTONUP:
    {
        const bool down = e.type == SDL_MOUSEBUTTONDOWN;
        const char *who = owner(e.button.x, e.button.y);
        say("%s MOUSE %s %d at %d %d", who, down ? "down" : "up", e.button.button, e.button.x, e.button.y);
        if (*who == 'P' && e.button.button == SDL_BUTTON_LEFT)
            Page.mouse(down ? WM_LBUTTONDOWN : WM_LBUTTONUP, mouse_keys(), 0, e.button.x, e.button.y);
        break;
    }
    case SDL_MOUSEWHEEL:
    {
        int x, y;
        SDL_GetMouseState(&x, &y);
        say("%s WHEEL %d", owner(x, y), e.wheel.y);
        if (Page.takes(x, y))
            Page.mouse(WM_MOUSEWHEEL, mouse_keys(), (unsigned)(e.wheel.y * WHEEL_DELTA), x, y);
        break;
    }
    case SDL_KEYDOWN:
        if (!e.key.repeat)
            say("GAME KEY %s", SDL_GetKeyName(e.key.keysym.sym));
        break;
    }
    return true;
}

bool Running = true;

void pump(double seconds)
{
    const Clock::time_point until = Clock::now() + std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(seconds));
    do
    {
        SDL_Event e;
        while (SDL_PollEvent(&e))
            if (!event(e))
                Running = false;
        if (seconds > 0)
            SDL_Delay(1);
    } while (Running && Clock::now() < until);
}
}  // namespace

int main(int argc, char **argv)
{
    if (argc < 4)
        return 2;
    const std::string version = mcpc::WebLayer::runtime_version();
    say("WebView2 %s", version.empty() ? "is not installed" : version.c_str());

    // cara game membuka halaman, satu-satu: pads audio = subsistem SDL; swap = satu gambar dari thread ni; top = halaman atas tetingkap dari
    // awal; wait = tunggu macam mc_pc_ui_open, dan lukisan bermula selepas halaman siap
    const auto like_game = [&](const char *what) {
        for (int i = 6; i < argc; ++i)
            if (!strcmp(argv[i], what))
                return true;
        return false;
    };
    SDL_SetHint(SDL_HINT_OPENGL_ES_DRIVER, "1");
    if (SDL_Init(SDL_INIT_VIDEO | (like_game("pads") ? SDL_INIT_GAMECONTROLLER : 0) | (like_game("audio") ? SDL_INIT_AUDIO : 0)) != 0)
    {
        say("SDL: %s", SDL_GetError());
        return 3;
    }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    const int w = argc > 5 ? atoi(argv[4]) : 960, h = argc > 5 ? atoi(argv[5]) : 540;
    Window = SDL_CreateWindow("MALAYCITY UI proof", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, h, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    Context = Window ? SDL_GL_CreateContext(Window) : nullptr;
    if (!Context)
    {
        say("window: %s", SDL_GetError());
        return 3;
    }
    if (like_game("swap"))
    {
        SDL_GL_SetSwapInterval(1);
        glClearColor(0, 0, 0, 1);
        glClear(GL_COLOR_BUFFER_BIT);
        SDL_GL_SwapWindow(Window);
    }
    else
        SDL_GL_MakeCurrent(Window, nullptr);
    SDL_SysWMinfo info;
    SDL_VERSION(&info.version);
    SDL_GetWindowWMInfo(Window, &info);
    Handle = info.info.win.window;
    Draw.width = w;
    Draw.height = h;

    mcpc::WebLayer::Setup setup;
    setup.window = Handle;
    setup.width = w;
    setup.height = h;
    setup.pages = argv[1];
    setup.first = argv[2];
    setup.browser_files = argv[3];
    setup.log = [](const char *text) { say("LOG %s", text); };
    setup.receive = [](const std::string &event_name, const std::string &json) { say("FROM PAGE %s %.300s", event_name.c_str(), json.c_str()); };
    setup.modal = [](bool on) { say("PANEL %d", on); };
    static bool arrived;
    setup.ready = [](bool good) {
        Draw.item = Page.capture_item();
        arrived = true;
        say(good ? "READY" : "NO PAGE");
    };
    if (like_game("top"))
        Page.on_top(true);
    const bool started = Page.start(setup);
    say("START %s", started ? "good" : "FAILED");
    for (const DWORD begin = GetTickCount(); like_game("wait") && !arrived && GetTickCount() - begin < 25000;)
    {
        const DWORD now = GetTickCount();
        SDL_PumpEvents();
        if (GetTickCount() - now > 200)
            say("ONE MESSAGE TOOK %lu ms", GetTickCount() - now);
        MsgWaitForMultipleObjects(0, nullptr, FALSE, 10, QS_ALLINPUT);
    }
    SDL_GL_MakeCurrent(Window, nullptr);

    std::thread painter(drawing);
    std::thread(read_orders).detach();
    while (Running)
    {
        std::string order;
        {
            const std::lock_guard<std::mutex> lock(OrderLock);
            if (!Orders.empty())
            {
                order = Orders.front();
                Orders.pop_front();
            }
        }
        if (!order.empty() && !obey(order))
            break;
        pump(.002);
    }
    Draw.quit = true;
    painter.join();
    Page.stop();
    say("END");
    fflush(stdout);
    ExitProcess(0);
}
