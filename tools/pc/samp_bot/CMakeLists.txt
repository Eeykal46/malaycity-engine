# CMake, tools/pc/samp_bot/CMakeLists.txt: samp_bot.exe, client ujian tools/net_test/samp_test.cpp (teras SA-MP + RakNet sebenar, game palsu) untuk
# Windows. Pemain kedua MC_Walker di server ujian yang sama dengan malaycity.exe (tools/pc/phases.py): ia bergerak, naik kereta, menembak, dan
# melaporkan apa yang ia nampak pada pemain sebenar.
#   ninja -C <build platform/pc> samp_bot
file(GLOB core CONFIGURE_DEPENDS ${MC_SAMP}/core/*.cpp)
file(GLOB bot CONFIGURE_DEPENDS ${MC_REPO}/tools/net_test/*.cpp)
add_executable(samp_bot EXCLUDE_FROM_ALL ${core} ${bot} windows.c ${MC_REPO}/platform/pc/cpp/mc_pc_fonts.c
  $<TARGET_OBJECTS:mc_raknet> $<TARGET_OBJECTS:mc_vorbis> $<TARGET_OBJECTS:mc_tls>
  $<TARGET_OBJECTS:mc_voice> $<TARGET_OBJECTS:mc_opus> $<TARGET_OBJECTS:mc_rnnoise>)
target_include_directories(samp_bot PRIVATE ${MC_SAMP}/include ${MC_SAMP}/core ${MC_SAMP}/vendor/raknet ${MC_SAMP}/vendor/compat
  ${MC_SAMP}/vendor/sampvoice/include ${MC_SAMP}/vendor/sampvoice/compat ${MC_REPO}/platform/pc/include)
target_compile_options(samp_bot PRIVATE -O1 -funsigned-char -Wall -Wno-format-truncation $<$<COMPILE_LANGUAGE:CXX>:${MC_PLATFORM_OWN_FLAGS}>)
set_target_properties(samp_bot PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS ON C_STANDARD 11)
target_link_libraries(samp_bot PRIVATE winpthread ws2_32 iphlpapi winmm bcrypt advapi32 gdi32)
target_link_options(samp_bot PRIVATE -static -s)
