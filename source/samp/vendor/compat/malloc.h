/* C/C++, source/samp/vendor/compat/malloc.h, semua platform.
 * RakNet (BitStream, RakPeer, ReliabilityLayer) #include <malloc.h> untuk alloca. Darwin (iOS, macOS) tiada
 * <malloc.h>: alloca dalam <alloca.h>. Platform lain terus ke <malloc.h> sistem. Folder ni hanya dalam laluan include
 * sasaran RakNet. */
#pragma once

#include <stdlib.h>
#if defined(__APPLE__)
#include <alloca.h>
#else
#include_next <malloc.h>
#endif
