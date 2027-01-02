# CMake, platform/ios/CMakeLists.txt, iOS arm64 (iOS 15+).
# Bahagian enjin yang sama di semua platform (unit GTA, SDL2, bunyi, SA-MP) datang dari platform/shared/cmake/engine.cmake. Di sini:
# lapisan iOS (OS wrapper SDL, log, launcher Swift, mcui) dan MalayCity.app. .ipa dibungkus oleh CI (.github/workflows/ios.yml).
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

# Header yang iOS tiada: jni.h, android/log.h (platform/shared/ndk, sama dengan PC), EGL + GLES2 atas OpenGLES Apple (include/)
set(MC_PLATFORM_INCLUDES ${CMAKE_CURRENT_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR}/../shared/ndk)
set(MC_PLATFORM_DEFINES GLES_SILENCE_DEPRECATION)
set(SDL_HIDAPI OFF CACHE BOOL "" FORCE)  # gamepad lewat GameController.framework; HIDAPI iOS guna Bluetooth (perlu izin)
include(${CMAKE_CURRENT_SOURCE_DIR}/../shared/cmake/engine.cmake)

# OS wrapper GTA + lapisan SDL (unity build, platform/shared/oswrapper + platform/SDL_ios.cpp) + stub servis Android
add_library(oswrapper_ios OBJECT platform/OSWrapperIOS.cpp ${SHARED}/oswrapper/os_services.cpp platform/mc_ios_symbols.cpp)
mc_wrapper_target(oswrapper_ios)
target_include_directories(oswrapper_ios PRIVATE platform ${SHARED}/oswrapper)

# Folder rumah, model, memori, bahagian iOS untuk log + crash (dipisah dari header GTA)
add_library(system_ios OBJECT platform/mc_ios_system.c)
target_include_directories(system_ios PRIVATE ${SHARED}/include ${MC_SAMP}/include)

# zlib 1.1.3 + libpng 1.6.34 baca TARGET_OS_MAC sebagai Mac Klasik: include/mc_ios_no_classic_mac.h
foreach(src IN LISTS THIRDPARTY_SOURCES)
  if(src MATCHES "/thirdparty/(zlib-1\\.1\\.3|libpng-1\\.6\\.34)/")
    set_property(SOURCE ${src} APPEND PROPERTY COMPILE_OPTIONS
                 -include ${CMAKE_CURRENT_SOURCE_DIR}/include/mc_ios_no_classic_mac.h)
  endif()
endforeach()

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
     ${CMAKE_CURRENT_SOURCE_DIR}/platform/*.swift)  # platform: sesi audio + mikrofon iOS, lapisan UI mcui (WKWebView)
if(TARGET mc_malaycity)
  list(APPEND MC_LAUNCHER_SWIFT ${CMAKE_CURRENT_SOURCE_DIR}/web/MCWebPages.swift)  # halaman CEF
endif()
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
  DEPENDS ${MC_LAUNCHER_SWIFT} ${CMAKE_CURRENT_SOURCE_DIR}/launcher/mc_launcher_swift.h ${SHARED}/include/mc_microphone.h
  COMMENT "Swift: launcher (${CMAKE_OSX_DEPLOYMENT_TARGET}, whole module)"
  VERBATIM)
set_source_files_properties(${MC_LAUNCHER_OBJ} PROPERTIES EXTERNAL_OBJECT TRUE GENERATED TRUE)

# Fail dalam bundle, susunan sama dengan APK Android: MalayCity.app/assets/launcher + assets/mcui (HTML source/ui: mcui guna fon
# ../launcher/media), assets/shared (skrip launcher yang dikongsi semua platform), assets/cef (source/malaycity), dan fail APK GTA (pilihan,
# MC_APK_ASSETS: hak cipta Rockstar, tak pernah masuk repo ni).
set(MC_BUNDLE_FILES "")
file(GLOB_RECURSE MC_UI_ASSETS CONFIGURE_DEPENDS ${MC_UI}/launcher/* ${MC_UI}/mcui/*)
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
if(TARGET mc_malaycity)
  set_source_files_properties(${MC_MALAYCITY}/cef/page/cef.js PROPERTIES MACOSX_PACKAGE_LOCATION assets/cef HEADER_FILE_ONLY TRUE)
  list(APPEND MC_BUNDLE_FILES ${MC_MALAYCITY}/cef/page/cef.js)
endif()

# MC_APK_ASSETS: folder assets APK MALAYCITY (mobile/app/src/main/assets). Yang dibundle HANYA fail yang tersenarai
# dalam assetfile.txt (fail GTA: Text, Textures, data, audio, scache*) + assetfile.txt sendiri; launcher/, cef/, mcui/ dan
# settings.ini Android tak ikut, begitu juga folder yang game tak pernah buka (platform/shared/app_files_unused.txt).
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
  set(MC_APK_UNUSED_LIST ${CMAKE_CURRENT_SOURCE_DIR}/../shared/app_files_unused.txt)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${MC_APK_UNUSED_LIST})
  file(STRINGS ${MC_APK_UNUSED_LIST} MC_APK_UNUSED REGEX "^[^#]")
  set(MC_APK_LEFT_OUT 0)
  set(MC_APK_PRESENT 0)
  set(MC_APK_MISSING "")
  foreach(rel IN LISTS MC_APK_CANDIDATES)
    string(STRIP "${rel}" rel)
    if(rel STREQUAL "" OR rel MATCHES "^[0-9]+$" OR rel MATCHES "(^|/)\\.\\.(/|$)")
      continue()  # baris pertama ialah bilangan fail
    endif()
    set(unused OFF)
    foreach(folder IN LISTS MC_APK_UNUSED)
      string(FIND "${rel}" "${folder}" at)
      if(at EQUAL 0)
        set(unused ON)
      endif()
    endforeach()
    if(unused)
      math(EXPR MC_APK_LEFT_OUT "${MC_APK_LEFT_OUT} + 1")
      continue()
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
  message(STATUS "GTA APK files bundled: ${MC_APK_PRESENT}, never used and left out: ${MC_APK_LEFT_OUT}, missing: ${MC_APK_MISSING_N} ${MC_APK_MISSING}")
else()
  message(STATUS "GTA APK files: not bundled (MC_APK_ASSETS empty)")
endif()

# app/mc_ios_bundle.c dicompile terus dalam MalayCity, bukan pustaka OBJECT: Ninja cuma salin fail MACOSX_PACKAGE_LOCATION ke
# bundle sebagai prasyarat objek milik target sendiri. Tanpa sekurang-kurangnya satu unit sendiri, assets/launcher tak pernah
# disalin (run CI 48069127650).
add_executable(MalayCity MACOSX_BUNDLE
  ${MC_ENGINE_OBJECTS} $<TARGET_OBJECTS:oswrapper_ios> $<TARGET_OBJECTS:system_ios>
  app/mc_ios_bundle.c ${MC_LAUNCHER_OBJ} ${MC_BUNDLE_FILES})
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
