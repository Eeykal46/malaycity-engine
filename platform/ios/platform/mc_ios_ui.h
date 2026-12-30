// C/C++, platform/ios/platform/mc_ios_ui.h, iOS arm64.
// Lapisan UI mcui iOS (MCUiOverlay.swift): WKWebView lutsinar atas paparan GL SDL, untuk HTML source/ui/mcui (sama dengan
// WebView Android app lama). mc_ui_send (source/samp/include/mc_samp.h) juga ditulis dalam MCUiOverlay.swift.
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

// Pasang WebView mcui dalam tetingkap SDL (UIWindow*, SDL_SysWMinfo info.uikit.window). Thread UI. SA-MP ON sahaja.
void mc_ui_install(void *uiwindow);

#ifdef __cplusplus
}
#endif
