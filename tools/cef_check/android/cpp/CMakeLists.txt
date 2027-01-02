# CMake, tools/cef_check/android/cpp/CMakeLists.txt: libpagecheck.so, app ujian halaman CEF.
cmake_minimum_required(VERSION 3.22)
project(pagecheck CXX)
get_filename_component(REPO ${CMAKE_CURRENT_SOURCE_DIR}/../../../.. ABSOLUTE)
file(GLOB SYSTEMS ${REPO}/source/malaycity/*/*.cpp)
add_library(pagecheck SHARED page_app.cpp ${REPO}/platform/android/cpp/mc_android_web.cpp ${SYSTEMS})
target_include_directories(pagecheck PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${REPO}/source/malaycity/include ${REPO}/source/samp/include ${REPO}/source/samp/core
  ${REPO}/platform/shared/include)
target_compile_options(pagecheck PRIVATE -Wall -Wextra)
set_target_properties(pagecheck PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
target_link_libraries(pagecheck PRIVATE log)
