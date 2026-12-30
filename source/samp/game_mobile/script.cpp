// C++, source/samp/game_mobile/script.cpp, semua platform.
// ScriptCommand lewat CRunningScript (Code/Control/script.h): bina kod opcode dalam penimbal, PCPointer tunjuk ke
// penimbal, ProcessOneCommand. Argumen keluar (v) guna Locals skrip ni (ARGLIST_LOCAL), disalin balik selepas itu.
#include "script.h"

#include "mc_samp.h"

#include "Code/Control/commands.h"
#include "Code/Control/script.h"

#include <cstdarg>
#include <cstring>

const McScript mc_script_get_char_coordinates = {COMMAND_GET_CHAR_COORDINATES, "ivvv", "get_char_coordinates"};

namespace
{
CRunningScript Script;
bool ScriptReady;
uint8_t Buffer[256];

template <typename T>
bool write_value(uint8_t *&p, const T &value)
{
    if ((size_t)(Buffer + sizeof(Buffer) - p) < sizeof(T))
        return false;
    memcpy(p, &value, sizeof(T));
    p += sizeof(T);
    return true;
}
}  // namespace

bool mc_samp_script(const McScript *command, ...)
{
    if (!command || !command->param)
        return false;
    if (!ScriptReady)
    {
        Script.Init();
        strcpy(Script.ScriptName, "mcsamp");
        ScriptReady = true;
    }

    uint8_t *p = Buffer;
    void *out[NUM_SCRIPT_LOCALS];
    int out_count = 0;
    bool ok = write_value(p, (uint16_t)command->opcode);

    va_list ap;
    va_start(ap, command);
    for (const char *t = command->param; ok && *t; t++)
    {
        switch (*t)
        {
        case 'i':
            ok = write_value(p, (uint8_t)ARGLIST_VALUE) && write_value(p, (int32_t)va_arg(ap, int));
            break;
        case 'f':
            ok = write_value(p, (uint8_t)ARGLIST_FLOAT) && write_value(p, (float)va_arg(ap, double));
            break;
        case 'v':
        {
            void *ptr = va_arg(ap, void *);
            if (!ptr || out_count >= NUM_SCRIPT_LOCALS)
            {
                ok = false;
                break;
            }
            memcpy(&Script.Locals[out_count], ptr, 4);
            out[out_count] = ptr;
            ok = write_value(p, (uint8_t)ARGLIST_LOCAL) && write_value(p, (uint16_t)out_count);
            out_count++;
            break;
        }
        case 's':
        {
            const char *s = va_arg(ap, const char *);
            size_t n = s ? strlen(s) : 0;
            ok = n <= 255 && write_value(p, (uint8_t)ARGLIST_LONG_TEXT_LABEL) && write_value(p, (uint8_t)n) &&
                 (size_t)(Buffer + sizeof(Buffer) - p) >= n;
            if (ok)
            {
                memcpy(p, s, n);
                p += n;
            }
            break;
        }
        case 'z':
            ok = write_value(p, (uint8_t)ARGLIST_END);
            break;
        default:
            ok = false;
            break;
        }
    }
    va_end(ap);

    if (!ok)
    {
        mc_samp_log("ScriptCommand %04X %s: invalid parameter \"%s\"", command->opcode, command->name, command->param);
        return false;
    }

    Script.PCPointer = Buffer;
    Script.CmpFlag = false;
    Script.AndOrState = 0;
    Script.NotForLatestExpression = false;
    Script.ProcessOneCommand();

    for (int i = 0; i < out_count; i++)
        memcpy(out[i], &Script.Locals[i], 4);
    return Script.CmpFlag != 0;
}
