// C11, platform/pc/cpp/mc_pc_fonts.c, Windows (PC).
// Teks pada objek (SetObjectMaterialText "Webdings", "Impact" ...): fon yang Windows pilih untuk nama tu, termasuk yang pemain pasang sendiri dan
// gantinya bila nama tu tiada. D3DXCreateFont dalam SA-MP PC memakai pemilih yang sama (GDI), jadi papan tanda dan ikon server nampak sama.
#include "mc_samp.h"

#include <windows.h>

#include <stdlib.h>

void *mc_samp_platform_system_font(const char *face, int bold, size_t *size, int *start, char *chosen, size_t chosen_size)
{
    const DWORD collection = 0x66637474, limit = 32u << 20;  // "ttcf"
    void *data = NULL;
    HDC dc = CreateCompatibleDC(NULL);
    HFONT font = dc ? CreateFontA(16, 0, 0, 0, bold ? FW_BOLD : FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                                  DEFAULT_PITCH | FF_DONTCARE, face)
                    : NULL;
    if (font)
    {
        HGDIOBJ before = SelectObject(dc, font);
        const DWORD whole = GetFontData(dc, collection, 0, NULL, 0), own = GetFontData(dc, 0, 0, NULL, 0);
        const DWORD table = whole == GDI_ERROR ? 0 : collection, n = whole == GDI_ERROR ? own : whole;
        if (own != GDI_ERROR && n >= own && n <= limit && GetTextFaceA(dc, (int)chosen_size, chosen) > 0)  // fon bitmap lama (Courier, System): GDI_ERROR
            data = malloc(n);
        if (data && GetFontData(dc, table, 0, data, n) != n)
        {
            free(data);
            data = NULL;
        }
        *size = data ? n : 0;
        *start = data ? (int)(n - own) : 0;
        SelectObject(dc, before);
        DeleteObject(font);
    }
    if (dc)
        DeleteDC(dc);
    return data;
}
