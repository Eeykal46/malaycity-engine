# CMake, platform/pc/CMakeLists.txt, Windows 10 ke atas: 32-bit (windows-x86.cmake) dan 64-bit (windows-x64.cmake), source yang sama.
# Bahagian enjin yang sama di semua platform (unit GTA, SDL2, bunyi, SA-MP) datang dari platform/shared/cmake/engine.cmake. Di sini:
# lapisan Windows (OS wrapper SDL + ANGLE, tetikus, log + crash, launcher) dan malaycity.exe. Dibina dengan llvm-mingw, di Linux (CI,
# ruang kerja) atau di Windows:
#
#   python3 tools/pc/get_deps.py deps_pc                     # pengkompil + ANGLE, versi dikunci
#   cmake -S platform/pc -B build/pc -G Ninja -DCMAKE_TOOLCHAIN_FILE=$PWD/platform/pc/cmake/windows-x86.cmake -DMC_LLVM_MINGW=$PWD/deps_pc/llvm-mingw
#   ninja -C build/pc malaycity
#   python3 platform/pc/package.py build/pc deps_pc <folder assets APK GTA> out/MALAYCITY
cmake_minimum_required(VERSION 3.22)
project(malaycity C CXX RC)

if(NOT WIN32)
  message(FATAL_ERROR "This build is for Windows only: use -DCMAKE_TOOLCHAIN_FILE=platform/pc/cmake/windows-x86.cmake or windows-x64.cmake")
endif()
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
  set(MC_BITS x64)
  set(MC_DLLTOOL_MACHINE i386:x86-64)
  set(MC_MANIFEST_CPU amd64)
else()
  set(MC_BITS x86)
  set(MC_DLLTOOL_MACHINE i386)
  set(MC_MANIFEST_CPU x86)
endif()

get_filename_component(MC_REPO ${CMAKE_CURRENT_SOURCE_DIR}/../.. ABSOLUTE)
set(MC_VERSION "0.1.0" CACHE STRING "App version")
set(MC_BUILD "0" CACHE STRING "Build number; CI uses the run number")

# _POSIX_THREAD_SAFE_FUNCTIONS: localtime_r dan rakan-rakannya dalam <time.h> mingw-w64
add_compile_definitions(_WIN32_WINNT=0x0A00 WINVER=0x0A00 WIN32_LEAN_AND_MEAN NOMINMAX _POSIX_THREAD_SAFE_FUNCTIONS=200112L)
# 32-bit: EBP kekal penunjuk bingkai dalam semua kod: jejak fungsi dalam crash.txt ikut rantai tu (mc_pc_crash.c), tanpa fail simbol di PC
# pemain. 64-bit: Windows sendiri ada jadual untuk setiap fungsi
add_compile_options($<$<COMPILE_LANGUAGE:C,CXX>:-fno-omit-frame-pointer>)

# Header NDK yang Windows tiada (jni.h, android/log.h: sama dengan iOS), EGL + OpenGL ES 2 Khronos dari SDL2
set(MC_PLATFORM_INCLUDES ${CMAKE_CURRENT_SOURCE_DIR}/include ${MC_REPO}/platform/shared/ndk ${MC_REPO}/deps/SDL2/src/video/khronos)
# SSE2: semua PC sejak 2004, dan matematik float yang tepat macam ARM (bukan x87 80-bit). Medan bit ikut susunan GCC/ARM, bukan Microsoft:
# struktur game yang dibaca dari fail mesti sama dengan Android. mc_pc_random.h: rand() 31 bit macam telefon.
set(MC_PLATFORM_FLAGS -msse2 -mfpmath=sse -mno-ms-bitfields "SHELL:-include ${CMAKE_CURRENT_SOURCE_DIR}/include/mc_pc_random.h")
# KHRONOS_STATIC: fungsi gl* dan egl* tanpa __declspec(dllimport), supaya eglGetProcAddress kita (SDL_pc.cpp) boleh menggantikan yang asal
set(MC_PLATFORM_DEFINES EGL_NO_PLATFORM_SPECIFIC_TYPES KHRONOS_STATIC)
set(MC_PLATFORM_OWN_FLAGS "SHELL:-include ${CMAKE_CURRENT_SOURCE_DIR}/include/mc_pc_posix.h")
set(MC_PC_CONTROLS ON)  # papan kekunci + tetikus macam GTA SA PC
include(${CMAKE_CURRENT_SOURCE_DIR}/../shared/cmake/engine.cmake)

# OS wrapper GTA + lapisan SDL (unity build, platform/shared/oswrapper + cpp/SDL_pc.cpp) + stub servis Android asal
add_library(oswrapper_pc OBJECT cpp/OSWrapperPC.cpp ${SHARED}/oswrapper/os_services.cpp cpp/mc_pc_game.cpp)
mc_wrapper_target(oswrapper_pc)
target_include_directories(oswrapper_pc PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/cpp ${SHARED}/oswrapper)

# Bahagian Windows untuk log + crash, maklumat PC, fail dalam assets/, UI, mikrofon, launcher (dipisah dari header GTA)
file(GLOB MC_PC_LAUNCHER CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/launcher/*.cpp)
add_library(system_pc OBJECT cpp/mc_pc_system.c cpp/mc_pc_fonts.c cpp/mc_pc_crash.c cpp/mc_pc_ui.cpp cpp/mc_pc_picture.cpp cpp/mc_pc_microphone.cpp cpp/key_bindings.cpp
            ${MC_PC_LAUNCHER})
target_include_directories(system_pc PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR}/cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/launcher ${CMAKE_CURRENT_SOURCE_DIR}/webview ${SHARED}/include ${MC_SAMP}/include ${MC_CONTROLS})
target_include_directories(system_pc SYSTEM PRIVATE ${MC_REPO}/deps/SDL2/src/video/khronos)
target_compile_definitions(system_pc PRIVATE MC_BUILD="${MC_BUILD}" MC_VERSION="${MC_VERSION}" ${MC_PLATFORM_DEFINES})
target_compile_options(system_pc PRIVATE ${MC_PLATFORM_OWN_FLAGS})
target_link_libraries(system_pc PRIVATE SDL2::SDL2-static)
set_target_properties(system_pc PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS ON C_STANDARD 11)
if(TARGET mc_malaycity)
  target_sources(system_pc PRIVATE cpp/mc_pc_web.cpp)  # halaman CEF
  target_include_directories(system_pc PRIVATE ${MC_MALAYCITY}/include)
endif()

# Pustaka import ANGLE daripada fail .def (tools/pc/make_gl_def.py). "@8" di hujung nama (stdcall) hanya wujud dalam Windows 32-bit
set(MC_ANGLE_LIBS "")
foreach(name libGLESv2 libEGL)
  set(lib ${CMAKE_BINARY_DIR}/angle/${name}.a)
  set(def ${CMAKE_BINARY_DIR}/angle/${name}.def)
  file(READ angle/${name}.def names)
  if(MC_BITS STREQUAL "x64")
    string(REGEX REPLACE "@[0-9]+" "" names "${names}")
  endif()
  file(CONFIGURE OUTPUT ${def} CONTENT "${names}" @ONLY)
  add_custom_command(OUTPUT ${lib}
    COMMAND ${MC_LLVM_MINGW}/bin/llvm-dlltool -m ${MC_DLLTOOL_MACHINE} --kill-at -d ${def} -l ${lib}
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/angle/${name}.def
    VERBATIM)
  list(APPEND MC_ANGLE_LIBS ${lib})
endforeach()
add_custom_target(angle_import DEPENDS ${MC_ANGLE_LIBS})

# Lapisan UI (WebView2): halaman web lutsinar, dalam gambar game atau atas tetingkap. Header Microsoft: tools/pc/get_deps.py
get_filename_component(MC_DEPS ${MC_LLVM_MINGW}/.. ABSOLUTE)
set(MC_WEBVIEW2 ${MC_DEPS}/webview2 CACHE PATH "Folder with WebView2.h and WebView2Loader.dll")
if(NOT EXISTS ${MC_WEBVIEW2}/WebView2.h)
  message(FATAL_ERROR "No ${MC_WEBVIEW2}/WebView2.h: run python3 tools/pc/get_deps.py <folder>, or set -DMC_WEBVIEW2")
endif()
add_library(webview_pc OBJECT webview/web_layer.cpp webview/web_pages.cpp webview/web_picture.cpp)
target_include_directories(webview_pc PUBLIC webview)
target_include_directories(webview_pc SYSTEM PRIVATE ${MC_WEBVIEW2} ${MC_REPO}/deps/SDL2/src/video/khronos)
target_compile_definitions(webview_pc PRIVATE ${MC_PLATFORM_DEFINES})
target_compile_options(webview_pc PRIVATE -msse2 -Wall -Wextra)
set_target_properties(webview_pc PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS ON)
set(MC_WEBVIEW_LIBS d3d11 dxgi runtimeobject)

# Bukti lapisan UI tanpa game (tools/pc/ui_check.py, CI pc_ui.yml): ninja -C build/pc ui_proof
add_executable(ui_proof EXCLUDE_FROM_ALL ${MC_REPO}/tools/pc/ui_proof/ui_proof.cpp $<TARGET_OBJECTS:webview_pc>)
add_dependencies(ui_proof angle_import)
target_include_directories(ui_proof PRIVATE webview)
target_include_directories(ui_proof SYSTEM PRIVATE ${MC_REPO}/deps/SDL2/src/video/khronos)
target_compile_definitions(ui_proof PRIVATE ${MC_PLATFORM_DEFINES})
target_compile_options(ui_proof PRIVATE -msse2 -Wall -Wextra)
set_target_properties(ui_proof PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS ON)
target_link_libraries(ui_proof PRIVATE SDL2::SDL2main SDL2::SDL2-static ${MC_ANGLE_LIBS} ${MC_WEBVIEW_LIBS} ole32 user32)
target_link_options(ui_proof PRIVATE -static)
# Lapisan yang sama dengan bahagian papan kekuncinya dalam game (cpp/mc_pc_ui.cpp), game palsu
add_executable(keys_proof EXCLUDE_FROM_ALL ${MC_REPO}/tools/pc/ui_proof/keys_proof.cpp cpp/mc_pc_ui.cpp cpp/mc_pc_web.cpp cpp/mc_pc_picture.cpp
               cpp/key_bindings.cpp $<TARGET_OBJECTS:webview_pc> $<TARGET_OBJECTS:mc_malaycity>)
add_dependencies(keys_proof angle_import)
target_include_directories(keys_proof PRIVATE webview cpp ${MC_REPO}/platform/shared/include ${MC_REPO}/source/samp/include ${MC_MALAYCITY}/include)
target_include_directories(keys_proof SYSTEM PRIVATE ${MC_REPO}/deps/SDL2/src/video/khronos)
target_compile_definitions(keys_proof PRIVATE ${MC_PLATFORM_DEFINES})
target_compile_options(keys_proof PRIVATE -msse2 -Wall -Wextra)
set_target_properties(keys_proof PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS ON)
target_link_libraries(keys_proof PRIVATE SDL2::SDL2main SDL2::SDL2-static ${MC_ANGLE_LIBS} ${MC_WEBVIEW_LIBS} ole32 user32)
target_link_options(keys_proof PRIVATE -static)
# Anti-Aliasing (source/graphics) dalam Direct3D sebenar, enjin palsu
add_executable(edges_proof EXCLUDE_FROM_ALL ${MC_REPO}/tools/pc/ui_proof/edges_proof.cpp ${MC_GRAPHICS}/smooth_edges.cpp)
add_dependencies(edges_proof angle_import)
target_include_directories(edges_proof SYSTEM PRIVATE ${MC_REPO}/deps/SDL2/src/video/khronos)
target_compile_definitions(edges_proof PRIVATE ${MC_PLATFORM_DEFINES} MC_PC_CONTROLS)
target_compile_options(edges_proof PRIVATE -msse2 -Wall -Wextra)
target_link_libraries(edges_proof PRIVATE ${MC_ANGLE_LIBS})
target_link_options(edges_proof PRIVATE -static)

set(MC_PC_APP ${CMAKE_CURRENT_SOURCE_DIR}/app)
configure_file(app/malaycity.rc.in ${CMAKE_BINARY_DIR}/malaycity.rc @ONLY)
configure_file(app/malaycity.manifest ${CMAKE_BINARY_DIR}/malaycity.manifest @ONLY)
set_property(SOURCE ${CMAKE_BINARY_DIR}/malaycity.rc PROPERTY OBJECT_DEPENDS "${MC_PC_APP}/malaycity.ico;${CMAKE_BINARY_DIR}/malaycity.manifest")

add_executable(malaycity WIN32 ${MC_ENGINE_OBJECTS} $<TARGET_OBJECTS:oswrapper_pc> $<TARGET_OBJECTS:system_pc> $<TARGET_OBJECTS:webview_pc>
               ${CMAKE_BINARY_DIR}/malaycity.rc)
add_dependencies(malaycity angle_import)
set_target_properties(malaycity PROPERTIES LINKER_LANGUAGE CXX)
target_link_libraries(malaycity PRIVATE SDL2::SDL2main SDL2::SDL2-static ${MC_ANGLE_LIBS} ${MC_WEBVIEW_LIBS}
                      winpthread winhttp bcrypt ws2_32 iphlpapi psapi winmm shell32 ole32 advapi32 user32 gdi32 dwmapi uuid)
# Pustaka C++ dan thread dipaut ke dalam exe: tiada DLL pengkompil perlu dihantar. Exe 32-bit: 4 GB ruang alamat pada Windows 64-bit (asal
# 2 GB). Tindanan thread utama 8 MB macam Android (asal Windows 1 MB).
target_link_options(malaycity PRIVATE -static -Wl,--large-address-aware -Wl,--stack,8388608 -Wl,--gc-sections)

# Salinan penuh dengan maklumat debug disimpan (artifact CI, untuk baca alamat crash: tools/ci/pc_symbolize.py); yang dihantar kepada
# pemain dibuang maklumat debug sahaja, jadual simbol kekal supaya crash.txt ada nama fungsi.
add_custom_command(TARGET malaycity POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/symbols
  COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:malaycity> ${CMAKE_BINARY_DIR}/symbols/malaycity.exe
  COMMAND ${MC_LLVM_MINGW}/bin/llvm-objcopy --strip-debug $<TARGET_FILE:malaycity>
  VERBATIM)

add_subdirectory(setup)  # MALAYCITY_Setup.exe
add_subdirectory(${MC_REPO}/tools/pc/samp_bot samp_bot)  # pemain kedua untuk ujian
