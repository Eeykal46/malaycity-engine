# CMake toolchain, platform/pc/cmake/windows-x86.cmake: Windows 32-bit (i686). Lihat llvm-mingw.cmake.
set(CMAKE_SYSTEM_PROCESSOR X86)
set(MC_TRIPLE i686-w64-mingw32)
include(${CMAKE_CURRENT_LIST_DIR}/llvm-mingw.cmake)
