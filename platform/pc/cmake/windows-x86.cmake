# CMake toolchain, platform/pc/cmake/windows-x86.cmake: Windows 32-bit (i686) dengan llvm-mingw (clang + UCRT + libc++), dari Linux
# atau Windows. LLVM 18 = pengkompil yang sama dengan NDK Android, jadi kod GTA dapat tingkah laku yang sama dengan telefon.
#   -DMC_LLVM_MINGW=<folder llvm-mingw> (atau pemboleh ubah persekitaran MC_LLVM_MINGW; tools/pc/get_deps.sh muat turun versi yang dikunci)
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR X86)

if(NOT MC_LLVM_MINGW)
  set(MC_LLVM_MINGW "$ENV{MC_LLVM_MINGW}")
endif()
if(NOT MC_LLVM_MINGW)
  message(FATAL_ERROR "Set MC_LLVM_MINGW to the llvm-mingw folder (tools/pc/get_deps.sh downloads it)")
endif()
file(TO_CMAKE_PATH "${MC_LLVM_MINGW}" MC_LLVM_MINGW)
set(ENV{MC_LLVM_MINGW} "${MC_LLVM_MINGW}")  # projek ujian CMake (try_compile) baca fail ni sekali lagi
list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES MC_LLVM_MINGW)

set(MC_TRIPLE i686-w64-mingw32)
if(CMAKE_HOST_WIN32)
  set(MC_EXE .exe)
endif()
set(CMAKE_C_COMPILER ${MC_LLVM_MINGW}/bin/${MC_TRIPLE}-clang${MC_EXE})
set(CMAKE_CXX_COMPILER ${MC_LLVM_MINGW}/bin/${MC_TRIPLE}-clang++${MC_EXE})
set(CMAKE_RC_COMPILER ${MC_LLVM_MINGW}/bin/${MC_TRIPLE}-windres${MC_EXE})
set(CMAKE_AR ${MC_LLVM_MINGW}/bin/llvm-ar${MC_EXE} CACHE FILEPATH "")
set(CMAKE_RANLIB ${MC_LLVM_MINGW}/bin/llvm-ranlib${MC_EXE} CACHE FILEPATH "")

set(CMAKE_FIND_ROOT_PATH ${MC_LLVM_MINGW}/${MC_TRIPLE})
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
