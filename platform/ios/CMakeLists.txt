# CMake, platform/ios/CMakeLists.txt, iOS arm64 (iOS 15+).
# Unit GTA + lapisan iOS (OS wrapper, SDL2, stub, log) sebagai pustaka statik. Belum link app: MalayCity.app dan
# .ipa datang di langkah seterusnya (RANCANGAN_F1.md).
#
#   cmake -S platform/ios -B build/ios -G Ninja -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_ARCHITECTURES=arm64 \
#         -DCMAKE_OSX_DEPLOYMENT_TARGET=15.0
#   ninja -C build/ios -k 0
cmake_minimum_required(VERSION 3.21)
project(malaycity C CXX)

if(NOT CMAKE_SYSTEM_NAME STREQUAL "iOS")
  message(FATAL_ERROR "Build ni untuk iOS sahaja: tambah -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_ARCHITECTURES=arm64")
endif()
if(NOT CMAKE_OSX_ARCHITECTURES STREQUAL "arm64")
  message(FATAL_ERROR "Sasaran arm64 sahaja (laluan 64-bit source GTA ikut __aarch64__)")
endif()
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE RelWithDebInfo) # -O2 -g, macam build asal
endif()

# -O2 -g tanpa NDEBUG: build asal tak takrif NDEBUG untuk unit game (cuma OS wrapper, di bawah)
foreach(lang C CXX)
  set(CMAKE_${lang}_FLAGS_RELWITHDEBINFO "-O2 -g")
endforeach()

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_EXTENSIONS ON) # -std=gnu++14, macam tools/cc.sh asal

get_filename_component(REPO ${CMAKE_CURRENT_SOURCE_DIR}/../.. ABSOLUTE)
set(GAME ${REPO}/game/gtasa-android-matching)
set(PINTU ${REPO}/mc/pintu)
if(NOT EXISTS ${GAME}/config/units-arm64.csv)
  message(FATAL_ERROR "Source GTA tiada di ${GAME}: jalankan git submodule update --init")
endif()

# Senarai unit dari config upstream; patch mc/pintu ditampal ke salinan dalam folder build.
file(GLOB_RECURSE PINTU_PATCHES CONFIGURE_DEPENDS ${PINTU}/*.patch)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
execute_process(COMMAND ${Python3_EXECUTABLE} -B ${CMAKE_CURRENT_SOURCE_DIR}/units.py ${GAME} ${CMAKE_BINARY_DIR} ${PINTU}
                OUTPUT_FILE ${CMAKE_BINARY_DIR}/units.cmake RESULT_VARIABLE UNITS_RESULT)
if(UNITS_RESULT)
  message(FATAL_ERROR "units.py gagal")
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
             ${GAME}/config/units-arm64.csv ${GAME}/config/thirdparty.csv ${CMAKE_CURRENT_SOURCE_DIR}/units.py
             ${PINTU_PATCHES})
include(${CMAKE_BINARY_DIR}/units.cmake)

set(GAME_INCLUDES
  ${CMAKE_CURRENT_SOURCE_DIR}/include
  ${GAME}/src ${GAME}/src/OSWrapper ${GAME}/src/OSWrapper/OS_AND/BUILD/jnilibs
  ${GAME}/thirdparty/nvidia-tegra ${GAME}/thirdparty ${GAME}/thirdparty/jpeg-6b
  ${GAME}/thirdparty/zlib-1.1.3 ${GAME}/thirdparty/libpng-1.6.34 ${GAME}/thirdparty/mpg123-1.13.3/Mobile)

# Flag build asal arm64 (tools/cc.sh: -fno-strict-aliasing -fno-math-errno -ffp-contract=fast, C++ tanpa exception
# dan RTTI). char tak bertanda macam Android arm64 (ABI Apple: bertanda), supaya logik game sama tepat.
set(GAME_FLAGS
  -funsigned-char -fno-strict-aliasing -fno-math-errno -ffp-contract=fast -w
  "SHELL:-include ${CMAKE_CURRENT_SOURCE_DIR}/include/mc_ios_compat.h"
  $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions>
  $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti>)
set(GAME_DEFINES PNG_ARM_NEON_OPT=0 GLES_SILENCE_DEPRECATION)

# game + RenderWare: -ffinite-math-only macam cc.sh (unit bukan pustaka)
add_library(gtasa_game STATIC ${GAME_SOURCES})
target_compile_options(gtasa_game PRIVATE ${GAME_FLAGS} -ffinite-math-only)

# zlib, libjpeg, libpng, mpg123: flag per-pustaka dari thirdparty.csv (units.py)
add_library(gtasa_thirdparty STATIC ${THIRDPARTY_SOURCES})
target_compile_options(gtasa_thirdparty PRIVATE ${GAME_FLAGS})

# SDL2 2.32.10 (deps/SDL2, submodule), static: tetingkap + konteks GLES2 (UIKit/EAGL), sentuhan, gamepad, kitar hayat
if(NOT EXISTS ${REPO}/deps/SDL2/CMakeLists.txt)
  message(FATAL_ERROR "SDL2 tiada di ${REPO}/deps/SDL2: jalankan git submodule update --init")
endif()
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST OFF CACHE BOOL "" FORCE)
set(SDL_VULKAN OFF CACHE BOOL "" FORCE)
set(SDL2_DISABLE_INSTALL ON CACHE BOOL "" FORCE)
set(SDL2_DISABLE_UNINSTALL ON CACHE BOOL "" FORCE)
add_subdirectory(${REPO}/deps/SDL2 ${CMAKE_BINARY_DIR}/SDL2)

# OS wrapper GTA + lapisan SDL iOS (unity build, unit platform asal: build release, NDEBUG) + stub servis Android
add_library(oswrapper_ios STATIC platform/OSWrapperIOS.cpp platform/Stubs.cpp)
target_compile_options(oswrapper_ios PRIVATE ${GAME_FLAGS} -ffinite-math-only)
target_compile_definitions(oswrapper_ios PRIVATE NDEBUG)
target_link_libraries(oswrapper_ios PRIVATE SDL2::SDL2-static)

# Folder rumah, log dan crash ke Documents/log.txt (header Apple, dipisah dari unit GTA)
add_library(sistem_ios STATIC platform/mc_ios_sistem.c)

foreach(t gtasa_game gtasa_thirdparty oswrapper_ios)
  target_include_directories(${t} PRIVATE ${GAME_INCLUDES})
  target_compile_definitions(${t} PRIVATE ${GAME_DEFINES})
endforeach()

# zlib 1.1.3 + libpng 1.6.34 baca TARGET_OS_MAC sebagai Mac Klasik: include/mc_ios_tanpa_macklasik.h
foreach(src IN LISTS THIRDPARTY_SOURCES)
  if(src MATCHES "/thirdparty/(zlib-1\\.1\\.3|libpng-1\\.6\\.34)/")
    set_property(SOURCE ${src} APPEND PROPERTY COMPILE_OPTIONS
                 -include ${CMAKE_CURRENT_SOURCE_DIR}/include/mc_ios_tanpa_macklasik.h)
  endif()
endforeach()

set_property(SOURCE ${GAME}/src/RWMBR/SDK/tool/png/rtpng.cpp APPEND PROPERTY COMPILE_OPTIONS
             -include ${CMAKE_CURRENT_SOURCE_DIR}/include/rtpng_compat.h)
