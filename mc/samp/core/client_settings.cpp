// C++, mc/samp/core/client_settings.cpp, semua platform (tiada kod GTA)
#include "client_settings.h"

#include "mc_samp.h"

#include <cstdio>

namespace mcsamp
{
ClientSettings &client_settings()
{
    static ClientSettings settings;
    return settings;
}

void client_settings_send_ui()
{
    char json[48];
    snprintf(json, sizeof(json), "{\"ts\":%d,\"fs\":%d}", client_settings().timestamp ? 1 : 0, client_settings().font_size);
    mc_ui_send("chat_opts", json);
}
}  // namespace mcsamp
