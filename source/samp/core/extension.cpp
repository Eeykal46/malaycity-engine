// C++, source/samp/core/extension.cpp, semua platform. Lihat extension.h.
#include "extension.h"

#include "network_internal.h"

#include <atomic>

namespace
{
mcsamp::Extension Now;
int RpcExtension = mcsamp::ExtensionRpc;
std::atomic<bool> InputHeld{false};

void rpc_extension(RPCParameters *r)
{
    Now.message(r->input, (size_t)((r->numberOfBitsOfData + 7) / 8));
}
}  // namespace

namespace mcsamp
{
void extension_set(const Extension &extension)
{
    Now = extension;
}

bool extension_send(const unsigned char *data, size_t size)
{
    RakNet::BitStream bs;
    bs.Write((const char *)data, (int)size);
    return send_rpc(&RpcExtension, bs, RELIABLE_ORDERED);
}

void extension_holds_input(bool held)
{
    InputHeld = held;
}

void register_extension_rpcs(RakClientInterface *client)
{
    if (Now.message)
        client->RegisterAsRemoteProcedureCall(&RpcExtension, rpc_extension);
}

void extension_frame()
{
    if (Now.frame)
        Now.frame();
}

void extension_server_gone(bool connected)
{
    if (Now.server_gone)
        Now.server_gone(connected);
}

void extension_menu(bool open)
{
    if (Now.menu)
        Now.menu(open);
}

void extension_key(const ExtensionKey &key)
{
    if (Now.key)
        Now.key(key);
}

bool extension_ui(const char *event, const std::string &args)
{
    return Now.ui && Now.ui(event, args);
}

bool extension_input_held()
{
    return InputHeld;
}
}  // namespace mcsamp
