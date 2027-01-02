# CMake, server/plugin/CMakeLists.txt: plugin server open.mp, components/malaycity.dll (Windows x86) atau malaycity.so (Linux x86).
#   ./get_deps.sh
#   Linux    cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Release && cmake --build build
#   Windows  cmake -S . -B build -A Win32 -T ClangCL && cmake --build build --config Release
cmake_minimum_required(VERSION 3.19)
project(malaycity_server CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
if(MSVC)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")  # tiada vcredist diperlukan di hosting
else()
  # server open.mp ialah program 32-bit
  add_compile_options(-m32 -msse2 -mfpmath=sse -fno-sized-deallocation)
  add_link_options(-m32 -static-libgcc -static-libstdc++ -Wl,--no-undefined)  # nama yang tiada: gagal di sini, bukan semasa server dibuka
endif()

set(DEPS ${CMAKE_CURRENT_SOURCE_DIR}/deps)
if(NOT EXISTS ${DEPS}/sdk/CMakeLists.txt)
  message(FATAL_ERROR "Run get_deps.sh first")
endif()
add_subdirectory(${DEPS}/sdk sdk EXCLUDE_FROM_ALL)

file(GLOB SOURCES CONFIGURE_DEPENDS core/*.cpp cef/*.cpp)
add_library(malaycity SHARED ${SOURCES})
target_include_directories(malaycity SYSTEM PRIVATE ${DEPS}/network ${DEPS}/pawn/source ${DEPS}/pawn/source/linux
  $<TARGET_PROPERTY:OMP-SDK,INTERFACE_INCLUDE_DIRECTORIES>)
target_compile_definitions(malaycity PRIVATE HAVE_STDINT_H=1 PAWN_CELL_SIZE=32)
target_link_libraries(malaycity PRIVATE OMP-SDK)
set_target_properties(malaycity PROPERTIES PREFIX "")
if(NOT MSVC)
  set_source_files_properties(${SOURCES} PROPERTIES COMPILE_OPTIONS "-Wall;-Wextra;-Wno-unused-parameter;-Wno-overloaded-virtual")
endif()
