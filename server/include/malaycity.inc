// PAWN, server/include/malaycity.inc: every system of the plugin components/malaycity.dll (Linux: malaycity.so), for the MALAYCITY app on
// Android, iPhone and PC. One line in the script is enough:  #include <malaycity>
//
// Switches in config.json of the server:  "malaycity": { "cef": true, "code_page": 1252 }
//   code_page: how the scripts are saved. 1252 (normal), 1251 (Russian) or 65001 (UTF-8, for emoji in both directions)

#if defined MALAYCITY_INC_
	#endinput
#endif
#define MALAYCITY_INC_

// ==================================================================================================================== CEF
// HTML pages inside the game. cef.inc is the original include of samp-cef, unchanged: every script and page written for samp-cef works.
//
//   OnCefInitialize(player_id, success)                     his app answered (1), or no answer for 5 seconds (0). Create the pages here
//   OnCefBrowserCreated(player_id, browser_id, status)      a page finished loading: 200, 404, ... like in a browser, 0 = could not be loaded
//   cef_create_browser(player_id, id, url, hidden, focused) focused: the page gets every touch, the mouse and the keys
//   cef_emit_event(player_id, "hud:set", CEFSTR("health"), CEFINT(75), CEFFLOAT(1.5))
//   cef_subscribe("login:try", "OnLoginTry")                and then: forward OnLoginTry(player_id, const arguments[]);
//
// In the page (JavaScript):
//   cef.on("hud:set", function(name, value) { ... })        an event from the script
//   cef.emit("login:try", password)                         an event to the script
//   cef.set_focus(false)                                    give the touches, mouse and keys back to the game
//   cef.hide(true)                                          hide and mute this page
#include <cef>
