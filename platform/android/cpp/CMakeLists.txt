# CMake, platform/android/cpp/CMakeLists.txt, Android armeabi-v7a (32-bit) + arm64-v8a (64-bit), Android 5.0+ (API 21).
# Bahagian enjin yang sama di semua platform (unit GTA, SDL2, bunyi, SA-MP) datang dari platform/shared/cmake/engine.cmake. Di sini:
# lapisan Android (OS wrapper SDL, log + crash, jambatan JNI) dan libmalaycity.so. Dipanggil oleh Gradle
# (platform/android/app/build.gradle) sekali untuk setiap ABI; terus pun boleh:
#
#   cmake -S platform/android/cpp -B build/android64 -G Ninja -DCMAKE_TOOLCHAIN_FILE=$NDK/build/cmake/android.toolchain.cmake \
#         -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=21 -DANDROID_STL=c++_static
#   ninja -C build/android64 malaycity
cmake_minimum_required(VERSION 3.22)
project(malaycity C CXX)

if(NOT ANDROID)
  message(FATAL_ERROR "This build is for Android only: use the toolchain file of the NDK")
endif()

# __android_log_print game -> log.txt (header NDK sebenar, jni.h, EGL dan GLES2 juga datang dari NDK). Tanpa _FORTIFY_SOURCE NDK
# baru: build asal tiada (tools/cc.sh), dan ia tutup app untuk tulisan lebih beberapa bait yang game asal buat tanpa kesan.
set(MC_PLATFORM_FLAGS -U_FORTIFY_SOURCE "SHELL:-include ${CMAKE_CURRENT_SOURCE_DIR}/mc_android_compat.h")
include(${CMAKE_CURRENT_SOURCE_DIR}/../../shared/cmake/engine.cmake)

# OS wrapper GTA + lapisan SDL (unity build, platform/shared/oswrapper + SDL_android.cpp) + stub servis Android asal
add_library(oswrapper_android OBJECT OSWrapperAndroid.cpp ${SHARED}/oswrapper/os_services.cpp)
mc_wrapper_target(oswrapper_android)
target_include_directories(oswrapper_android PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${SHARED}/oswrapper)

# Bahagian Android untuk log + crash, maklumat telefon, fail dalam APK, dan jambatan JNI (dipisah dari header GTA)
set(MC_BUILD "0" CACHE STRING "Build number (versionCode); CI uses the run number")
add_library(system_android OBJECT mc_android_system.c mc_android_crash.c mc_android_jni.cpp)
target_include_directories(system_android PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${SHARED}/include ${MC_SAMP}/include)
target_compile_definitions(system_android PRIVATE MC_BUILD="${MC_BUILD}")
target_link_libraries(system_android PRIVATE SDL2::SDL2-static)
set_target_properties(system_android PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS ON C_STANDARD 11)
if(TARGET mc_malaycity)
  target_sources(system_android PRIVATE mc_android_web.cpp)  # halaman CEF: Java web/WebPages.java
  target_include_directories(system_android PRIVATE ${MC_MALAYCITY}/include)
endif()

add_library(malaycity SHARED ${MC_ENGINE_OBJECTS} $<TARGET_OBJECTS:oswrapper_android> $<TARGET_OBJECTS:system_android>)
set_target_properties(malaycity PROPERTIES LINKER_LANGUAGE CXX)
target_link_libraries(malaycity PRIVATE SDL2::SDL2-static EGL GLESv2 OpenSLES android log dl m)
# Telefon Android 15+ dengan muka surat memori 16 KB: jajaran 64-bit 16 KB (32-bit tak terlibat)
if(ANDROID_ABI MATCHES "64")
  target_link_options(malaycity PRIVATE -Wl,-z,max-page-size=16384)
endif()
# Fungsi C++ dalam laporan crash datang dari .symtab, bukan simbol eksport: hanya JNI + SDL yang perlu dieksport, jadi panggilan
# antara fungsi game terus (tiada PLT, tiada GOT) dan fail lebih kecil
target_link_options(malaycity PRIVATE -Wl,-Bsymbolic -Wl,--gc-sections -Wl,--build-id=sha1
                    -Wl,--version-script=${CMAKE_CURRENT_SOURCE_DIR}/malaycity.map)
set_property(TARGET malaycity APPEND PROPERTY LINK_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/malaycity.map)

# Salinan penuh dengan maklumat debug disimpan (artifact CI, untuk baca alamat crash: tools/ci/android_symbolize.py); yang masuk APK
# dibuang maklumat debug sahaja, .symtab kekal supaya crash.txt ada nama fungsi (Gradle: keepDebugSymbols, tak dibuang lagi).
set(MC_SYMBOLS_DIR "" CACHE PATH "Folder for the unstripped library, empty = <build>/symbols")
if(NOT MC_SYMBOLS_DIR)
  set(MC_SYMBOLS_DIR ${CMAKE_BINARY_DIR}/symbols)
endif()
add_custom_command(TARGET malaycity POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E make_directory ${MC_SYMBOLS_DIR}/${ANDROID_ABI}
  COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:malaycity> ${MC_SYMBOLS_DIR}/${ANDROID_ABI}/libmalaycity.so
  COMMAND ${CMAKE_STRIP} --strip-debug $<TARGET_FILE:malaycity>
  VERBATIM)
