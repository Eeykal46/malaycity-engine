// C++, tools/gta_harness/start_check.cpp, Linux x86_64 (dibina oleh run.sh).
// RenderWare SEBENAR dimulakan macam RsRwInitialize (skeleton.cpp) dengan semua plugin game, OpenGL sahaja yang tiada.
// Crash masa mula di Android 14 64-bit (27 Dis 2026, pintu #173): talian paip dikecilkan dengan realloc, dan alamat di dalamnya
// digerakkan dengan beza 32-bit. run.sh menjalankan setiap ujian dengan far_heap.so, jadi blok baru sentiasa jauh dari yang lama.
// Diuji: setiap alamat dalam setiap paip masih di dalam bloknya sendiri selepas enjin dimulakan, dan enjin boleh ditutup.
#include "tools/gta_harness/harness.h"

#include "Code/skeleton/platform.h"
#include "RWMBR/SDK/src/pipe/p2/bapipe.h"
#include "RWMBR/SDK/src/pipe/p2/p2core.h"
#include "RWMBR/SDK/src/pipe/p2/p2define.h"
#include "RWMBR/SDK/rq/RenderQueue.h"
#include "RWMBR/SDK/src/plcore/badevice.h"

#include <GLES2/gl2.h>
#include <cstdio>
#include <vector>

RwBool PluginAttach();
extern RenderQueue *renderQueue;

static int Failed;

// OpenGL palsu: nombor untuk setiap benda yang dibuat, setiap shader "berjaya". Fungsi lain "return 0" (missing.s)
extern "C" {
static GLuint LastName;
static void names(GLsizei n, GLuint *out)
{
    while (n-- > 0)
        *out++ = ++LastName;
}
void glGenTextures(GLsizei n, GLuint *out) { names(n, out); }
void glGenBuffers(GLsizei n, GLuint *out) { names(n, out); }
void glGenFramebuffers(GLsizei n, GLuint *out) { names(n, out); }
void glGenRenderbuffers(GLsizei n, GLuint *out) { names(n, out); }
GLuint glCreateShader(GLenum) { return ++LastName; }
GLuint glCreateProgram() { return ++LastName; }
void glGetShaderiv(GLuint, GLenum, GLint *out) { *out = 1; }
void glGetProgramiv(GLuint, GLenum, GLint *out) { *out = 1; }
void glGetIntegerv(GLenum, GLint *out) { *out = 16; }
const GLubyte *glGetString(GLenum) { return (const GLubyte *)""; }
}

static void check(bool ok, const char *what)
{
    printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    Failed += !ok;
}

static std::vector<RxPipeline *> Pipelines;

static void remember(void *pipeline, void *)
{
    Pipelines.push_back((RxPipeline *)pipeline);
}

static bool inside(const RxPipeline *p, const void *at)
{
    return !at || ((const char *)at >= (const char *)p->superBlock && (const char *)at < (const char *)p->superBlock + p->superBlockSize);
}

int main()
{
    setvbuf(stdout, NULL, _IONBF, 0);
    renderQueue = new RenderQueue();
    renderQueue->multiThread = renderQueue->useMutex = false;  // arahan lukisan dijalankan terus, di thread ni
    check(RwEngineInit(psGetMemoryFunctions(), 0, 4 << 20), "RwEngineInit");
    check(PluginAttach(), "all plugins of the game attached");
    RwEngineOpenParams params = {};
    check(RwEngineOpen(&params), "RwEngineOpen");
    check(RwEngineStart(), "RwEngineStart");

    RwFreeListForAllUsed(RXPIPELINEGLOBAL(pipesFreeList), remember, NULL);
    int nodes = 0, outside = 0;
    for (RxPipeline *p : Pipelines)
    {
        for (RwUInt32 i = 0; i < p->numNodes; i++)
        {
            const RxPipelineNode &n = p->nodes[i];
            const bool ok = inside(p, &n) && inside(p, n.outputs) && inside(p, n.slotClusterRefs) && inside(p, n.slotsContinue) &&
                            inside(p, n.privateData) && inside(p, n.inputToClusterSlot);
            if (!ok)
                printf("     pipeline %p: block %p + %u, node %u: private data %p\n", (void *)p, p->superBlock, p->superBlockSize, i, n.privateData);
            outside += !ok;
            nodes++;
        }
        if (!inside(p, p->embeddedPacket) || !inside(p, p->inputRequirements))
            outside++;
    }
    printf("     %d pipelines, %d nodes\n", (int)Pipelines.size(), nodes);
    check(nodes > 0 && outside == 0, "every address inside a pipeline points into its own block");

    printf("start_check: %d checks failed\n", Failed);
    return Failed != 0;
}
