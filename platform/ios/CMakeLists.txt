# CMake, platform/ios/CMakeLists.txt, iOS arm64 (iOS 15+).
# Unit GTA + lapisan iOS (OS wrapper, SDL2, stub, log) + bunyi (OpenAL Soft game + backend SDL, platform/shared) +
# launcher (Swift, WKWebView) dipaut jadi MalayCity.app. .ipa dibungkus oleh CI (.github/workflows/ios.yml).
#
#   cmake -S platform/ios -B build/ios -G Ninja -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_ARCHITECTURES=arm64 \
#         -DCMAKE_OSX_DEPLOYMENT_TARGET=15.0 [-DMC_APK_ASSETS=<folder assets APK>]
#   ninja -C build/ios -k 0
cmake_minimum_required(VERSION 3.24)
if(NOT CMAKE_OSX_DEPLOYMENT_TARGET)
  set(CMAKE_OSX_DEPLOYMENT_TARGET 15.0 CACHE STRING "Minimum iOS")
endif()
project(malaycity C CXX)

if(NOT CMAKE_SYSTEM_NAME STREQUAL "iOS")
  message(FATAL_ERROR "This build is for iOS only: add -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_ARCHITECTURES=arm64")
endif()
if(NOT CMAKE_OSX_ARCHITECTURES STREQUAL "arm64")
  message(FATAL_ERROR "arm64 target only (the 64-bit paths of the GTA source follow __aarch64__)")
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
set(DOORS ${REPO}/mc/doors)
set(SHARED ${REPO}/platform/shared)  # kod platform yang dikongsi iOS/PC/Android (bunyi, cache muat)
set(MC_SAMP ${REPO}/mc/samp)  # client SA-MP (semua platform)
set(MC_UI ${REPO}/mc/ui)  # UI HTML dalam game (mcui), semua platform
if(NOT EXISTS ${GAME}/config/units-arm64.csv)
  message(FATAL_ERROR "GTA source missing at ${GAME}: run git submodule update --init")
endif()

# Senarai unit dari config upstream; patch mc/doors ditampal ke salinan dalam folder build.
file(GLOB_RECURSE DOOR_PATCHES CONFIGURE_DEPENDS ${DOORS}/*.patch)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
execute_process(COMMAND ${Python3_EXECUTABLE} -B ${CMAKE_CURRENT_SOURCE_DIR}/units.py ${GAME} ${CMAKE_BINARY_DIR} ${DOORS}
                OUTPUT_FILE ${CMAKE_BINARY_DIR}/units.cmake RESULT_VARIABLE UNITS_RESULT)
if(UNITS_RESULT)
  message(FATAL_ERROR "units.py failed")
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
             ${GAME}/config/units-arm64.csv ${GAME}/config/thirdparty.csv ${CMAKE_CURRENT_SOURCE_DIR}/units.py
             ${DOOR_PATCHES})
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

# Semua bahagian ialah pustaka OBJECT dan dipaut terus ke MalayCity (macam port Linux, dan macam libGTASA.so yang
# paut setiap objek): tiada arkib statik, jadi pemula statik setiap unit ikut serta walaupun tiada siapa rujuk unitnya.

# game + RenderWare: -ffinite-math-only macam cc.sh (unit bukan pustaka)
add_library(gtasa_game OBJECT ${GAME_SOURCES})
target_compile_options(gtasa_game PRIVATE ${GAME_FLAGS} -ffinite-math-only)

# zlib, libjpeg, libpng, mpg123: flag per-pustaka dari thirdparty.csv (units.py)
add_library(gtasa_thirdparty OBJECT ${THIRDPARTY_SOURCES})
target_compile_options(gtasa_thirdparty PRIVATE ${GAME_FLAGS})

# SDL2 2.32.10 (deps/SDL2, submodule), static: tetingkap + konteks GLES2 (UIKit/EAGL), sentuhan, gamepad, kitar hayat
if(NOT EXISTS ${REPO}/deps/SDL2/CMakeLists.txt)
  message(FATAL_ERROR "SDL2 missing at ${REPO}/deps/SDL2: run git submodule update --init")
endif()
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST OFF CACHE BOOL "" FORCE)
set(SDL_VULKAN OFF CACHE BOOL "" FORCE)
set(SDL_HIDAPI OFF CACHE BOOL "" FORCE)  # gamepad lewat GameController.framework; HIDAPI iOS guna Bluetooth (perlu izin)
set(SDL2_DISABLE_INSTALL ON CACHE BOOL "" FORCE)
set(SDL2_DISABLE_UNINSTALL ON CACHE BOOL "" FORCE)
add_subdirectory(${REPO}/deps/SDL2 ${CMAKE_BINARY_DIR}/SDL2)

# OS wrapper GTA + lapisan SDL iOS (unity build, unit platform asal: build release, NDEBUG) + stub servis Android
add_library(oswrapper_ios OBJECT platform/OSWrapperIOS.cpp platform/Stubs.cpp platform/mc_ios_symbols.cpp)
target_compile_options(oswrapper_ios PRIVATE ${GAME_FLAGS} -ffinite-math-only)
target_compile_definitions(oswrapper_ios PRIVATE NDEBUG)
target_link_libraries(oswrapper_ios PRIVATE SDL2::SDL2-static)

# Folder rumah, log + crash (Documents/log.txt), indeks fail data (dipisah dari header GTA)
add_library(system_ios OBJECT platform/mc_ios_system.c platform/mc_ios_file.cpp)
target_include_directories(system_ios PRIVATE ${SHARED}/include ${MC_SAMP}/include)

foreach(t gtasa_game gtasa_thirdparty oswrapper_ios)
  target_include_directories(${t} PRIVATE ${GAME_INCLUDES})
  target_compile_definitions(${t} PRIVATE ${GAME_DEFINES})
endforeach()
target_include_directories(oswrapper_ios PRIVATE ${SHARED}/include ${MC_SAMP}/include)

# Bunyi: OpenAL Soft 1.15.1 GAME (game/.../thirdparty, sama dengan libGTASA Android: pencampur, HRTF, tetapan War
# Drum) dalam satu unit macam OpenALSoftInt.c asal, tanpa backend Android; keluaran lewat backend SDL kita
# (platform/shared/openal/alc_sdl.c, format sama dengan OpenSL Android). Ganti OpenAL.framework Apple (deprecated,
# lain perangai). config.h kita didahulukan supaya sumber OpenAL Soft tak ambil config.h Android. Flag macam
# thirdparty.csv (-ffinite-math-only), tanpa -DANDROID; ralat C lama clang baru (fungsi tanpa prototaip, int<->penunjuk)
# kekal amaran macam clang NDK asal.
set(OALSOFT ${GAME}/thirdparty/openal-soft-1.15.1)
add_library(openal_sdl OBJECT ${SHARED}/openal/openal_sdl.c)
target_include_directories(openal_sdl PRIVATE
  ${SHARED}/openal ${SHARED}/include
  ${OALSOFT} ${OALSOFT}/OpenAL32/Include ${OALSOFT}/include
  ${GAME}/src/OSWrapper ${GAME}/src/OSWrapper/OAL/Soft/Include)
target_compile_options(openal_sdl PRIVATE ${GAME_FLAGS} -ffinite-math-only
  -Wno-error=implicit-function-declaration -Wno-error=implicit-int -Wno-error=int-conversion
  -Wno-error=incompatible-function-pointer-types -Wno-error=incompatible-pointer-types)
target_link_libraries(openal_sdl PRIVATE SDL2::SDL2-static)
set_property(SOURCE ${SHARED}/openal/openal_sdl.c APPEND PROPERTY OBJECT_DEPENDS
             ${SHARED}/openal/alc_sdl.c ${SHARED}/openal/config.h ${SHARED}/include/mc_audio.h)

# Kod platform dikongsi lain (C++17, sama untuk semua platform): cache muat GTA (MODELS\MINFO.BIN, CINFO.BIN) ikut
# suis SA-MP + cop data, dipanggil dari main() dan OS_FileOpen (platform/shared/cache).
add_library(mc_shared OBJECT ${SHARED}/cache/mc_cache.cpp)
target_include_directories(mc_shared PRIVATE ${SHARED}/include)
set_target_properties(mc_shared PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)

# Client SA-MP (mc/samp, sama untuk semua platform): teras tanpa kod GTA (core) + jambatan yang panggil GTA ikut nama
# (game_mobile). Tiada hook: GTA panggil kita lewat pintu satu baris (mc/doors, ditampal ke salinan, units.py). Header
# GTA dipakai, jadi flag ABI sama dengan game (char tak bertanda, tanpa RTTI/exception, mc_ios_compat.h).
# RakNet edisi RakSAMP (mc/samp/vendor/raknet, dari client Android lama; GPL v2 "or later"): jabat tangan + penyulitan
# SA-MP 0.3.7. Folder compat/ ganti main.h lama + malloc.h (Darwin). char tak bertanda macam Android ARM (client lama).
file(GLOB MC_RAKNET_SOURCES CONFIGURE_DEPENDS ${MC_SAMP}/vendor/raknet/*.cpp ${MC_SAMP}/vendor/raknet/SAMP/*.cpp)
add_library(mc_raknet OBJECT ${MC_RAKNET_SOURCES})
target_include_directories(mc_raknet PRIVATE ${MC_SAMP}/vendor/compat ${MC_SAMP}/vendor/raknet)
target_compile_options(mc_raknet PRIVATE -funsigned-char -w)
# RakNet ada ~216 assert() standard. Build kita tiada NDEBUG (-O2 -g ikut game asal), jadi semuanya aktif: assert gagal
# = abort app (contoh baca 0 bait dari paket server). Build release client Android lama (CMake Release/RelWithDebInfo)
# takrif NDEBUG, jadi di sana assert mati. Ikut client lama, untuk RakNet sahaja. RakAssert dah kosong tanpa _DEBUG.
target_compile_definitions(mc_raknet PRIVATE NDEBUG)
set_target_properties(mc_raknet PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS ON)

file(GLOB MC_SAMP_SOURCES CONFIGURE_DEPENDS ${MC_SAMP}/core/*.cpp ${MC_SAMP}/game_mobile/*.cpp)
add_library(mc_samp OBJECT ${MC_SAMP_SOURCES})
target_include_directories(mc_samp PRIVATE ${GAME_INCLUDES} ${MC_SAMP}/include ${DOORS} ${SHARED}/include
  ${MC_SAMP}/vendor/raknet ${MC_SAMP}/vendor/compat)
target_compile_definitions(mc_samp PRIVATE ${GAME_DEFINES})
target_compile_options(mc_samp PRIVATE ${GAME_FLAGS})

# Penyahkod Ogg Vorbis PlayAudioStream (S17b, mc/samp/vendor/xiph: libogg + libvorbis Xiph tak diubah, satu unit C).
# MP3 = dr_mp3 (header dalam mc/samp/core/audio_decoder.cpp).
add_library(mc_vorbis OBJECT ${MC_SAMP}/vendor/xiph/mc_vorbis.c)
target_include_directories(mc_vorbis PRIVATE ${MC_SAMP}/vendor/xiph/include)
target_compile_options(mc_vorbis PRIVATE -w)
set_target_properties(mc_vorbis PROPERTIES C_STANDARD 11 C_EXTENSIONS ON)

# TLS untuk lagu https:// (S19c, mc/samp/vendor/mbedtls: Mbed TLS tak diubah + mc_tls.c kita). Akar sijil: assets/mcui/ca
file(GLOB MC_TLS_SOURCES CONFIGURE_DEPENDS ${MC_SAMP}/vendor/mbedtls/src/*.c)
add_library(mc_tls OBJECT ${MC_SAMP}/vendor/mbedtls/mc_tls.c ${MC_TLS_SOURCES})
target_include_directories(mc_tls PRIVATE ${MC_SAMP}/vendor/mbedtls/include ${MC_SAMP}/vendor/mbedtls/src)
target_compile_options(mc_tls PRIVATE -w)
set_target_properties(mc_tls PROPERTIES C_STANDARD 11 C_EXTENSIONS ON)

# zlib 1.1.3 + libpng 1.6.34 baca TARGET_OS_MAC sebagai Mac Klasik: include/mc_ios_no_classic_mac.h
foreach(src IN LISTS THIRDPARTY_SOURCES)
  if(src MATCHES "/thirdparty/(zlib-1\\.1\\.3|libpng-1\\.6\\.34)/")
    set_property(SOURCE ${src} APPEND PROPERTY COMPILE_OPTIONS
                 -include ${CMAKE_CURRENT_SOURCE_DIR}/include/mc_ios_no_classic_mac.h)
  endif()
endforeach()

set_property(SOURCE ${GAME}/src/RWMBR/SDK/tool/png/rtpng.cpp APPEND PROPERTY COMPILE_OPTIONS
             -include ${CMAKE_CURRENT_SOURCE_DIR}/include/rtpng_compat.h)

# MalayCity.app
set(MC_VERSION "0.1.0" CACHE STRING "App version (CFBundleShortVersionString)")
set(MC_BUILD "1" CACHE STRING "Build number (CFBundleVersion); CI uses the run number")
set(MC_BUNDLE_ID "com.eeykal46.malaycity" CACHE STRING "Bundle ID")
execute_process(COMMAND xcrun --sdk iphoneos --show-sdk-version OUTPUT_VARIABLE MC_SDK_VERSION
                OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
configure_file(app/Info.plist.in ${CMAKE_BINARY_DIR}/Info.plist @ONLY)

# Launcher (platform/ios/launcher: Swift + WKWebView, dari MALAYCITY_FULL/ios). swiftc dipanggil terus jadi SATU fail
# objek (whole module), dan clang++ kekal pemaut: peraturan Swift CMake lama compile Swift dalam langkah link, yang
# perlukan swiftc jadi pemaut untuk 700+ objek C++. Runtime Swift ada dalam iOS (/usr/lib/swift, iOS 12.2+); pustaka
# keserasian statik (libswiftCompatibility*.a) dari toolchain.
file(GLOB MC_LAUNCHER_SWIFT CONFIGURE_DEPENDS
     ${CMAKE_CURRENT_SOURCE_DIR}/launcher/*.swift ${CMAKE_CURRENT_SOURCE_DIR}/launcher/Bridge/*.swift
     ${CMAKE_CURRENT_SOURCE_DIR}/platform/*.swift)  # platform: sesi audio iOS, lapisan UI mcui (WKWebView)
execute_process(COMMAND xcrun --sdk iphoneos --show-sdk-path OUTPUT_VARIABLE MC_SDK_PATH
                OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
execute_process(COMMAND xcrun --sdk iphoneos --find swiftc OUTPUT_VARIABLE MC_SWIFTC
                OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
if(NOT MC_SDK_PATH OR NOT MC_SWIFTC)
  message(FATAL_ERROR "xcrun could not find the iPhoneOS SDK or swiftc: the Swift launcher needs Xcode")
endif()
get_filename_component(MC_SWIFT_BIN ${MC_SWIFTC} DIRECTORY)
get_filename_component(MC_SWIFT_LIB_TOOLCHAIN ${MC_SWIFT_BIN}/../lib/swift/iphoneos ABSOLUTE)
message(STATUS "swiftc: ${MC_SWIFTC}")
message(STATUS "Swift libraries: ${MC_SDK_PATH}/usr/lib/swift, ${MC_SWIFT_LIB_TOOLCHAIN}")
set(MC_LAUNCHER_OBJ ${CMAKE_BINARY_DIR}/launcher/MCLauncher.o)
add_custom_command(OUTPUT ${MC_LAUNCHER_OBJ}
  COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/launcher
  COMMAND ${MC_SWIFTC} -sdk ${MC_SDK_PATH} -target arm64-apple-ios${CMAKE_OSX_DEPLOYMENT_TARGET}
          -swift-version 5 -O -g -whole-module-optimization -parse-as-library -module-name MalayCityLauncher
          -import-objc-header ${CMAKE_CURRENT_SOURCE_DIR}/launcher/mc_launcher_swift.h
          -emit-object -o ${MC_LAUNCHER_OBJ} ${MC_LAUNCHER_SWIFT}
  DEPENDS ${MC_LAUNCHER_SWIFT} ${CMAKE_CURRENT_SOURCE_DIR}/launcher/mc_launcher_swift.h
  COMMENT "Swift: launcher (${CMAKE_OSX_DEPLOYMENT_TARGET}, whole module)"
  VERBATIM)
set_source_files_properties(${MC_LAUNCHER_OBJ} PROPERTIES EXTERNAL_OBJECT TRUE GENERATED TRUE)

# Fail dalam bundle, susunan sama dengan APK Android: MalayCity.app/assets/launcher/index.html (+ media/), dan fail APK
# GTA dalam MalayCity.app/assets/ (pilihan, MC_APK_ASSETS: hak cipta Rockstar, tak pernah masuk repo ni).
set(MC_BUNDLE_FILES "")
file(GLOB_RECURSE MC_LAUNCHER_ASSETS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/launcher/assets/*)
foreach(f IN LISTS MC_LAUNCHER_ASSETS)
  file(RELATIVE_PATH rel ${CMAKE_CURRENT_SOURCE_DIR}/launcher ${f})
  get_filename_component(dir ${rel} DIRECTORY)
  set_source_files_properties(${f} PROPERTIES MACOSX_PACKAGE_LOCATION ${dir} HEADER_FILE_ONLY TRUE)
  list(APPEND MC_BUNDLE_FILES ${f})
endforeach()

# UI dalam game (mc/ui/mcui -> MalayCity.app/assets/mcui, sebelah assets/launcher: mcui guna fon ../launcher/media) dan
# skrip launcher yang dikongsi semua platform (platform/shared/launcher -> MalayCity.app/assets/shared).
file(GLOB_RECURSE MC_UI_ASSETS CONFIGURE_DEPENDS ${MC_UI}/mcui/*)
foreach(f IN LISTS MC_UI_ASSETS)
  file(RELATIVE_PATH rel ${MC_UI} ${f})
  get_filename_component(dir assets/${rel} DIRECTORY)
  set_source_files_properties(${f} PROPERTIES MACOSX_PACKAGE_LOCATION ${dir} HEADER_FILE_ONLY TRUE)
  list(APPEND MC_BUNDLE_FILES ${f})
endforeach()
file(GLOB MC_SHARED_LAUNCHER CONFIGURE_DEPENDS ${SHARED}/launcher/*.js)
foreach(f IN LISTS MC_SHARED_LAUNCHER)
  set_source_files_properties(${f} PROPERTIES MACOSX_PACKAGE_LOCATION assets/shared HEADER_FILE_ONLY TRUE)
  list(APPEND MC_BUNDLE_FILES ${f})
endforeach()

# MC_APK_ASSETS: folder assets APK MALAYCITY (mobile/app/src/main/assets). Yang dibundle HANYA fail yang tersenarai
# dalam assetfile.txt (fail GTA: Fonts, Text, Textures, data, audio, scache*, ...) + assetfile.txt sendiri; launcher/,
# cef/, mcui/ dan settings.ini Android tak ikut.
set(MC_APK_ASSETS "" CACHE PATH "APK assets folder (GTA files) to bundle into MalayCity.app/assets; empty = none")
if(MC_APK_ASSETS)
  if(NOT EXISTS ${MC_APK_ASSETS}/assetfile.txt)
    message(FATAL_ERROR "MC_APK_ASSETS: no assetfile.txt in ${MC_APK_ASSETS}")
  endif()
  file(STRINGS ${MC_APK_ASSETS}/assetfile.txt MC_APK_LIST)
  # assetfile.txt asal senaraikan dirinya sendiri (baris kedua): satu salinan sahaja
  set(MC_APK_CANDIDATES assetfile.txt ${MC_APK_LIST})
  list(TRANSFORM MC_APK_CANDIDATES STRIP)
  list(REMOVE_DUPLICATES MC_APK_CANDIDATES)
  set(MC_APK_PRESENT 0)
  set(MC_APK_MISSING "")
  foreach(rel IN LISTS MC_APK_CANDIDATES)
    string(STRIP "${rel}" rel)
    if(rel STREQUAL "" OR rel MATCHES "^[0-9]+$" OR rel MATCHES "(^|/)\\.\\.(/|$)")
      continue()  # baris pertama ialah bilangan fail
    endif()
    set(f ${MC_APK_ASSETS}/${rel})
    if(NOT EXISTS ${f} OR IS_DIRECTORY ${f})
      list(APPEND MC_APK_MISSING ${rel})
      continue()
    endif()
    get_filename_component(dir assets/${rel} DIRECTORY)
    set_source_files_properties(${f} PROPERTIES MACOSX_PACKAGE_LOCATION ${dir} HEADER_FILE_ONLY TRUE)
    list(APPEND MC_BUNDLE_FILES ${f})
    math(EXPR MC_APK_PRESENT "${MC_APK_PRESENT} + 1")
  endforeach()
  list(LENGTH MC_APK_MISSING MC_APK_MISSING_N)
  message(STATUS "GTA APK files bundled: ${MC_APK_PRESENT}, missing: ${MC_APK_MISSING_N} ${MC_APK_MISSING}")
else()
  message(STATUS "GTA APK files: not bundled (MC_APK_ASSETS empty)")
endif()

# platform/mc_ios_launcher.c (hasil MAIN launcher) dicompile terus dalam MalayCity, bukan pustaka OBJECT: Ninja cuma
# salin fail MACOSX_PACKAGE_LOCATION ke bundle sebagai prasyarat objek milik target sendiri. Tanpa sekurang-kurangnya
# satu unit sendiri, assets/launcher tak pernah disalin (run CI 48069127650).
add_executable(MalayCity MACOSX_BUNDLE
  $<TARGET_OBJECTS:gtasa_game> $<TARGET_OBJECTS:gtasa_thirdparty>
  $<TARGET_OBJECTS:oswrapper_ios> $<TARGET_OBJECTS:system_ios> $<TARGET_OBJECTS:openal_sdl>
  $<TARGET_OBJECTS:mc_samp> $<TARGET_OBJECTS:mc_vorbis> $<TARGET_OBJECTS:mc_tls>
  $<TARGET_OBJECTS:mc_shared> $<TARGET_OBJECTS:mc_raknet>
  platform/mc_ios_launcher.c ${MC_LAUNCHER_OBJ} ${MC_BUNDLE_FILES})
set_target_properties(MalayCity PROPERTIES
  LINKER_LANGUAGE CXX
  MACOSX_BUNDLE_INFO_PLIST ${CMAKE_BINARY_DIR}/Info.plist)
# SDL2main: main() UIKit yang panggil SDL_main (main dalam SDL_ios.cpp). Bunyi: openal_sdl (OpenAL Soft game) + bunyi
# SDL (AudioToolbox/AVFoundation, dari SDL2-static). Tiada OpenAL.framework. UIKit, WebKit, Foundation, CryptoKit dan
# pustaka Swift dipaut sendiri lewat autolink dalam MCLauncher.o.
target_link_libraries(MalayCity PRIVATE SDL2::SDL2main SDL2::SDL2-static
                      "$<LINK_LIBRARY:FRAMEWORK,OpenGLES>" "$<LINK_LIBRARY:FRAMEWORK,AVFoundation>"
                      "$<LINK_LIBRARY:FRAMEWORK,CoreFoundation>" "$<LINK_LIBRARY:FRAMEWORK,WebKit>")
target_link_options(MalayCity PRIVATE -Wl,-dead_strip
                    -L${MC_SDK_PATH}/usr/lib/swift -L${MC_SWIFT_LIB_TOOLCHAIN} -Wl,-rpath,/usr/lib/swift)
