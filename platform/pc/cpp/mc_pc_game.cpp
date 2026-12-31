// C++, platform/pc/cpp/mc_pc_game.cpp, Windows 32-bit. Nama simbol dan cara panggilan yang hanya berbeza di sana; 64-bit tak perlukannya.
#ifndef _WIN64
#include "Code/Core/Stats.h"

#include <GLES2/gl2.h>

// Telemetry.cpp (game) panggil dua fungsi CStats lewat label asm dengan nama simbol ELF ("_ZN6CStats..."). Di Windows 32-bit, macam di
// iOS, nama C++ dapat satu garis bawah lagi, jadi label tu tak jumpa definisinya masa link. Sama dengan mc_ios_symbols.cpp.
float mc_pc_stats_percent() __asm__("_ZN6CStats21GetPercentageProgressEv");
uint8 mc_pc_stats_mission_attempts(UInt8 MissionNumber) __asm__("_ZN6CStats24GetTimesMissionAttemptedEh");

float mc_pc_stats_percent()
{
    return CStats::GetPercentageProgress();
}

uint8 mc_pc_stats_mission_attempts(UInt8 MissionNumber)
{
    return CStats::GetTimesMissionAttempted(MissionNumber);
}

// DXTTextureSwizzler.cpp (game) isytihar dua fungsi OpenGL sendiri tanpa GL_APIENTRY. Di Windows 32-bit itu panggilan cdecl
// ("_glTexImage2D"), sedangkan fungsi DLL stdcall ("_glTexImage2D@36"): dua nama, dua cara bersihkan tindanan. Jambatannya di sini.
extern "C" void mc_pc_tex_image(GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLint border,
                                GLenum format, GLenum type, const void *pixels) __asm__("_glTexImage2D");
extern "C" void mc_pc_compressed_tex_image(GLenum target, GLint level, GLenum internalformat, GLsizei width, GLsizei height, GLint border,
                                           GLsizei imageSize, const void *data) __asm__("_glCompressedTexImage2D");

extern "C" void mc_pc_tex_image(GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLint border,
                                GLenum format, GLenum type, const void *pixels)
{
    glTexImage2D(target, level, internalformat, width, height, border, format, type, pixels);
}

extern "C" void mc_pc_compressed_tex_image(GLenum target, GLint level, GLenum internalformat, GLsizei width, GLsizei height, GLint border,
                                           GLsizei imageSize, const void *data)
{
    glCompressedTexImage2D(target, level, internalformat, width, height, border, imageSize, data);
}
#endif
