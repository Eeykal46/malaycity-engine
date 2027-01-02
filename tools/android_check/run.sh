#!/usr/bin/env bash
# bash, tools/android_check/run.sh: uji kelas launcher Android (muat turun, tetapan, pertanyaan server), mikrofon dan halaman CEF untuk WebView
# lama di PC dengan JVM biasa.
#   tools/android_check/run.sh <folder kerja baru>
# Perlu JDK 17+ dan ANDROID_HOME (android.jar, untuk compile sahaja). org.json diambil dari Maven Central ke folder kerja.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
src=$here/../../platform/android/app/src/main/java/com/eeykal46/malaycity/launcher
out=${1:?folder}
mkdir -p "$out/classes"
if [ ! -f "$out/json.jar" ]; then
  # Maven Central kadang-kadang menolak mesin GitHub (429): kemudian salinan Google. Isi disahkan dengan sha256.
  for maven in https://repo.maven.apache.org/maven2 https://maven-central.storage-download.googleapis.com/maven2; do
    curl -sSfL --retry 3 --retry-all-errors --retry-delay 10 -o "$out/json.jar" "$maven/org/json/json/20240303/json-20240303.jar" && break
  done
fi
echo "3cf6cd6892e32e2b4c1c39e0f52f5248a2f5b37646fdfbb79a66b46b618414ed  $out/json.jar" | sha256sum -c --quiet
android=$(ls -d "${ANDROID_HOME:?}"/platforms/android-*/android.jar | sort -V | tail -1)
find "$here/stubs" -name '*.java' > "$out/sources.txt"
for c in LauncherConfig ServerQuery IniFile SettingsFile TextFiles GameFile Downloader; do echo "$src/$c.java"; done >> "$out/sources.txt"
echo "$src/../Microphone.java" >> "$out/sources.txt"
echo "$here/MicrophoneTest.java" >> "$out/sources.txt"
echo "$src/../web/PageWithScript.java" >> "$out/sources.txt"
echo "$here/PageTest.java" >> "$out/sources.txt"
echo "$here/LauncherTest.java" >> "$out/sources.txt"
javac -nowarn -d "$out/classes" -cp "$out/json.jar:$android" @"$out/sources.txt"
java -cp "$out/classes:$out/json.jar" com.eeykal46.malaycity.MicrophoneTest
java -cp "$out/classes:$out/json.jar" com.eeykal46.malaycity.web.PageTest
java -cp "$out/classes:$out/json.jar" com.eeykal46.malaycity.launcher.LauncherTest
