#!/usr/bin/env bash
# bash, tools/android_check/run.sh: uji kelas launcher Android (muat turun, tetapan, pertanyaan server) di PC dengan JVM biasa.
#   tools/android_check/run.sh <folder kerja baru>
# Perlu JDK 17+ dan ANDROID_HOME (android.jar, untuk compile sahaja). org.json diambil dari Maven Central ke folder kerja.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
src=$here/../../platform/android/app/src/main/java/com/eeykal46/malaycity/launcher
out=${1:?folder}
mkdir -p "$out/classes"
if [ ! -f "$out/json.jar" ]; then
  curl -sSfL --retry 6 --retry-all-errors --retry-delay 15 -o "$out/json.jar" \
    https://repo.maven.apache.org/maven2/org/json/json/20240303/json-20240303.jar
fi
android=$(ls -d "${ANDROID_HOME:?}"/platforms/android-*/android.jar | sort -V | tail -1)
find "$here/stubs" -name '*.java' > "$out/sources.txt"
for c in LauncherConfig ServerQuery IniFile SettingsFile TextFiles GameFile Downloader; do echo "$src/$c.java"; done >> "$out/sources.txt"
echo "$here/LauncherTest.java" >> "$out/sources.txt"
javac -nowarn -d "$out/classes" -cp "$out/json.jar:$android" @"$out/sources.txt"
java -cp "$out/classes:$out/json.jar" com.eeykal46.malaycity.launcher.LauncherTest
