#!/usr/bin/env bash
# bash, tools/android_screen_check/emulator.sh: hidupkan emulator Android tanpa skrin (mesin Linux dengan KVM).
#   tools/android_screen_check/emulator.sh <API> <lebar x tinggi, potret> <dpi>     contoh: 34 540x1170 240
# Imej google_apis x86_64 Android 11+ ada penterjemah ARM: APK sebenar (arm64-v8a; Android 11 juga armeabi-v7a) jalan terus.
set -euo pipefail
api=$1 size=$2 dpi=$3
image="system-images;android-$api;google_apis;x86_64"
sdk=${ANDROID_HOME:?}
manager=$sdk/cmdline-tools/latest/bin
yes | "$manager/sdkmanager" --licenses > /dev/null 2>&1 || true
"$manager/sdkmanager" --install "$image" emulator platform-tools > /dev/null
export ANDROID_AVD_HOME=$HOME/.android/avd  # avdmanager dan emulator mesti setuju tempatnya
home=$ANDROID_AVD_HOME
mkdir -p "$home"
echo no | "$manager/avdmanager" create avd --force -n mc -k "$image" > /dev/null
# satu nilai setiap kunci: emulator baca yang pertama
settings="hw.lcd.width=${size%x*}
hw.lcd.height=${size#*x}
hw.lcd.density=$dpi
hw.ramSize=4096
hw.cpu.ncore=$(nproc)
hw.gpu.enabled=yes
hw.gpu.mode=swiftshader_indirect
hw.keyboard=no
hw.mainKeys=no
disk.dataPartition.size=8G
vm.heapSize=512"
while IFS='=' read -r key value; do
  sed -i "/^${key//./\\.} *=/d" "$home/mc.avd/config.ini"
  echo "$key=$value" >> "$home/mc.avd/config.ini"
done <<< "$settings"
nohup "$sdk/emulator/emulator" -avd mc -no-window -no-audio -no-snapshot -no-boot-anim -camera-back none -camera-front none \
  -gpu swiftshader_indirect -netdelay none -netspeed full > emulator.log 2>&1 &
adb=$sdk/platform-tools/adb
booted() { [ "$("$adb" shell getprop sys.boot_completed 2>/dev/null | tr -d '\r')" = 1 ]; }
timeout 240 "$adb" wait-for-device || true
for _ in $(seq 180); do booted && break; pgrep -f "avd mc" > /dev/null || break; sleep 2; done
booted || { echo "the emulator did not start:"; tail -60 emulator.log; ls -la /dev/kvm; cat "$home/mc.avd/config.ini"; exit 1; }
"$adb" root > /dev/null || true
sleep 3
"$adb" wait-for-device
for s in window_animation_scale transition_animation_scale animator_duration_scale; do "$adb" shell settings put global $s 0; done
"$adb" shell settings put secure immersive_mode_confirmations confirmed
"$adb" shell settings put secure show_ime_with_hard_keyboard 1
"$adb" shell svc power stayon true
# Google Play services kemas kini diri lepas but dan Android tutup setiap app yang guna fonnya masa tu ("provider in dying proc")
"$adb" shell settings put global heads_up_notifications_enabled 0
"$adb" shell pm disable com.google.android.gms > /dev/null || true
"$adb" shell pm disable com.google.android.googlequicksearchbox > /dev/null || true
sleep 20
"$adb" shell input keyevent KEYCODE_WAKEUP
"$adb" shell wm dismiss-keyguard || true
echo "Android $("$adb" shell getprop ro.build.version.release), ABIs $("$adb" shell getprop ro.product.cpu.abilist), WebView $("$adb" shell dumpsys package com.google.android.webview | grep -m1 versionName | xargs)"
"$adb" shell df -h /data | tail -1
