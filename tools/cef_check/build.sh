#!/bin/bash
# Bash, tools/cef_check/build.sh, Linux x86-64 (g++). Client ujian SA-MP (tools/net_test/build.sh, dibina dulu) + sistem MALAYCITY
# (source/malaycity) + platform halaman lewat paip (pipe_web.cpp) = build/cef_test. samp_test sendiri kekal tanpa source/malaycity.
set -eo pipefail
cd "$(dirname "$0")/../.."
mkdir -p build/cef
for f in source/malaycity/*/*.cpp tools/cef_check/pipe_web.cpp; do
  ${CXX:-g++} -std=c++17 -O1 -Wall -Wextra -Isource/malaycity/include -Isource/samp/include -Isource/samp/core -c "$f" -o "build/cef/$(echo "$f" | tr / _).o"
done
${CXX:-g++} -o build/cef_test build/*.o build/cef/*.o -lpthread -ldl
ls -l build/cef_test
