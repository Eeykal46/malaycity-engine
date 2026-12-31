// C++14, tools/png_check/png_check.cpp, Linux (dibina oleh run.sh). Pintu #201: pembaca PNG RenderWare (rtpng.cpp) atas libpng game yang sebenar.
// Bahasa Russia dalam menu GTA membaca Textures/fonts/RussianFont.png lewat kod ni; tanpa pintu tu ia crash bila jmp_buf platform tak sama
// besar dengan jmp_buf Android. Yang palsu: memori, imej dan fail RenderWare.
#include "RWMBR/SDK/src/plcore/baerr.h"
#include "RWMBR/SDK/src/plcore/balibtyp.h"
#include "RWMBR/SDK/src/plcore/bastream.h"
#include "RWMBR/SDK/tool/png/rtpng.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

static int Failed;

static void check(const char *what, bool ok)
{
    printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    Failed += !ok;
}

static RwGlobals Globals;
void *RwEngineInstance = &Globals;

static int FilesOpen;

RwStream *RwStreamOpen(RwStreamType, RwStreamAccessType access, const void *name)
{
    FILE *f = fopen((const char *)name, access == rwSTREAMREAD ? "rb" : "wb");
    FilesOpen += f != NULL;
    return (RwStream *)f;
}
RwUInt32 RwStreamRead(RwStream *s, void *to, RwUInt32 n) { return (RwUInt32)fread(to, 1, n, (FILE *)s); }
RwStream *RwStreamWrite(RwStream *s, const void *from, RwUInt32 n) { return fwrite(from, 1, n, (FILE *)s) == n ? s : NULL; }
RwBool RwStreamClose(RwStream *s, void *)
{
    --FilesOpen;
    return fclose((FILE *)s) == 0;
}
RwError *RwErrorSet(RwError *e) { return e; }
RwInt32 _rwerror(RwInt32 code, ...) { return code; }

RwImage *RwImageCreate(RwInt32 width, RwInt32 height, RwInt32 depth)
{
    RwImage *i = (RwImage *)calloc(1, sizeof(RwImage));
    i->width = width;
    i->height = height;
    i->depth = depth;
    return i;
}
RwImage *RwImageAllocatePixels(RwImage *i)
{
    i->stride = i->width * (i->depth == 32 ? 4 : 1);
    i->cpPixels = (RwUInt8 *)calloc(i->height, i->stride);
    i->palette = i->depth == 32 ? NULL : (RwRGBA *)calloc(256, sizeof(RwRGBA));
    return i;
}
RwImage *RwImageFreePixels(RwImage *i)
{
    free(i->cpPixels);
    free(i->palette);
    return i;
}
RwBool RwImageDestroy(RwImage *i)
{
    free(i);
    return TRUE;
}

static bool same(const RwImage *a, const RwImage *b)
{
    return b && a->width == b->width && a->height == b->height && a->depth == b->depth && !memcmp(a->cpPixels, b->cpPixels, a->height * a->stride) &&
           (a->depth == 32 || !memcmp(a->palette, b->palette, 256 * sizeof(RwRGBA)));
}

static void drop(RwImage *i)
{
    if (i)
        RwImageDestroy(RwImageFreePixels(i));
}

int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    Globals.memoryFuncs.rwmalloc = malloc;
    Globals.memoryFuncs.rwfree = free;

    for (int depth = 8; depth <= 32; depth += 24)
    {
        RwImage *drawn = RwImageAllocatePixels(RwImageCreate(61, 37, depth));
        for (int i = 0; i < drawn->height * drawn->stride; ++i)
            drawn->cpPixels[i] = (RwUInt8)(i * 31 + i / 7);
        for (int i = 0; drawn->palette && i < 256; ++i)
        {
            drawn->palette[i].red = (RwUInt8)i;
            drawn->palette[i].green = (RwUInt8)(255 - i);
            drawn->palette[i].blue = (RwUInt8)(i * 3);
            drawn->palette[i].alpha = (RwUInt8)(i ^ 85);
        }
        char what[64];
        snprintf(what, sizeof(what), "a picture of %d bits is written and read back the same", depth);
        const bool written = RtPNGImageWrite(drawn, "drawn.png") != NULL;
        RwImage *read = written ? RtPNGImageRead("drawn.png") : NULL;
        check(what, same(drawn, read));
        drop(read);
        drop(drawn);
    }

    FILE *f = fopen("drawn.png", "rb+");  // rosak di tengah: libpng lompat keluar lewat jmp_buf
    fseek(f, 60, SEEK_SET);
    fwrite("broken in the middle", 1, 20, f);
    fclose(f);
    check("a broken file gives no picture, and no crash", RtPNGImageRead("drawn.png") == NULL);
    f = fopen("empty.png", "wb");
    fclose(f);
    check("an empty file neither", RtPNGImageRead("empty.png") == NULL);
    check("a file that is not there neither", RtPNGImageRead("nothing.png") == NULL);
    for (int a = 1; a < argc; ++a)
    {
        RwImage *font = RtPNGImageRead(argv[a]);
        int seen = 0;
        for (int i = 3; font && font->depth == 32 && i < font->height * font->stride; i += 4)
            seen += font->cpPixels[i] != 0;
        printf("%s %s: %d x %d, %d bits, %d pixels to see\n", seen > 1000 ? "PASS" : "FAIL", argv[a], font ? font->width : 0, font ? font->height : 0,
               font ? font->depth : 0, seen);
        Failed += seen <= 1000;
        drop(font);
    }
    check("every file is closed", FilesOpen == 0);
    printf("%d failed\n", Failed);
    return Failed != 0;
}
