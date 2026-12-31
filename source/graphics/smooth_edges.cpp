// C++, source/graphics/smooth_edges.cpp, PC (MC_PC_CONTROLS). Anti-Aliasing: launcher > Settings > Graphics.
// GTA melukis dunia ke satu gambar dalaman, kemudian menghantarnya ke tetingkap; HUD, teks dan UI terus ke tetingkap, jadi sentiasa tajam. Dengan
// 2x atau 4x, dunia dilukis ke gambar lain yang menyimpan 2 atau 4 titik setiap piksel, dan dicampur jadi satu sejurus sebelum GTA memakainya.
// Bayang berkongsi kedalaman dunia, jadi gambarnya mesti sama jenis.
#include "smooth_edges.h"

#include "../controls/pc_options.h"

#include <EGL/egl.h>
#include <GLES2/gl2.h>

#include <cstdio>
#include <cstring>

extern "C" void mc_log(const char *format, ...);

extern int renderWidth, renderHeight;  // EmuRenderTarget.cpp: saiz gambar dunia

namespace
{
// OpenGL ES 3, dan ANGLE_framebuffer_multisample + ANGLE_framebuffer_blit dalam ES 2 (nilai sama)
const GLenum ReadFrame = 0x8CA8, DrawFrame = 0x8CA9, MostSamples = 0x8D57, Rgb8 = 0x8051, Rgba8 = 0x8058;
typedef void(GL_APIENTRY *Storage)(GLenum target, GLsizei samples, GLenum format, GLsizei width, GLsizei height);
typedef void(GL_APIENTRY *Blit)(GLint x0, GLint y0, GLint x1, GLint y1, GLint to_x0, GLint to_y0, GLint to_x1, GLint to_y1, GLbitfield mask, GLenum filter);

struct Target
{
    GLuint frame, parent, smooth, color, depth;
    int width, height;
};
Target Targets[4], *Drawing;
Storage MakeStorage;
Blit Mix;
int Samples = -1;  // -1 = belum disemak, 0 = mati

Target *find(GLuint frame)
{
    for (Target &t : Targets)
        if (frame && t.frame == frame)
            return &t;
    return NULL;
}

int start()
{
    const int wanted = mc_pc_options()->antialiasing;
    if (wanted < 2)
        return 0;
    const char *const version = (const char *)glGetString(GL_VERSION), *const more = (const char *)glGetString(GL_EXTENSIONS);
    const bool es3 = version && !strncmp(version, "OpenGL ES 3", 11);
    if (es3 || (more && strstr(more, "GL_ANGLE_framebuffer_multisample") && strstr(more, "GL_ANGLE_framebuffer_blit")))
    {
        MakeStorage = (Storage)eglGetProcAddress(es3 ? "glRenderbufferStorageMultisample" : "glRenderbufferStorageMultisampleANGLE");
        Mix = (Blit)eglGetProcAddress(es3 ? "glBlitFramebuffer" : "glBlitFramebufferANGLE");
    }
    GLint most = 0;
    if (MakeStorage && Mix)
        glGetIntegerv(MostSamples, &most);
    mc_log("smooth edges: %dx chosen, this graphics card can do %dx", wanted, (int)most);
    return most < 2 ? 0 : wanted < most ? wanted : most;
}

void forget(Target &t)
{
    glDeleteFramebuffers(1, &t.smooth);
    glDeleteRenderbuffers(1, &t.color);
    if (!t.parent)
        glDeleteRenderbuffers(1, &t.depth);
    t = Target();
}

void mix(const Target &t)
{
    GLint bound = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &bound);
    const GLboolean cut = glIsEnabled(GL_SCISSOR_TEST);
    if (cut)
        glDisable(GL_SCISSOR_TEST);
    glBindFramebuffer(ReadFrame, t.smooth);
    glBindFramebuffer(DrawFrame, t.frame);
    Mix(0, 0, t.width, t.height, 0, 0, t.width, t.height, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)bound);
    if (cut)
        glEnable(GL_SCISSOR_TEST);
}
}  // namespace

void mc_target_made(unsigned frame, unsigned parent, unsigned depth, int width, int height, bool alpha)
{
    const Target *const owner = find(parent);
    if (parent ? !owner : !depth || width != renderWidth || height != renderHeight)
        return;  // bukan gambar dunia: cermin, pantulan, gambar model TextDraw
    if (Samples < 0)
        Samples = start();
    Target *t = NULL;
    for (Target &free : Targets)
        t = !free.frame ? &free : t;
    if (!Samples || !t)
        return;

    GLint bound = 0, buffer = 0, precision = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &bound);
    glGetIntegerv(GL_RENDERBUFFER_BINDING, &buffer);
    for (int i = 0; i < 8 && glGetError() != GL_NO_ERROR; ++i)
        ;
    t->frame = frame, t->parent = parent, t->width = width, t->height = height;
    glGenFramebuffers(1, &t->smooth);
    glBindFramebuffer(GL_FRAMEBUFFER, t->smooth);
    glGenRenderbuffers(1, &t->color);
    glBindRenderbuffer(GL_RENDERBUFFER, t->color);
    MakeStorage(GL_RENDERBUFFER, Samples, alpha ? Rgba8 : Rgb8, width, height);  // mesti sama dengan tekstur GTA, kalau tidak ia tak boleh dicampur
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, t->color);
    if (owner)
        t->depth = owner->depth;
    else
    {
        glBindRenderbuffer(GL_RENDERBUFFER, depth);
        glGetRenderbufferParameteriv(GL_RENDERBUFFER, GL_RENDERBUFFER_INTERNAL_FORMAT, &precision);
        glGenRenderbuffers(1, &t->depth);
        glBindRenderbuffer(GL_RENDERBUFFER, t->depth);
        MakeStorage(GL_RENDERBUFFER, Samples, (GLenum)precision, width, height);
    }
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, t->depth);
    const GLenum state = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    glClear(GL_COLOR_BUFFER_BIT);
    if (state == GL_FRAMEBUFFER_COMPLETE)
        mix(*t);
    const GLenum error = glGetError();
    const bool good = state == GL_FRAMEBUFFER_COMPLETE && error == GL_NO_ERROR;
    glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)bound);
    glBindRenderbuffer(GL_RENDERBUFFER, (GLuint)buffer);
    mc_log("smooth edges: %s %dx%d, %d points for each pixel%s (status %#x, error %#x)", owner ? "shadows" : "world", width, height, Samples,
           good ? "" : ": REFUSED, drawn without them", state, error);
    if (!good)
    {
        forget(*t);
        if (!owner)
            Samples = 0;
    }
}

void mc_target_selected(unsigned frame)
{
    Target *const now = find(frame);
    if (Drawing && Drawing != now && !(now && now->parent == Drawing->frame))  // bayang di tengah-tengah dunia: dunia belum siap
        mix(*Drawing);
    Drawing = now;
    if (now)
        glBindFramebuffer(GL_FRAMEBUFFER, now->smooth);
}

void mc_target_gone(unsigned frame)
{
    Target *const t = find(frame);
    if (!t)
        return;
    if (Drawing == t)
        Drawing = NULL;
    forget(*t);
}
