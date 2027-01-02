# server/ — plugin dan skrip server MALAYCITY

Kod server sahaja. Kod app (Android, iPhone, PC) untuk sistem yang sama: `source/malaycity/`. Dua bahagian tu bercakap lewat mesej bernombor
(`plugin/cef/messages.h` = `source/malaycity/cef/messages.h`, CI membandingnya), dalam sambungan SA-MP yang sedia ada: tiada port lain.

| Folder | Isi |
|---|---|
| `plugin/` | Satu plugin untuk semua sistem: `components/malaycity.dll` (Windows) atau `malaycity.so` (Linux), untuk **open.mp** |
| `plugin/core/` | Teras: kenal app setiap pemain, hantar / terima mesej, skrip, teks. Tiada kod sistem |
| `plugin/cef/` | Sistem CEF: 16 fungsi dan 2 callback samp-cef. Cinema, clothes ... nanti: folder sendiri di sebelahnya |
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

## Bina sendiri
`plugin/get_deps.sh`, kemudian arahan di atas `plugin/CMakeLists.txt`. Sistem baru = satu folder dengan kelas `System` (`core/plugin.h`), satu baris dalam
`core/component.cpp`, nombor baru dalam `core/plugin.h`, dan pasangannya dalam `source/malaycity/`.
