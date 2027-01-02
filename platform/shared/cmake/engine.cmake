# CMake, platform/shared/cmake/engine.cmake, semua platform (iOS arm64, Android armeabi-v7a + arm64-v8a, PC).
# Bahagian enjin yang SAMA di setiap platform: unit GTA (pintu source/doors ditampal), SDL2, bunyi, client SA-MP, RakNet, Vorbis, TLS dan
# cache muat, dengan flag yang sama. platform/<nama>/CMakeLists.txt tetapkan sasaran, include() fail ni, kemudian tambah lapisan
# platform sendiri dan paut semua objek jadi app. Jadi satu perubahan di sini kena semua platform.
#
# Platform tetapkan dulu (pilihan):
#   MC_PLATFORM_INCLUDES     folder header yang platform sediakan untuk unit GTA (iOS: jni.h, android/log.h, EGL, GLES2)
#   MC_PLATFORM_FLAGS        flag tambahan untuk semua unit GTA + lapisan OS wrapper
#   MC_PLATFORM_DEFINES      makro tambahan untuk semua unit GTA + lapisan OS wrapper
#   MC_PLATFORM_OWN_FLAGS    flag tambahan untuk kod kita + RakNet sahaja (PC: fungsi POSIX yang Windows tiada)
#   MC_PC_CONTROLS           ON = papan kekunci + tetikus macam GTA SA PC (source/controls). Telefon: tiada
#   SDL_*                    pilihan SDL2 platform (contoh SDL_HIDAPI)
# Fail ni beri:
#   GAME_INCLUDES GAME_FLAGS GAME_DEFINES, GAME GAME_SRC DOORS SHARED MC_SAMP MC_UI OALSOFT
#   MC_ENGINE_OBJECTS        objek semua bahagian enjin, untuk dipaut
#   mc_wrapper_target(<t>)   flag + include untuk pustaka objek OS wrapper platform (unity build ANDFile.cpp dan rakan-rakan)

get_filename_component(REPO ${CMAKE_CURRENT_LIST_DIR}/../../.. ABSOLUTE)
set(GAME ${REPO}/game/gtasa-android-matching)
set(DOORS ${REPO}/source/doors)
set(SHARED ${REPO}/platform/shared)  # kod platform yang dikongsi (bunyi, cache muat, OS wrapper, indeks fail)
set(MC_SAMP ${REPO}/source/samp)  # client SA-MP
set(MC_UI ${REPO}/source/ui)  # UI HTML: launcher + mcui
set(MC_CONTROLS ${REPO}/source/controls)  # kawalan PC
set(MC_GRAPHICS ${REPO}/source/graphics)  # lukisan PC
set(MC_MALAYCITY ${REPO}/source/malaycity)  # sistem MALAYCITY: CEF, ...
if(WIN32 AND CMAKE_SIZEOF_VOID_P EQUAL 8)
  set(GAME_SRC ${CMAKE_BINARY_DIR}/src)  # salinan yang units.py buat
else()
  set(GAME_SRC ${GAME}/src)
endif()
if(NOT EXISTS ${GAME}/config/units-arm64.csv)
  message(FATAL_ERROR "GTA source missing at ${GAME}: run git submodule update --init")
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

# Senarai unit dari config upstream; patch source/doors ditampal ke salinan dalam folder build.
file(GLOB_RECURSE DOOR_PATCHES CONFIGURE_DEPENDS ${DOORS}/*.patch)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
execute_process(COMMAND ${Python3_EXECUTABLE} -B ${SHARED}/cmake/units.py ${GAME} ${GAME_SRC} ${CMAKE_BINARY_DIR} ${DOORS}
                OUTPUT_FILE ${CMAKE_BINARY_DIR}/units.cmake RESULT_VARIABLE UNITS_RESULT)
if(UNITS_RESULT)
  message(FATAL_ERROR "units.py failed")
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
             ${GAME}/config/units-arm64.csv ${GAME}/config/thirdparty.csv ${SHARED}/cmake/units.py ${DOOR_PATCHES})
include(${CMAKE_BINARY_DIR}/units.cmake)

set(GAME_INCLUDES
  ${MC_PLATFORM_INCLUDES}
  ${GAME_SRC} ${GAME_SRC}/OSWrapper ${GAME_SRC}/OSWrapper/OS_AND/BUILD/jnilibs
  ${GAME}/thirdparty/nvidia-tegra ${GAME}/thirdparty ${GAME}/thirdparty/jpeg-6b
  ${GAME}/thirdparty/zlib-1.1.3 ${GAME}/thirdparty/libpng-1.6.34 ${GAME}/thirdparty/mpg123-1.13.3/Mobile)

# Flag build asal arm64 (tools/cc.sh: -fno-strict-aliasing -fno-math-errno -ffp-contract=fast, C++ tanpa exception
# dan RTTI), sama untuk 32-bit. char tak bertanda macam Android ARM (ABI Apple dan x86: bertanda), supaya logik game sama tepat.
set(GAME_FLAGS
  -funsigned-char -fno-strict-aliasing -fno-math-errno -ffp-contract=fast -w
  "SHELL:-include ${SHARED}/include/mc_game_compat.h"
  $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions>
  $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti>
  ${MC_PLATFORM_FLAGS})
set(GAME_DEFINES PNG_ARM_NEON_OPT=0 ${MC_PLATFORM_DEFINES} $<$<BOOL:${MC_PC_CONTROLS}>:MC_PC_CONTROLS>)

# Semua bahagian ialah pustaka OBJECT dan dipaut terus ke app (macam port Linux, dan macam libGTASA.so yang paut setiap
# objek): tiada arkib statik, jadi pemula statik setiap unit ikut serta walaupun tiada siapa rujuk unitnya.

# game + RenderWare: -ffinite-math-only macam cc.sh (unit bukan pustaka)
add_library(gtasa_game OBJECT ${GAME_SOURCES})
target_compile_options(gtasa_game PRIVATE ${GAME_FLAGS} -ffinite-math-only)

# zlib, libjpeg, libpng, mpg123: flag per-pustaka dari thirdparty.csv (units.py)
add_library(gtasa_thirdparty OBJECT ${THIRDPARTY_SOURCES})
target_compile_options(gtasa_thirdparty PRIVATE ${GAME_FLAGS})

foreach(t gtasa_game gtasa_thirdparty)
  target_include_directories(${t} PRIVATE ${GAME_INCLUDES})
  target_compile_definitions(${t} PRIVATE ${GAME_DEFINES})
endforeach()

# SDL2 2.32.10 (deps/SDL2, submodule), static: tetingkap + konteks GLES2, sentuhan, gamepad, bunyi, kitar hayat
if(NOT EXISTS ${REPO}/deps/SDL2/CMakeLists.txt)
  message(FATAL_ERROR "SDL2 missing at ${REPO}/deps/SDL2: run git submodule update --init")
endif()
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST OFF CACHE BOOL "" FORCE)
set(SDL_VULKAN OFF CACHE BOOL "" FORCE)
set(SDL2_DISABLE_INSTALL ON CACHE BOOL "" FORCE)
set(SDL2_DISABLE_UNINSTALL ON CACHE BOOL "" FORCE)
add_subdirectory(${REPO}/deps/SDL2 ${CMAKE_BINARY_DIR}/SDL2)

# OS wrapper GTA + lapisan SDL platform: unity build, unit platform asal (build release, NDEBUG)
function(mc_wrapper_target t)
  target_include_directories(${t} PRIVATE ${GAME_INCLUDES} ${SHARED}/include ${MC_SAMP}/include)
  target_compile_options(${t} PRIVATE ${GAME_FLAGS} ${MC_PLATFORM_OWN_FLAGS} -ffinite-math-only)
  target_compile_definitions(${t} PRIVATE ${GAME_DEFINES} NDEBUG)
  target_link_libraries(${t} PRIVATE SDL2::SDL2-static)
  if(TARGET mc_malaycity)
    target_include_directories(${t} PRIVATE ${MC_MALAYCITY}/include)
    target_compile_definitions(${t} PRIVATE MC_MALAYCITY)  # oswrapper/os_run.inl menghidupkannya
  endif()
endfunction()

# Bunyi: OpenAL Soft 1.15.1 GAME (game/.../thirdparty, sama dengan libGTASA Android: pencampur, HRTF, tetapan War
# Drum) dalam satu unit macam OpenALSoftInt.c asal, tanpa backend Android; keluaran lewat backend SDL kita
# (platform/shared/openal/alc_sdl.c, format sama dengan OpenSL Android). config.h kita didahulukan supaya sumber OpenAL
# Soft tak ambil config.h Android. Flag macam thirdparty.csv (-ffinite-math-only), tanpa ANDROID (backend OpenSL); ralat C
# lama clang baru (fungsi tanpa prototaip, int<->penunjuk) kekal amaran macam clang NDK asal.
set(OALSOFT ${GAME}/thirdparty/openal-soft-1.15.1)
add_library(openal_sdl OBJECT ${SHARED}/openal/openal_sdl.c)
target_include_directories(openal_sdl PRIVATE
  ${SHARED}/openal ${SHARED}/include
  ${OALSOFT} ${OALSOFT}/OpenAL32/Include ${OALSOFT}/include
  ${GAME_SRC}/OSWrapper ${GAME_SRC}/OSWrapper/OAL/Soft/Include)
target_compile_options(openal_sdl PRIVATE ${GAME_FLAGS} -ffinite-math-only -UANDROID
  -Wno-error=implicit-function-declaration -Wno-error=implicit-int -Wno-error=int-conversion
  -Wno-error=incompatible-function-pointer-types -Wno-error=incompatible-pointer-types)
target_link_libraries(openal_sdl PRIVATE SDL2::SDL2-static)
set_property(SOURCE ${SHARED}/openal/openal_sdl.c APPEND PROPERTY OBJECT_DEPENDS
             ${SHARED}/openal/alc_sdl.c ${SHARED}/openal/config.h ${SHARED}/include/mc_audio.h)

# Kod platform dikongsi tanpa header GTA (C++17): cache muat GTA (MODELS\MINFO.BIN, CINFO.BIN) ikut suis SA-MP + cop data, indeks
# fail data (huruf besar/kecil tak dikira), hasil launcher (PLAY), log + fail log lama + laporan crash, skrin muat, mikrofon.
add_library(mc_shared OBJECT ${SHARED}/cache/mc_cache.cpp ${SHARED}/files/mc_files.cpp ${SHARED}/launcher/mc_launcher.c
            ${SHARED}/loading/mc_loading.cpp ${SHARED}/microphone/mc_microphone.cpp ${SHARED}/microphone/mc_microphone_test.cpp
            ${SHARED}/system/mc_log.c)
if(NOT WIN32)
  target_sources(mc_shared PRIVATE ${SHARED}/system/mc_crash_posix.c)  # PC: platform/pc/cpp/mc_pc_crash.c
endif()
target_include_directories(mc_shared PRIVATE ${SHARED}/include ${MC_SAMP}/include)
target_compile_options(mc_shared PRIVATE ${MC_PLATFORM_OWN_FLAGS})
set_target_properties(mc_shared PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)

# Client SA-MP (source/samp): teras tanpa kod GTA (core) + jambatan yang panggil GTA ikut nama (game_mobile). Tiada hook: GTA panggil
# kita lewat pintu satu baris (source/doors, ditampal ke salinan, units.py). Header GTA dipakai, jadi flag ABI sama dengan game.
# RakNet edisi RakSAMP (source/samp/vendor/raknet, dari client Android lama; GPL v2 "or later"): jabat tangan + penyulitan
# SA-MP 0.3.7. Folder compat/ ganti main.h lama + malloc.h (Darwin). char tak bertanda macam Android ARM (client lama).
file(GLOB MC_RAKNET_SOURCES CONFIGURE_DEPENDS ${MC_SAMP}/vendor/raknet/*.cpp ${MC_SAMP}/vendor/raknet/SAMP/*.cpp)
if(WIN32)
  list(FILTER MC_RAKNET_SOURCES EXCLUDE REGEX "/LinuxStrings\\.cpp$")  # _stricmp dan _strnicmp: pustaka C Windows sudah ada
endif()
add_library(mc_raknet OBJECT ${MC_RAKNET_SOURCES})
target_include_directories(mc_raknet PRIVATE ${MC_SAMP}/vendor/compat ${MC_SAMP}/vendor/raknet)
target_compile_options(mc_raknet PRIVATE -funsigned-char -w ${MC_PLATFORM_OWN_FLAGS})
# RakNet ada ~216 assert() standard. Build kita tiada NDEBUG (-O2 -g ikut game asal), jadi semuanya aktif: assert gagal
# = abort app (contoh baca 0 bait dari paket server). Build release client Android lama (CMake Release/RelWithDebInfo)
# takrif NDEBUG, jadi di sana assert mati. Ikut client lama, untuk RakNet sahaja. RakAssert dah kosong tanpa _DEBUG.
target_compile_definitions(mc_raknet PRIVATE NDEBUG)
set_target_properties(mc_raknet PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS ON)

file(GLOB MC_SAMP_SOURCES CONFIGURE_DEPENDS ${MC_SAMP}/core/*.cpp ${MC_SAMP}/game_mobile/*.cpp)
add_library(mc_samp OBJECT ${MC_SAMP_SOURCES})
target_include_directories(mc_samp PRIVATE ${GAME_INCLUDES} ${MC_SAMP}/include ${DOORS} ${SHARED}/include
  ${MC_SAMP}/vendor/raknet ${MC_SAMP}/vendor/compat ${MC_SAMP}/vendor/sampvoice/include ${MC_SAMP}/vendor/sampvoice/compat)
target_compile_definitions(mc_samp PRIVATE ${GAME_DEFINES})
target_compile_options(mc_samp PRIVATE ${GAME_FLAGS} ${MC_PLATFORM_OWN_FLAGS})

# Sistem MALAYCITY (source/malaycity) di atas client SA-MP, tanpa header GTA. Tanpa folder tu app ialah SA-MP asal sahaja. Platform menyediakan
# mc_web_command (source/malaycity/include/mc_web.h)
if(EXISTS ${MC_MALAYCITY})
  file(GLOB MC_MALAYCITY_SOURCES CONFIGURE_DEPENDS ${MC_MALAYCITY}/*/*.cpp)
  add_library(mc_malaycity OBJECT ${MC_MALAYCITY_SOURCES})
  target_include_directories(mc_malaycity PRIVATE ${MC_MALAYCITY}/include ${MC_SAMP}/include ${MC_SAMP}/core)
  target_compile_options(mc_malaycity PRIVATE -Wall -Wextra ${MC_PLATFORM_OWN_FLAGS})
  set_target_properties(mc_malaycity PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
endif()

# Kawalan PC (source/controls): dipanggil oleh pintu CPad, kamera, senjata dan kenderaan. Header GTA dipakai, flag sama dengan game.
# Lukisan PC (source/graphics): dipanggil oleh pintu gambar dalaman GTA
if(MC_PC_CONTROLS)
  file(GLOB MC_CONTROLS_SOURCES CONFIGURE_DEPENDS ${MC_CONTROLS}/*.cpp ${MC_GRAPHICS}/*.cpp)
  add_library(mc_controls OBJECT ${MC_CONTROLS_SOURCES})
  target_include_directories(mc_controls PRIVATE ${GAME_INCLUDES} ${DOORS})
  target_compile_definitions(mc_controls PRIVATE ${GAME_DEFINES})
  target_compile_options(mc_controls PRIVATE ${GAME_FLAGS})
endif()

# Penyahkod Ogg Vorbis PlayAudioStream (S17b, source/samp/vendor/xiph: libogg + libvorbis Xiph tak diubah, satu unit C).
# MP3 = dr_mp3 (header dalam source/samp/core/audio_decoder.cpp).
add_library(mc_vorbis OBJECT ${MC_SAMP}/vendor/xiph/mc_vorbis.c)
target_include_directories(mc_vorbis PRIVATE ${MC_SAMP}/vendor/xiph/include)
target_compile_options(mc_vorbis PRIVATE -w)
set_target_properties(mc_vorbis PROPERTIES C_STANDARD 11 C_EXTENSIONS ON)

# TLS untuk lagu https:// (S19c, source/samp/vendor/mbedtls: Mbed TLS tak diubah + mc_tls.c kita). Akar sijil: assets/mcui/ca
file(GLOB MC_TLS_SOURCES CONFIGURE_DEPENDS ${MC_SAMP}/vendor/mbedtls/src/*.c)
add_library(mc_tls OBJECT ${MC_SAMP}/vendor/mbedtls/mc_tls.c ${MC_TLS_SOURCES})
target_include_directories(mc_tls PRIVATE ${MC_SAMP}/vendor/mbedtls/include ${MC_SAMP}/vendor/mbedtls/src)
target_compile_options(mc_tls PRIVATE -w)
set_target_properties(mc_tls PROPERTIES C_STANDARD 11 C_EXTENSIONS ON)

# Voice chat (M4, tools/vendor/update_voice.sh): teras SampVoice Plus tak diubah (C++20, perlukan exception; core/voice.cpp panggil C
# API dia), kodek opus dan pembuang bising mikrofon rnnoise. Nama compute_rnn ditukar macam CMake SampVoice Plus.
set(MC_VENDOR ${MC_SAMP}/vendor)
file(GLOB MC_VOICE_SOURCES CONFIGURE_DEPENDS ${MC_VENDOR}/sampvoice/src/*.cpp)
add_library(mc_voice OBJECT ${MC_VOICE_SOURCES})
target_include_directories(mc_voice PRIVATE ${MC_VENDOR}/sampvoice/include ${MC_VENDOR}/sampvoice/compat ${MC_VENDOR}/sampvoice/src
  ${MC_VENDOR}/opus/include ${MC_VENDOR}/rnnoise/include)
target_compile_options(mc_voice PRIVATE -w)
target_compile_definitions(mc_voice PRIVATE rnnoise_init=mc_rnnoise_restart)  # sampvoice/compat/rnnoise_restart.c
set_target_properties(mc_voice PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
file(GLOB_RECURSE MC_OPUS_SOURCES CONFIGURE_DEPENDS ${MC_VENDOR}/opus/*.c)
add_library(mc_opus OBJECT ${MC_OPUS_SOURCES})
target_include_directories(mc_opus PRIVATE ${MC_VENDOR}/opus ${MC_VENDOR}/opus/include ${MC_VENDOR}/opus/celt ${MC_VENDOR}/opus/silk
  ${MC_VENDOR}/opus/silk/float)
target_compile_definitions(mc_opus PRIVATE HAVE_CONFIG_H)
target_compile_options(mc_opus PRIVATE -w)
file(GLOB MC_RNNOISE_SOURCES CONFIGURE_DEPENDS ${MC_VENDOR}/rnnoise/src/*.c)
list(FILTER MC_RNNOISE_SOURCES EXCLUDE REGEX "/denoise\\.c$")  # dimasukkan oleh rnnoise_restart.c
add_library(mc_rnnoise OBJECT ${MC_RNNOISE_SOURCES} ${MC_VENDOR}/sampvoice/compat/rnnoise_restart.c)
target_include_directories(mc_rnnoise PRIVATE ${MC_VENDOR}/rnnoise/include ${MC_VENDOR}/rnnoise/src)
target_compile_definitions(mc_rnnoise PRIVATE compute_rnn=svplus_rnnoise_compute_rnn _USE_MATH_DEFINES)
target_compile_options(mc_rnnoise PRIVATE -w)
foreach(t mc_opus mc_rnnoise)
  set_target_properties(${t} PROPERTIES C_STANDARD 11 C_EXTENSIONS ON)
endforeach()

set(MC_ENGINE_OBJECTS
  $<TARGET_OBJECTS:gtasa_game> $<TARGET_OBJECTS:gtasa_thirdparty> $<TARGET_OBJECTS:openal_sdl> $<TARGET_OBJECTS:mc_shared>
  $<TARGET_OBJECTS:mc_samp> $<TARGET_OBJECTS:mc_raknet> $<TARGET_OBJECTS:mc_vorbis> $<TARGET_OBJECTS:mc_tls>
  $<TARGET_OBJECTS:mc_voice> $<TARGET_OBJECTS:mc_opus> $<TARGET_OBJECTS:mc_rnnoise>)
if(MC_PC_CONTROLS)
  list(APPEND MC_ENGINE_OBJECTS $<TARGET_OBJECTS:mc_controls>)
endif()
if(TARGET mc_malaycity)
  list(APPEND MC_ENGINE_OBJECTS $<TARGET_OBJECTS:mc_malaycity>)
endif()
