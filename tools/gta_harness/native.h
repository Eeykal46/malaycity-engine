// C++, tools/gta_harness/native.h, Linux x86_64. Dimasukkan sebelum setiap unit GTA (header pra-kompil).
// Header sistem dulu (perlu makro x86_64 sebenar), kemudian keadaan yang sama dengan build iOS: mc_game_compat.h + cabang
// 64-bit source GTA (arch64define.h dan Pools.h tanya __aarch64__ untuk saiz penunjuk 8 bait).
#pragma once
#include <algorithm>
#include <cassert>
#include <cctype>
#include <cerrno>
#include <cfloat>
#include <climits>
#include <cmath>
#include <csetjmp>
#include <csignal>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <dirent.h>
#include <fcntl.h>
#include <list>
#include <map>
#include <new>
#include <pthread.h>
#include <semaphore.h>
#include <string>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>
#include <vector>
#include <wchar.h>
#include <x86intrin.h>

#include "mc_game_compat.h"

#define __aarch64__ 1
