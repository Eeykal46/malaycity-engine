// C++, platform/ios/platform/OSWrapperIOS.cpp, iOS arm64.
// Asal: port/linux/platform/OSWrapperLinux.cpp (Almamu, GPL-3). Unity build OS wrapper GTA: fail POSIX asal
// (main loop, fail, thread, masa, lapisan LIB_). Pengganti Code/Android/OSWrapperInt.cpp.
//
// Langkah 1 F1 (CI compile sahaja): belum ada SDL. Langkah 2 tambah #include "SDL_ios.cpp" di hujung, yang ganti
// nv_event, nv_apk_file, war_gamepad, war_media dan fail sentuhan/papan kekunci Android.
#include "OSWrapper/OS_AND/ANDDebug.cpp"
#include "OSWrapper/OS_AND/ANDFile.cpp"
#include "OSWrapper/OS_AND/ANDGamepad.cpp"
#include "OSWrapper/OS_AND/ANDLanguage.cpp"
#include "OSWrapper/OS_AND/ANDMain.cpp"
#include "OSWrapper/OS_AND/ANDMovie.cpp"
#include "OSWrapper/OS_AND/ANDSystem.cpp"
#include "OSWrapper/OS_AND/ANDThread.cpp"
#include "OSWrapper/OS_AND/ANDTiming.cpp"
#include "OSWrapper/OS_BASE/LIB/LIBZipFile.cpp"
#include "OSWrapper/OS_BASE/LIB/LIBInput.cpp"
#include "OSWrapper/OS_BASE/LIB/LIBStringUtils.cpp"
#include "OSWrapper/OS_AND/BUILD/jnilibs/nv_file/nv_file.cpp"
