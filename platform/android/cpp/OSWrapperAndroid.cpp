// C++, platform/android/cpp/OSWrapperAndroid.cpp, Android armeabi-v7a + arm64-v8a. Unit OS wrapper GTA: bahagian yang dikongsi semua
// platform (platform/shared/oswrapper: fail asal game + lapisan SDL2), kemudian yang khusus Android (SDL_android.cpp,
// mc_os_thread.inl). Tiada kod Java Rockstar / NVIDIA: activity ialah SDLActivity + kelas kita sendiri.
#include "os_wrapper.inl"
#include "SDL_android.cpp"
