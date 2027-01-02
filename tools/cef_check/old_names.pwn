// PAWN, tools/cef_check/old_names.pwn, CI only (server_check.py): a gamemode with the CEF names of the old MALAYCITY plugin. It talks to a login page
// and a wardrobe page like his scripts do, without a database. scriptfiles/old_pages.txt: the addresses of the two pages, one on each line.
//   KIND=0  malaycity.inc: the old names as they are
//   KIND=1  behind an include that knows the old Android app only: a player has a platform when "__cef_ready" comes from page 255
//   KIND=2  behind an include that has cef.inc too: PC players go through cef_..., phones as in KIND=1
#include <a_samp>
#if KIND == 0
	#include <malaycity>
#endif
#if KIND == 1
	forward OnCefBrowserCreated(player_id, browser_id, status_code);
#endif
#if KIND == 2
	#include <cef>
#endif

#define LOGIN_PAGE    2
#define WARDROBE_PAGE 3
#define MORE_PAGE     5
#define NEW_PAGE      6
#define PHONE         1
#define COMPUTER      2
#define PASSWORD      "4b657265746131" // "Kereta1", the pages send it like this

#if KIND == 0
#define Old_Create CefCreateBrowser
#define Old_Emit CefEmitEvent
#define Old_Destroy CefDestroyBrowser
#define Old_DestroyAll CefDestroyAllBrowsers
#define Old_Touchable CefSetBrowserTouchable
#define Old_Navigate CefNavigate
#define Old_ToFront CefBringToFront
#define Old_Attach CefAttachToObject
#else
native Old_Create(playerid, browserid, const url[], bool:transparent) = CefCreateBrowser;
native Old_Emit(playerid, browserid, const event[], const args[]) = CefEmitEvent;
native Old_Destroy(playerid, browserid) = CefDestroyBrowser;
native Old_DestroyAll(playerid) = CefDestroyAllBrowsers;
native Old_Touchable(playerid, browserid, bool:touchable) = CefSetBrowserTouchable;
native Old_Navigate(playerid, browserid, const url[]) = CefNavigate;
native Old_ToFront(playerid, browserid) = CefBringToFront;
native Old_Attach(playerid, browserid, const texture[]) = CefAttachToObject;

forward OnCefEvent(playerid, browserid, const event[], const args[]);
forward OnCefPlatformDetected(playerid, platform);
#endif
forward CloseLogin(playerid);

new Tries[MAX_PLAYERS], LoginUrl[128], WardrobeUrl[128];

// ---------------------------------------------------------------- the include
#if KIND > 0
new Platform[MAX_PLAYERS];

public OnCefEvent(playerid, browserid, const event[], const args[])
{
	if (browserid == 255 && !strcmp(event, "__cef_ready"))
	{
		Platform[playerid] = PHONE;
		return CallLocalFunction("OnCefPlatformDetected", "ii", playerid, PHONE);
	}
	return CEF_OnCefEvent(playerid, browserid, event, args);
}
#define OnCefEvent CEF_OnCefEvent
forward CEF_OnCefEvent(playerid, browserid, const event[], const args[]);
#endif

#if KIND == 2
forward OnCefIn_Internal(player_id, const arguments[]);

public OnCefIn_Internal(player_id, const arguments[])
{
	print("[old] FAIL: the include had to take the event apart itself");
	return 1;
}

public OnCefInitialize(player_id, success)
{
	if (!success) return 1;
	Platform[player_id] = COMPUTER;
	return CallLocalFunction("OnCefPlatformDetected", "ii", player_id, COMPUTER);
}
#endif

Create(playerid, page, const url[], bool:transparent)
{
	#if KIND == 2
		if (Platform[playerid] == COMPUTER) return cef_create_browser(playerid, page, url, false, !transparent);
	#endif
	return Old_Create(playerid, page, url, transparent);
}

Touchable(playerid, page, bool:touchable)
{
	#if KIND == 2
		if (Platform[playerid] == COMPUTER) return cef_focus_browser(playerid, page, touchable);
	#endif
	return Old_Touchable(playerid, page, touchable);
}

Destroy(playerid, page)
{
	#if KIND == 2
		if (Platform[playerid] == COMPUTER) return cef_destroy_browser(playerid, page);
	#endif
	return Old_Destroy(playerid, page);
}

Emit(playerid, page, const event[], const args[])
{
	#if KIND == 2
		if (Platform[playerid] == COMPUTER)
		{
			new name[64], text[600];
			format(name, sizeof(name), "__cef_%s", event);
			format(text, sizeof(text), "%d|%s", page, args);
			return cef_emit_event(playerid, name, CEFSTR(text));
		}
	#endif
	return Old_Emit(playerid, page, event, args);
}

// ---------------------------------------------------------------- the gamemode
main() {}

ReadLine(File:file, line[], size = sizeof(line))
{
	line[0] = '\0';
	fread(file, line, size);
	for (new i = strlen(line) - 1; i >= 0 && line[i] <= ' '; i--) line[i] = '\0';
}

public OnGameModeInit()
{
	AddPlayerClass(0, 1958.3783, 1343.1572, 15.3746, 269.1425, 0, 0, 0, 0, 0, 0);
	new File:file = fopen("old_pages.txt", io_read);
	ReadLine(file, LoginUrl);
	ReadLine(file, WardrobeUrl);
	fclose(file);
	#if KIND == 2
		cef_subscribe("__cef_in", "OnCefIn_Internal");
	#endif
	printf("[old] kind %d, pages %s %s", KIND, LoginUrl, WardrobeUrl);
	return 1;
}

public OnCefPlatformDetected(playerid, platform)
{
	printf("[old] player %d platform %d", playerid, platform);
	#if KIND == 0
		CEF_PC_Init();
		printf("[old] asked: %d, android %d, pc %d", CEF_GetPlatform(playerid), CEF_IsAndroid(playerid), CEF_IsPC(playerid));
		CefEmitEventAll(LOGIN_PAGE, "everybody", "{}");
	#endif
	Tries[playerid] = 0;
	Create(playerid, LOGIN_PAGE, LoginUrl, false);
	return Touchable(playerid, LOGIN_PAGE, true);
}

public OnCefBrowserCreated(player_id, browser_id, status_code)
{
	return printf("[old] page %d status %d", browser_id, status_code);
}

public OnCefEvent(playerid, browserid, const event[], const args[])
{
	printf("[old] event %d %d %s %s", playerid, browserid, event, args);
	new name[MAX_PLAYER_NAME + 1], json[256];
	GetPlayerName(playerid, name, sizeof(name));
	new bool:right = strfind(args, PASSWORD, true) >= 0;
	if (!strcmp(event, "loginReady"))
	{
		format(json, sizeof(json), "{\"mode\":\"%s\",\"name\":\"%s\"}", strfind(name, "New") == 0 ? ("register") : ("login"), name);
		return Emit(playerid, browserid, "form", json);
	}
	if (!strcmp(event, "register"))
	{
		if (right) SetTimerEx("CloseLogin", 1500, false, "i", playerid);
		return Emit(playerid, browserid, "regResult", right ? ("{\"ok\":1,\"msg\":\"Pendaftaran berjaya!\"}") : ("{\"ok\":0,\"msg\":\"Kata laluan tak sah.\"}"));
	}
	if (!strcmp(event, "login"))
	{
		if (right) SetTimerEx("CloseLogin", 1500, false, "i", playerid);
		else Tries[playerid]++;
		format(json, sizeof(json), "{\"ok\":%d,\"left\":%d,\"msg\":\"%s\"}", right, 3 - Tries[playerid], right ? ("Login berjaya!") : ("Kata laluan salah."));
		return Emit(playerid, browserid, "loginResult", json);
	}
	if (!strcmp(event, "almari"))
	{
		if (strfind(args, "siap") >= 0) return Destroy(playerid, WARDROBE_PAGE);
		format(json, sizeof(json), "{\"s\":\"%s|g:m|k:1|0:mtshirt01:mts01a|1:mhd1:mhd1-1|2:mjeans01:mjn01a|3:msneak01:msn01a\"}", name);
		return Emit(playerid, browserid, "almariState", json);
	}
	// from tools/cef_check/old_page.html
	if (!strcmp(event, "more")) return Create(playerid, MORE_PAGE, LoginUrl, true);
	if (!strcmp(event, "front")) return Old_ToFront(playerid, MORE_PAGE);
	if (!strcmp(event, "touch")) return Touchable(playerid, MORE_PAGE, true);
	if (!strcmp(event, "behind")) return Old_ToFront(playerid, LOGIN_PAGE);
	if (!strcmp(event, "back")) return Touchable(playerid, MORE_PAGE, false);
	if (!strcmp(event, "over")) return Create(playerid, NEW_PAGE, LoginUrl, false);
	if (!strcmp(event, "overend")) return Destroy(playerid, NEW_PAGE);
	if (!strcmp(event, "navigate")) return Old_Navigate(playerid, MORE_PAGE, WardrobeUrl);
	if (!strcmp(event, "attach")) return printf("[old] attach %d", Old_Attach(playerid, MORE_PAGE, "cj_tv_screen"));
	if (!strcmp(event, "all")) return Old_DestroyAll(playerid);
	if (!strcmp(event, "long"))
	{
		new text[1500] = "{\"text\":\"";
		for (new i = strlen(text); i < 1400; i++) text[i] = 'x';
		strcat(text, "\"}");
		return Old_Emit(playerid, browserid, "long", text);
	}
	return printf("[old] unknown event");
}

public CloseLogin(playerid)
{
	Destroy(playerid, LOGIN_PAGE);
	if (!WardrobeUrl[0]) return 1;
	Create(playerid, WARDROBE_PAGE, WardrobeUrl, true);
	return Touchable(playerid, WARDROBE_PAGE, true);
}
