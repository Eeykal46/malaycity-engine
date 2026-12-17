// mc/samp/core/combat.h - S9 senjata + mati (teras, tiada kod GTA)
#pragma once

class RakClientInterface;

namespace mcsamp
{
void register_combat_rpcs(RakClientInterface *k);  // S9a: RPC 79 CreateExplosion, 104 EnableStuntBonusForPlayer
}  // namespace mcsamp
