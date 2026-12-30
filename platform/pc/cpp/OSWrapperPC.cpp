// C++, platform/pc/cpp/OSWrapperPC.cpp, Windows (PC). Unit OS wrapper GTA: bahagian yang dikongsi semua platform (platform/shared/
// oswrapper: fail asal game + lapisan SDL2), kemudian yang khusus PC (os_mouse.inl, mc_os_thread.inl, SDL_pc.cpp).
#define MC_MOUSE         // tetikus dan papan kekunci PC, bukan skrin sentuh
#define MC_BEST_PICTURE  // tetapan gambar asal yang tertinggi (os_device.inl)
#include "os_wrapper.inl"
#include "SDL_pc.cpp"
