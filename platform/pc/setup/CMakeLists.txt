# CMake, platform/pc/setup/CMakeLists.txt: MALAYCITY_Setup.exe (pemasang), sasaran "setup". Satu fail 32-bit untuk semua PC: ia sendiri memuat
# turun app 64-bit atau 32-bit ikut PC. Dibina sekali dengan app 32-bit:
#   ninja -C <build windows-x86> setup            rupa: ninja -C <build windows-x86> setup_proof
# Kod muat turun + tukar fail sama dengan launcher (platform/pc/launcher). Tiada SDL, GTA atau WebView2 di sini.
set(MC_LAUNCHER_MEDIA ${MC_REPO}/source/ui/launcher/media)
configure_file(setup.rc.in setup.rc @ONLY)
configure_file(setup.manifest setup.manifest @ONLY)
set_property(SOURCE ${CMAKE_CURRENT_BINARY_DIR}/setup.rc PROPERTY OBJECT_DEPENDS
  "${MC_PC_APP}/malaycity.ico;${CMAKE_CURRENT_BINARY_DIR}/setup.manifest;${MC_LAUNCHER_MEDIA}/bg.jpg;${MC_LAUNCHER_MEDIA}/logo.png")
set(launcher ${CMAKE_CURRENT_SOURCE_DIR}/../launcher)

function(mc_setup_target name)
  set_target_properties(${name} PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS ON C_STANDARD 11)
  target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${launcher} ${MC_REPO}/platform/shared/include ${MC_REPO}/platform/pc/include)
  target_compile_options(${name} PRIVATE $<$<COMPILE_LANGUAGE:C,CXX>:-Os -ffunction-sections -fdata-sections -Wall -Wextra -Wno-missing-field-initializers>)
  target_link_libraries(${name} PRIVATE d2d1 dwrite windowscodecs ole32 uuid user32 gdi32)
  # --no-insert-timestamp: source yang sama = fail yang sama, bait demi bait
  target_link_options(${name} PRIVATE -static -s -Wl,--gc-sections -Wl,--no-insert-timestamp)
endfunction()

add_executable(setup WIN32 EXCLUDE_FROM_ALL setup_main.cpp setup_window.cpp setup_page.cpp installer.cpp uninstaller.cpp webview2_runtime.cpp places.cpp
  ${launcher}/app_update.cpp ${launcher}/file_fetch.cpp ${launcher}/https.cpp ${launcher}/ini_file.cpp ${launcher}/json.cpp
  ${CMAKE_CURRENT_BINARY_DIR}/setup.rc)
mc_setup_target(setup)
target_compile_options(setup PRIVATE ${MC_PLATFORM_OWN_FLAGS})
target_link_libraries(setup PRIVATE winhttp bcrypt wintrust dwmapi shell32 advapi32)
target_link_options(setup PRIVATE -municode)
set_target_properties(setup PROPERTIES OUTPUT_NAME MALAYCITY_Setup)

add_executable(setup_proof EXCLUDE_FROM_ALL ${MC_REPO}/tools/pc/setup_proof/setup_proof.cpp setup_page.cpp ${CMAKE_CURRENT_BINARY_DIR}/setup.rc)
mc_setup_target(setup_proof)
target_link_options(setup_proof PRIVATE -municode)
