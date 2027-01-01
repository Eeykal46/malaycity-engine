// C++, tools/gta_harness/harness.h, Linux x86_64. Dikongsi antara stand_ins.cpp dan fail ujian.
#pragma once
#include "Code/FrontEnd/TouchInterface.h"

enum
{
    TouchShoot = 1,   // WIDGET_VC_SHOOT
    TouchAim = 2,     // WIDGET_ENTER_TARGETING
    TouchSprint = 4,  // WIDGET_SPRINT
};
extern CVector2D TouchLook;    // jari seret kawasan pandang (WIDGET_LOOK), 0 = tiada
extern unsigned TouchButtons;  // butang yang ditekan
extern bool LogShown;          // cetak log SA-MP (mc_samp_log)
extern const double *LogClock;  // masa babak dan nama telefon di hadapan setiap baris log (two_phones)
extern const char *LogName;
