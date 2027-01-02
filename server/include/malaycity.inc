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
//   cef_always_listen_keys(player_id, id, true)             the page hears the keys too while the game has the controls
//   cef_toggle_dev_tools(player_id, id, true)               PC: the developer tools of the page. Phones: a computer on the cable can open them
//
// In the page (JavaScript, nothing to include):
//   cef.on("hud:set", function(name, value) { ... })        an event from the script
//   cef.emit("login:try", password)                         an event to the script
//   cef.set_focus(false)                                    give the touches, mouse and keys back to the game
//   cef.hide(true)                                          hide and mute this page
// Answered by the app itself, they never reach the script:
//   cef.emit("game:hud:setComponentVisible", "radar", false)
//     parts of the GTA HUD: ammo weapon health breath armour money clock wanted vital_stats radar radio crosshair area_name;
//     interface = the first nine together. A hidden part comes back with true, or when the player leaves the server
//   cef.emit("game:data:pollPlayerStats", true, 100)        and then, every 100 milliseconds:
//   cef.on("game:data:playerStats", function(health, max_health, armour, breath, wanted, weapon, clip, ammo, money, speed) { ... })
//   cef.on("game:hud:newVisibleState", function(visible) { ... })
#include <cef>

// ---- the names of the old MALAYCITY plugin (eeykal46), over the same pages. A script that still includes the old eeykal46.inc is fine as it is;
// with both includes in one script, put <eeykal46> first
#if !defined _eeykal46_included
	#define _eeykal46_included

	#define CEF_PLATFORM_UNKNOWN 0
	#define CEF_PLATFORM_ANDROID 1 // every phone, iPhone too
	#define CEF_PLATFORM_PC      2

	native CefCreateBrowser(playerid, browserid, const url[], bool:transparent); // transparent: it does not take the touches
	native CefDestroyBrowser(playerid, browserid);
	native CefDestroyAllBrowsers(playerid);
	native CefSetBrowserTouchable(playerid, browserid, bool:touchable);
	native CefBringToFront(playerid, browserid);
	native CefNavigate(playerid, browserid, const url[]);
	native CefEmitEvent(playerid, browserid, const event[], const args[]); // args: JSON
	native CefAttachToObject(playerid, browserid, const textureName[]); // not yet: 0
	native CEF_GetPlatform(playerid);

	forward OnCefPlatformDetected(playerid, platform);
	forward OnCefEvent(playerid, browserid, const event[], const args[]);

	#define CEF_IsAndroid(%0) (CEF_GetPlatform(%0) == CEF_PLATFORM_ANDROID)
	#define CEF_IsPC(%0) (CEF_GetPlatform(%0) == CEF_PLATFORM_PC)

	stock CEF_PC_Init() return 1; // nothing to do any more

	stock CefEmitEventAll(browserid, const event[], const args[])
	{
		for (new i = 0; i < MAX_PLAYERS; i++)
			if (IsPlayerConnected(i) && !IsPlayerNPC(i)) CefEmitEvent(i, browserid, event, args);
		return 1;
	}
#endif
