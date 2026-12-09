// C++, mc/samp/game_mobile/skrip.cpp, semua platform.
// ScriptCommand lewat CRunningScript (Code/Control/script.h): bina kod opcode dalam penimbal, PCPointer tunjuk ke
// penimbal, ProcessOneCommand. Argumen keluar (v) guna Locals skrip ni (ARGLIST_LOCAL), disalin balik selepas itu.
#include "skrip.h"

#include "mc_samp.h"

#include "Code/Control/commands.h"
#include "Code/Control/script.h"

#include <cstdarg>
#include <cstring>

const McSkrip mc_skrip_get_char_coordinates = {COMMAND_GET_CHAR_COORDINATES, "ivvv", "get_char_coordinates"};

namespace
{
CRunningScript Skrip;
bool SkripSedia;
uint8_t Penimbal[256];

template <typename T>
bool tulis(uint8_t *&p, const T &nilai)
{
    if ((size_t)(Penimbal + sizeof(Penimbal) - p) < sizeof(T))
        return false;
    memcpy(p, &nilai, sizeof(T));
    p += sizeof(T);
    return true;
}
}  // namespace

bool mc_samp_skrip(const McSkrip *arahan, ...)
{
    if (!arahan || !arahan->param)
        return false;
    if (!SkripSedia)
    {
        Skrip.Init();
        strcpy(Skrip.ScriptName, "mcsamp");
        SkripSedia = true;
    }

    uint8_t *p = Penimbal;
    void *keluar[NUM_SCRIPT_LOCALS];
    int bil_keluar = 0;
    bool ok = tulis(p, (uint16_t)arahan->opcode);

    va_list ap;
    va_start(ap, arahan);
    for (const char *t = arahan->param; ok && *t; t++)
    {
        switch (*t)
        {
        case 'i':
            ok = tulis(p, (uint8_t)ARGLIST_VALUE) && tulis(p, (int32_t)va_arg(ap, int));
            break;
        case 'f':
            ok = tulis(p, (uint8_t)ARGLIST_FLOAT) && tulis(p, (float)va_arg(ap, double));
            break;
        case 'v':
        {
            void *ptr = va_arg(ap, void *);
            if (!ptr || bil_keluar >= NUM_SCRIPT_LOCALS)
            {
                ok = false;
                break;
            }
            memcpy(&Skrip.Locals[bil_keluar], ptr, 4);
            keluar[bil_keluar] = ptr;
            ok = tulis(p, (uint8_t)ARGLIST_LOCAL) && tulis(p, (uint16_t)bil_keluar);
            bil_keluar++;
            break;
        }
        case 's':
        {
            const char *s = va_arg(ap, const char *);
            size_t n = s ? strlen(s) : 0;
            ok = n <= 255 && tulis(p, (uint8_t)ARGLIST_LONG_TEXT_LABEL) && tulis(p, (uint8_t)n) &&
                 (size_t)(Penimbal + sizeof(Penimbal) - p) >= n;
            if (ok)
            {
                memcpy(p, s, n);
                p += n;
            }
            break;
        }
        case 'z':
            ok = tulis(p, (uint8_t)ARGLIST_END);
            break;
        default:
            ok = false;
            break;
        }
    }
    va_end(ap);

    if (!ok)
    {
        mc_samp_log("ScriptCommand %04X %s: parameter \"%s\" tak sah", arahan->opcode, arahan->nama, arahan->param);
        return false;
    }

    Skrip.PCPointer = Penimbal;
    Skrip.CmpFlag = false;
    Skrip.AndOrState = 0;
    Skrip.NotForLatestExpression = false;
    Skrip.ProcessOneCommand();

    for (int i = 0; i < bil_keluar; i++)
        memcpy(keluar[i], &Skrip.Locals[i], 4);
    return Skrip.CmpFlag != 0;
}
