// C++14, tools/pc/ui_proof/edges_proof.cpp, Windows (CI: pc_ui.yml, ANGLE) dan Linux (Mesa). Bukan sebahagian daripada malaycity.exe.
// source/graphics/smooth_edges.cpp yang SEBENAR dengan enjin palsu yang membuat dan memilih gambar dalaman macam RQES2Texture.cpp. Segi tiga
// condong dilukis, kemudian piksel dibaca balik: tepinya mesti ada warna antara dua warna, dan bahagian dalamnya tak berubah.
//   Linux: g++ -std=gnu++14 -DMC_PC_CONTROLS -Isource/graphics tools/pc/ui_proof/edges_proof.cpp source/graphics/smooth_edges.cpp -lEGL -lGLESv2
// Keluar = bilangan ujian yang gagal.
#include "../../../source/controls/pc_options.h"
#include "../../../source/graphics/smooth_edges.h"

#include <EGL/egl.h>
#include <GLES2/gl2.h>

#include <cstdarg>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

int renderWidth, renderHeight;  // EmuRenderTarget.cpp

namespace
{
McPcOptions Options;
std::string Log;
int Failed;

void check(bool good, const char *format, ...)
{
    char text[300];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    printf("%s %s\n", good ? "PASS" : "FAIL", text);
    Failed += !good;
}

struct Target  // ES2RenderTarget
{
    GLuint frame, depth, texture;
    int width, height;
};

Target make(int width, int height, const Target *shared, bool world = true)
{
    if (world && !shared)
        renderWidth = width, renderHeight = height;
    Target t = {0, 0, 0, width, height};
    GLint before;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &before);
    if (!shared)
    {
        glGenRenderbuffers(1, &t.depth);
        glBindRenderbuffer(GL_RENDERBUFFER, t.depth);
        glRenderbufferStorage(GL_RENDERBUFFER, 0x81A6, width, height);  // GL_DEPTH_COMPONENT24_OES
    }
    glGenFramebuffers(1, &t.frame);
    glBindFramebuffer(GL_FRAMEBUFFER, t.frame);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, shared ? shared->depth : t.depth);
    glGenTextures(1, &t.texture);
    glBindTexture(GL_TEXTURE_2D, t.texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t.texture, 0);
    glClear(GL_COLOR_BUFFER_BIT);
    mc_target_made(t.frame, shared ? shared->frame : 0, t.depth, width, height, false);
    glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)before);
    return t;
}

void select(const Target *t)
{
    glBindFramebuffer(GL_FRAMEBUFFER, t ? t->frame : 0);
    glViewport(0, 0, t ? t->width : 64, t ? t->height : 64);
    mc_target_selected(t ? t->frame : 0);
}

void drop(Target &t)
{
    glDeleteTextures(1, &t.texture);
    mc_target_gone(t.frame);
    glDeleteFramebuffers(1, &t.frame);
    glDeleteRenderbuffers(1, &t.depth);
    t = Target();
}

GLuint shader(GLenum kind, const char *text)
{
    const GLuint s = glCreateShader(kind);
    glShaderSource(s, 1, &text, NULL);
    glCompileShader(s);
    return s;
}

void triangle(float z, float r, float g, float b, float left = -0.9f)  // tepi kanan condong
{
    static GLuint program, color;
    if (!program)
    {
        program = glCreateProgram();
        glAttachShader(program, shader(GL_VERTEX_SHADER, "attribute vec3 at; void main() { gl_Position = vec4(at, 1.0); }"));
        glAttachShader(program, shader(GL_FRAGMENT_SHADER, "precision mediump float; uniform vec4 color; void main() { gl_FragColor = color; }"));
        glBindAttribLocation(program, 0, "at");
        glLinkProgram(program);
        color = (GLuint)glGetUniformLocation(program, "color");
    }
    const float at[] = {left, -0.9f, z, 0.8f, -0.9f, z, left, 0.85f, z};
    glUseProgram(program);
    glUniform4f((GLint)color, r, g, b, 1.0f);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, at);
    glEnable(GL_DEPTH_TEST);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}

struct Picture
{
    std::vector<unsigned char> rgba;
    int width;
    std::set<int> reds;
    int at(int x, int y, int channel) const { return rgba[(size_t)((y * width + x) * 4 + channel)]; }
};

Picture look(const Target &t)  // tekstur yang GTA pakai, bukan gambar 4 titik
{
    Picture p;
    p.width = t.width;
    p.rgba.resize((size_t)(t.width * t.height * 4));
    GLuint frame;
    glGenFramebuffers(1, &frame);
    glBindFramebuffer(GL_FRAMEBUFFER, frame);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t.texture, 0);
    glReadPixels(0, 0, t.width, t.height, GL_RGBA, GL_UNSIGNED_BYTE, p.rgba.data());
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDeleteFramebuffers(1, &frame);
    for (size_t i = 0; i < p.rgba.size(); i += 4)
        p.reds.insert(p.rgba[i]);
    return p;
}

void world(const Target &t)  // satu frame GTA: dunia, kemudian ke tetingkap
{
    select(&t);
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    triangle(0.0f, 1, 0, 0);
    select(NULL);
}
}  // namespace

extern "C" const McPcOptions *mc_pc_options(void)
{
    return &Options;
}

extern "C" void mc_log(const char *format, ...)
{
    char text[300];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    printf("     %s\n", text);
    Log += std::string(text) + "\n";
}

int main(int argc, char **argv)
{
    Options.antialiasing = argc > 1 ? argv[1][0] - '0' : 4;
    const EGLDisplay display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    const EGLint config_wants[] = {EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT, EGL_RED_SIZE, 8, EGL_DEPTH_SIZE, 16, EGL_NONE};
    const EGLint size[] = {EGL_WIDTH, 64, EGL_HEIGHT, 64, EGL_NONE}, es2[] = {EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE};
    EGLConfig config;
    EGLint found = 0;
    if (!eglInitialize(display, NULL, NULL) || !eglChooseConfig(display, config_wants, &config, 1, &found) || !found)
        return printf("FAIL no EGL display\n"), 1;
    const EGLSurface surface = eglCreatePbufferSurface(display, config, size);
    eglMakeCurrent(display, surface, surface, eglCreateContext(display, config, EGL_NO_CONTEXT, es2));
    printf("%s | %s, %dx\n", (const char *)glGetString(GL_RENDERER), (const char *)glGetString(GL_VERSION), Options.antialiasing);

    Target back = make(200, 120, NULL);
    world(back);
    Picture p = look(back);
    check(p.at(30, 20, 0) == 255 && p.at(195, 115, 0) == 0, "inside red, outside black (%d, %d)", p.at(30, 20, 0), p.at(195, 115, 0));
    check(Options.antialiasing ? p.reds.size() >= 3 && p.reds.size() <= 9 : p.reds.size() == 2, "%d shades along the edge", (int)p.reds.size());
    world(back);
    check(look(back).rgba == p.rgba, "the next frame is the same");

    // bayang di tengah-tengah dunia, kedalaman yang sama: segi tiga hijau di belakang yang merah tak nampak di atasnya
    Target shadow = make(200, 120, &back);
    select(&back);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    triangle(0.0f, 1, 0, 0, -0.3f);
    select(&shadow);
    glClear(GL_COLOR_BUFFER_BIT);
    triangle(0.5f, 0, 1, 0, -0.9f);
    select(&back);
    triangle(-0.5f, 0, 0, 1, 0.3f);
    select(NULL);
    const Picture green = look(shadow);
    p = look(back);
    check(green.at(30, 20, 1) == 255 && green.at(80, 20, 1) == 0, "shadows: hidden behind the world (%d, %d)", green.at(30, 20, 1), green.at(80, 20, 1));
    check(p.at(80, 20, 0) == 255 && p.at(138, 14, 2) == 255 && p.at(30, 20, 1) == 0, "the world goes on after them (%d, %d, %d)", p.at(80, 20, 0), p.at(138, 14, 2), p.at(30, 20, 1));

    // saiz lain (Resolution, tetingkap ditarik), dan gambar yang bukan dunia
    drop(back);
    drop(shadow);
    back = make(320, 180, NULL);
    world(back);
    p = look(back);
    check(p.at(40, 30, 0) == 255 && (Options.antialiasing ? p.reds.size() >= 3 : p.reds.size() == 2), "another size (%d shades)", (int)p.reds.size());
    const Target mirror = make(128, 128, NULL, false);
    const size_t logged = Log.size();
    select(&back);
    select(&mirror);
    glClearColor(0, 1, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    select(NULL);
    check(look(mirror).at(5, 5, 1) == 255 && Log.size() == logged, "a mirror is drawn as before");
    glScissor(0, 0, 4, 4);
    glEnable(GL_SCISSOR_TEST);
    select(&back);
    glDisable(GL_SCISSOR_TEST);
    world(back);
    select(&back);
    glEnable(GL_SCISSOR_TEST);
    select(NULL);
    check(glIsEnabled(GL_SCISSOR_TEST) && look(back).at(40, 30, 0) == 255, "a scissor rectangle does not cut it");
    glDisable(GL_SCISSOR_TEST);
    drop(back);
    check(glGetError() == GL_NO_ERROR, "no GL error");
    check(Log.find("REFUSED") == std::string::npos && Log.empty() == !Options.antialiasing, "nothing refused");
    printf("%d failed\n", Failed);
    return Failed;
}
