# server/ — plugin dan skrip server MALAYCITY

Kod server sahaja. Kod app (Android, iPhone, PC) untuk sistem yang sama: `source/malaycity/`. Dua bahagian tu bercakap lewat mesej bernombor
(`plugin/cef/messages.h` = `source/malaycity/cef/messages.h`, CI membandingnya), dalam sambungan SA-MP yang sedia ada: tiada port lain.

| Folder | Isi |
|---|---|
| `plugin/` | Satu plugin untuk semua sistem: `components/malaycity.dll` (Windows) atau `malaycity.so` (Linux), untuk **open.mp** |
| `plugin/core/` | Teras: kenal app setiap pemain, hantar / terima mesej, skrip, teks. Tiada kod sistem |
| `plugin/cef/` | Sistem CEF: 16 fungsi dan 2 callback samp-cef, dan nama fungsi CEF lama (`old_names.cpp`: `CefCreateBrowser`, `OnCefEvent` ...). Cinema, clothes ... nanti: folder sendiri di sebelahnya |
| `include/` | `malaycity.inc` (yang skrip kau panggil) dan `cef.inc` (fail asal samp-cef, tak diubah) |
| `test/`, `web/` | Gamemode ujian dan halamannya |

## Pasang
1. Ambil artifact `MALAYCITY_server_plugin` dari workflow **CEF**.
2. Letak `malaycity.dll` (Windows) atau `malaycity.so` (Linux) dalam folder `components` server open.mp. Tak perlu tulis apa-apa dalam `config.json`.
3. Letak `malaycity.inc` dan `cef.inc` dalam folder include pengkompil PAWN.
4. Dalam skrip: `#include <malaycity>`.

Bila server dibuka, log mesti ada `[malaycity] cef: on`.

`config.json` (pilihan): `"malaycity": {"cef": true, "code_page": 1252}`. `cef: false` = sistem tu mati. `code_page` = cara fail skrip disimpan: 1252 biasa, 1251 Rusia,
65001 UTF-8 (emoji dua hala).

`samp-server.exe` 0.3.7 lama tak boleh memuat plugin ni. Gamemode `.amx` yang sama jalan di open.mp.

## Contoh paling kecil
```pawn
#include <a_samp>
#include <malaycity>

forward OnHello(playerid, const arguments[]);

public OnGameModeInit() return cef_subscribe("hello", "OnHello");

public OnCefInitialize(player_id, success)
{
	if (success) cef_create_browser(player_id, 1, "http://alamat-hosting/hello.html", false, true);
}

public OnHello(playerid, const arguments[])
	return cef_emit_event(playerid, "answer", CEFSTR(arguments), CEFINT(GetPlayerMoney(playerid)));
```
```html
<button onclick="cef.emit('hello', 'Ali')">Hello</button>
<p id="p"></p>
<script>cef.on('answer', (name, money) => { p.textContent = name + ': $' + money; });</script>
```

## Susunan UI di hosting (keputusan user 2 Jan 2027: semua UI duduk di hosting dia)
Satu folder setiap UI, semua failnya di dalam. Tukar UI = tukar fail dalam folder tu sahaja, tak perlu bina app atau plugin.
```
public_html/cef/
   login/index.html     + gambar, css dan js log masuk
   baju/index.html      + gambar, css dan js almari
   hud/index.html       ...
```
Alamat hosting ditulis **sekali** di atas gamemode:
```pawn
#define UI "https://malaycity.com/cef/"

cef_create_browser(player_id, 2, UI"login/", false, true);
cef_create_browser(player_id, 4, UI"hud/", false, false);
```
Page tak perlu memuat apa-apa fail JS untuk `cef`: objek tu sudah ada sebelum skrip page yang pertama. Dalam page, panggil fail sendiri dengan nama pendek
(`src="bg.jpg"`), bukan alamat penuh, supaya folder tu boleh dipindah.

## Skrip lama (eeykal46)
`.amx` lama, `eeykal46.inc` lama dan page yang memakai `eeykal46_cef_unified.js` jalan tanpa diubah. Yang tak perlu lagi: plugin `eeykal46` dan `server.dll` samp-cef.
Skrip baru dengan `#include <malaycity>` boleh memakai kedua-dua cara.

| Lama | Baru |
|---|---|
| `CefCreateBrowser(playerid, id, url, lutsinar)` | `cef_create_browser(playerid, id, url, false, !lutsinar)` |
| `CefSetBrowserTouchable`, `CefBringToFront` | `cef_focus_browser` |
| `CefNavigate` | `cef_load_url` |
| `CefEmitEvent(playerid, id, event, json)` | `cef_emit_event(playerid, event, CEFSTR(json))` |
| `OnCefEvent(playerid, id, event, json)` | `cef_subscribe(event, callback)` |
| `OnCefPlatformDetected(playerid, platform)` | `OnCefInitialize(playerid, success)` |

Event yang dijawab app sendiri (sorok bahagian HUD, nombor pemain): senarainya di atas `include/malaycity.inc`.

## Bina sendiri
`plugin/get_deps.sh`, kemudian arahan di atas `plugin/CMakeLists.txt`. Sistem baru = satu folder dengan kelas `System` (`core/plugin.h`), satu baris dalam
`core/component.cpp`, nombor baru dalam `core/plugin.h`, dan pasangannya dalam `source/malaycity/`.
