// PAWN, server/test/cef_test.pwn, for open.mp + components/malaycity. Tests the CEF functions (docs: server/test/C1_PANDUAN.md, C2_PANDUAN.md).
// The pages server/web/cef_test.html and cef_test_more.html say what to do with cef.emit("do", ...), this script does it and prints every callback.
// A gamemode: the page opens as soon as the player is in the server. With MC_SIDE_SCRIPT=1 a filterscript: /cef and /cef2 open the pages.
// scriptfiles/cef_site.txt: where server/web is hosted, for example http://192.168.0.10:8080/ (no file: http://127.0.0.1:8080/)
#include <a_samp>
#include <malaycity>

#define MENU_PAGE 1
#define MORE_PAGE 6

forward OnDo(playerid, const arguments[]);
forward OnType(playerid, const arguments[]);
forward OnNobody(playerid, const arguments[]);
forward FocusAgain(playerid, page);

new Site[96] = "http://127.0.0.1:8080/";

#if defined MC_SIDE_SCRIPT
public OnFilterScriptInit()
{
	return Start();
}

public OnPlayerCommandText(playerid, cmdtext[])
{
	if (!strcmp(cmdtext, "/cef", true)) return OpenPage(playerid, MENU_PAGE, "cef_test.html");
	if (!strcmp(cmdtext, "/cef2", true)) return OpenPage(playerid, MORE_PAGE, "cef_test_more.html");
	return 0;
}
#else
main() {}

public OnGameModeInit()
{
	SetGameModeText("CEF test");
	AddPlayerClass(0, 1958.3783, 1343.1572, 15.3746, 269.1425, 0, 0, 0, 0, 0, 0);
	return Start();
}
#endif

Start()
{
	new File:file = fopen("cef_site.txt", io_read);
	if (file)
	{
		fread(file, Site);
		fclose(file);
		for (new i = strlen(Site) - 1; i >= 0 && Site[i] <= ' '; i--) Site[i] = '\0';
	}
	cef_subscribe("do", "OnDo");
	cef_subscribe("type", "OnNobody"); // the last one counts
	cef_subscribe("type", "OnType");
	printf("[test] pages come from %s", Site);
	return 1;
}

public OnPlayerSpawn(playerid)
{
	printf("[test] spawned %d", playerid);
	return 1;
}

public OnCefInitialize(player_id, success)
{
	printf("[test] OnCefInitialize %d %d, has %d", player_id, success, cef_player_has_plugin(player_id));
#if !defined MC_SIDE_SCRIPT
	if (!success)
		return SendClientMessage(player_id, -1, "No MALAYCITY app: you cannot see the pages of this server.");
	OpenPage(player_id, MENU_PAGE, "cef_test.html");
#endif
	return 1;
}

OpenPage(playerid, page, const file[])
{
	new url[128];
	format(url, sizeof(url), "%s%s", Site, file);
	return cef_create_browser(playerid, page, url, false, true);
}

public OnCefBrowserCreated(player_id, browser_id, status_code)
{
	printf("[test] OnCefBrowserCreated %d %d %d", player_id, browser_id, status_code);
	if (status_code != 200 && (browser_id == MENU_PAGE || browser_id == MORE_PAGE))
	{
		new text[144];
		format(text, sizeof(text), "The test pages are not at %s (HTTP %d). Upload the folder ceftest to your hosting.", Site, status_code);
		SendClientMessage(player_id, -1, text);
	}
	cef_emit_event(player_id, "created", CEFINT(browser_id), CEFINT(status_code));
	return 1;
}

// One word, and at moves behind it
Word(const text[], &at, out[], size = sizeof(out))
{
	new n;
	while (text[at] == ' ') at++;
	while (text[at] > ' ' && n < size - 1) out[n++] = text[at++];
	out[n] = '\0';
	return n;
}

Number(const text[], &at)
{
	new word[16];
	Word(text, at, word);
	return strval(word);
}

public OnDo(playerid, const arguments[])
{
	new at, what[16], url[256];
	printf("[test] do %d %s", playerid, arguments);
	Word(arguments, at, what);
	if (!strcmp(what, "note")) // what the page shows the player, for the log
		return 1;
	if (!strcmp(what, "values"))
	{
		new Float:tenth = 0.1;
		return cef_emit_event(playerid, "values", CEFSTR("a b \"c\" <d> \\ \xE9;"), CEFINT(-5), CEFFLOAT(1.5), CEFSTR(""), CEFINT(2147483647), CEFFLOAT(tenth));
	}
	if (!strcmp(what, "none"))
		return cef_emit_event(playerid, "none");
	if (!strcmp(what, "tone"))
		return cef_emit_event(playerid, "tone");
	if (!strcmp(what, "broken"))
	{
		printf("[test] broken %d", cef_emit_event(playerid, "values", 1));
		return 1;
	}
	if (!strcmp(what, "walk")) // the controls go back to the game for 6 seconds
	{
		cef_focus_browser(playerid, MENU_PAGE, false);
		return SetTimerEx("FocusAgain", 6000, false, "ii", playerid, MENU_PAGE);
	}
	if (!strcmp(what, "more"))
	{
		cef_destroy_browser(playerid, MENU_PAGE);
		return OpenPage(playerid, MORE_PAGE, "cef_test_more.html");
	}
	if (!strcmp(what, "nobody"))
	{
		cef_create_browser(MAX_PLAYERS - 1, 9, "http://127.0.0.1/", false, true);
		printf("[test] nobody %d %d", cef_player_has_plugin(MAX_PLAYERS - 1), cef_emit_event(MAX_PLAYERS - 1, "x", CEFINT(1)));
		return 1;
	}
	new id = Number(arguments, at);
	if (!strcmp(what, "create"))
	{
		new bool:hidden = !!Number(arguments, at), bool:focused = !!Number(arguments, at);
		Word(arguments, at, url);
		if (strfind(url, ":") < 0) strins(url, Site, 0);
		return cef_create_browser(playerid, id, url, hidden, focused);
	}
	if (!strcmp(what, "load"))
	{
		Word(arguments, at, url);
		if (strfind(url, ":") < 0) strins(url, Site, 0);
		return cef_load_url(playerid, id, url);
	}
	if (!strcmp(what, "destroy")) return cef_destroy_browser(playerid, id);
	if (!strcmp(what, "hide")) return cef_hide_browser(playerid, id, !!Number(arguments, at));
	if (!strcmp(what, "focus")) return cef_focus_browser(playerid, id, !!Number(arguments, at));
	if (!strcmp(what, "tools")) return cef_toggle_dev_tools(playerid, id, !!Number(arguments, at));
	if (!strcmp(what, "keys")) // the page hears the keys while the game has the controls
	{
		cef_always_listen_keys(playerid, id, true);
		cef_focus_browser(playerid, id, false);
		return SetTimerEx("FocusAgain", 10000, false, "ii", playerid, id);
	}
	printf("[test] unknown: %s", what);
	return 1;
}

public FocusAgain(playerid, page)
{
	cef_always_listen_keys(playerid, page, false);
	return cef_focus_browser(playerid, page, true);
}

// What the player types comes back with its length
public OnType(playerid, const arguments[])
{
	printf("[test] type %d %s", playerid, arguments);
	cef_emit_event(playerid, "typed", CEFSTR(arguments), CEFINT(strlen(arguments)));
	return 1;
}

public OnNobody(playerid, const arguments[])
{
	print("[test] the first callback of an event is still called");
	return 1;
}
