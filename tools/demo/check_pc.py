# Python 3, tools/demo/check_pc.py, Linux/CI (Playwright + Chrome).
# Halaman PC yang SEBENAR dengan papan kekunci dan tetikus: mcui (source/ui/mcui + pc.css + pc.js) dan launcher (source/ui/launcher +
# platform/pc/launcher/page.js), dengan jambatan WebView2 palsu. Susun atur semua saiz: tools/layout_check. Windows sebenar: tools/pc.
#
#   python3 -I tools/demo/check_pc.py <folder hasil>      keluar 1 kalau ada yang gagal
import asyncio
import json
import pathlib
import shutil
import sys

from playwright.async_api import async_playwright

ROOT = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/layout_check"))
sys.dont_write_bytecode = True
import layout_check  # noqa: E402
import states  # noqa: E402

NATIVE = """window.__sent = []; window.__modal = 0; window.__pointer = 0;
window.mcNative = {send: (e, j) => __sent.push([e, JSON.parse(j || '[]')]), setModal: b => { __modal = b ? 1 : 0 }, setHot() {}, setHots() {}, showIme() {},
  setPointer: b => { __pointer = b ? 1 : 0 }};"""
failed = 0


def check(name, good, detail=""):
    global failed
    failed += not good
    print(f"{'PASS' if good else 'FAIL'} {name}{'' if good else ' ' + str(detail)}")


class Page:
    def __init__(self, page):
        self.page, self.errors = page, []
        page.on("pageerror", lambda e: self.errors.append(str(e)))

    async def js(self, script):
        return await self.page.evaluate(script)

    async def sent(self, name=None):
        """Apa yang halaman hantar sejak panggilan lepas."""
        await self.page.wait_for_timeout(90)
        out = await self.js("__sent.splice(0)")
        return [s for s in out if name is None or s[0] == name]

    async def press(self, *keys):
        for k in keys:
            await self.page.keyboard.press(k)

    async def recv(self, events):
        await self.page.evaluate("l => { for (const [e, d] of l) MC.recv(e, d); }", events)


async def game(browser, out):
    p = Page(await browser.new_page(viewport={"width": 1351, "height": 760}))
    await p.page.add_init_script(NATIVE)
    await p.page.goto((ROOT / "source/ui/mcui/index.html").as_uri() + "?pc=1")
    await p.js("document.fonts.ready")
    check("the page says it is ready, once", len(await p.sent("ready")) == 1)
    await p.recv(states.PLAY)
    await p.sent()
    hidden = await p.js("['#kp', '#tk', '#gx'].every(s => getComputedStyle(document.querySelector(s)).display === 'none')")
    check("the buttons for fingers are not there", hidden)
    check("ten chat lines", await p.js("Math.round(document.getElementById('ch').clientHeight / 16.2)") == 10)

    async def closed(what):
        check(f"{what}: the keyboard is the game's again", not await p.js("__modal"))

    # chat
    await p.js("MC.key('chat')")
    await p.page.wait_for_timeout(120)
    check("T opens the chat box and takes the keyboard", await p.js("__modal && document.activeElement.id === 'cbIn'"))
    log = await p.js("document.getElementById('ch').getBoundingClientRect().top")
    await p.page.keyboard.type("hello there")
    await p.press("Enter")
    sent = await p.sent("chat_send")
    check("ENTER sends the text", sent == [["chat_send", ["hello there"]]], sent)
    await closed("after sending")
    check("the chat log does not jump", log == await p.js("document.getElementById('ch').getBoundingClientRect().top"))
    await p.js("MC.key('chat')")
    await p.page.keyboard.type("/me waves")
    await p.press("ArrowUp")
    check("arrow up brings back the last message", await p.js("document.getElementById('cbIn').value") == "hello there")
    await p.press("ArrowDown")
    check("arrow down brings back what was being typed", await p.js("document.getElementById('cbIn').value") == "/me waves")
    await p.recv(states.chat() + states.chat())
    end = await p.js("document.getElementById('ch').scrollTop")
    await p.press("PageUp")
    check("PAGE UP reads older lines", await p.js("document.getElementById('ch').scrollTop") < end)
    await p.press("PageDown", "Tab")
    check("TAB does not leave the chat box", await p.js("document.activeElement.id") == "cbIn")
    await p.sent()
    await p.press("Escape")
    sent = [s[0] for s in await p.sent()]
    check("ESC closes the chat box without sending", "chat_close" in sent and "chat_send" not in sent, sent)
    await closed("after ESC")
    check("ESC with nothing open belongs to the game", await p.js("MC.back()") is False)

    # senarai pemain
    await p.js("MC.key('players')")
    await p.recv([["players", states.PLAYERS]])
    check("TAB opens the player list with the server's name", await p.js("document.querySelector('#sb .gat').textContent") == states.PLAYERS["srv"])
    sent = [s[0] for s in await p.sent()]
    check("and asks the game for the players", sent.count("sb_open") == 1 and "sb_close" not in sent, sent)
    await p.press("Tab")
    sent = [s[0] for s in await p.sent()]
    check("TAB again closes it", sent.count("sb_close") == 1 and "sb_open" not in sent, sent)
    await closed("after TAB")
    await p.js("MC.key('players')")
    await p.page.click("#sbSearch")
    await p.page.keyboard.type("Kajii")
    check("the search box takes letters", await p.js("[...document.querySelectorAll('#sbList .row')].every(r => /Kajii/.test(r.textContent))"))
    await p.press("Escape")
    await closed("after ESC in the player list")

    # dialog
    await p.sent()
    await p.recv([["dlg", states.TELEPORT]])
    await p.press("ArrowDown", "ArrowDown", "ArrowDown", "ArrowUp", "Enter")
    sent = await p.sent("dlg_resp")
    check("list: the arrows choose, ENTER is the left button", sent == [["dlg_resp", [30, 1, 2, "Race"]]], sent)
    await p.recv([["dlg", states.TELEPORT]])
    await p.press("End")
    rows = await p.js("(() => { const l = document.querySelector('#dl .dlist').getBoundingClientRect(), r = document.querySelector('#dlList tr.on').getBoundingClientRect(); return [r.bottom <= l.bottom + 1, r.top >= l.top - 1]; })()")
    check("the chosen row is scrolled into sight", rows == [True, True], rows)
    await p.press("Escape")
    sent = await p.sent("dlg_resp")
    check("ESC is the right button", sent and sent[0][1][:2] == [30, 0], sent)
    await p.recv([["dlg", states.LOGIN]])
    await p.page.wait_for_timeout(150)
    await p.page.keyboard.type("secret 1")
    await p.press("Enter")
    sent = await p.sent("dlg_resp")
    check("password box: type and ENTER", sent == [["dlg_resp", [2, 1, -1, "secret 1"]]], sent)
    await p.recv([["dlg", states.RULES]])
    await p.press("Enter")
    check("message box: ENTER accepts", (await p.sent("dlg_resp"))[0][1][:2] == [3, 1])
    await p.recv([["dlg", states.TELEPORT]])
    await p.js("MC.key('chat')")
    check("T does nothing while a dialog is open", not await p.js("document.body.classList.contains('cb')"))
    await p.press("Escape")

    # penunjuk tetikus
    for name, on, off in (("class selection", ["spawn", {"v": 1, "c": 1, "n": 3, "s": 0}], ["spawn", {"v": 0}]), ("a server menu", ["menu", states.MENU], ["menu_hide", None]),
                          ("the object editor", ["oe", {"m": 1, "a": 1}], ["oe", 0])):
        await p.recv([on])
        shown = await p.js("__pointer")
        await p.recv([off])
        check(f"{name}: the mouse pointer is there, and gone afterwards", shown == 1 and await p.js("__pointer") == 0)
    await p.recv([["spawn", {"v": 1, "c": 1, "n": 3, "s": 0}]])
    await p.sent()
    await p.page.click("#spw .spb >> nth=1")
    sent = [s[0] for s in await p.sent()]
    check("class selection: a click on SPAWN", "sp_spawn" in sent, sent)
    await p.page.screenshot(path=str(out / "game.png"))
    check("no script errors in the game page", not p.errors, p.errors)
    await p.page.close()


async def launcher(browser, out):
    p = Page(await browser.new_page(viewport={"width": 1280, "height": 720}))
    await p.page.add_init_script(layout_check.pc_launcher_script().replace("window.mcNative={send:()=>{}};", NATIVE))
    await p.page.goto((ROOT / "source/ui/launcher/index.html").as_uri() + "?pc=1")
    await p.page.wait_for_timeout(1000)
    check("launcher: it asks for its state", ["ready", []] in await p.sent())
    await p.page.evaluate(layout_check.PC_START, layout_check.L_CONTENT)
    await p.page.wait_for_function("S.screen === 'sMain'", timeout=30000)
    await p.page.wait_for_timeout(900)
    check("the player's name is filled in", await p.js("document.getElementById('nick').value") == "Haikal_Zulkifli")
    await p.sent()
    await p.page.mouse.move(420, 27)
    await p.page.mouse.down()
    await p.page.mouse.up()
    check("the bar at the top drags the window", ["drag", []] in await p.sent())
    await p.page.click("#bMin")
    sent = await p.sent()
    check("the minimize button, which does not drag", ["minimize", []] in sent and ["drag", []] not in sent, sent)
    await p.page.click("#bSet")
    tabs = await p.js("[...document.querySelectorAll('#tabs .tab')].map(t => t.textContent)")
    check("the tabs the user chose, as far as they work", tabs == ["SA-MP", "Graphics", "Launcher", "Game Files"], tabs)
    rows = "[...document.querySelectorAll('#setBody .opt .n')].map(n => n.textContent)"
    check("SA-MP: address and switch", await p.js(rows) == ["Server Address", "SA-MP Client"], await p.js(rows))
    await p.page.click(".sampaddr input")
    await p.page.keyboard.press("Control+a")
    await p.page.keyboard.type("127.0.0.1:7777")
    await p.press("Enter")
    sent = await p.sent("setSetting")
    check("a new address is saved", sent == [["setSetting", ["sampAddress", "127.0.0.1:7777"]]], sent)
    await p.page.click("#tabs .tab >> nth=1")
    check("Graphics, full screen: no window size to choose", await p.js(rows) == ["Display Mode", "FPS Limit"], await p.js(rows))
    fps = await p.js("[...document.querySelectorAll('#setBody .opt:last-child .btn')].map(b => b.textContent)")
    check("FPS 30, 60 and 90 on a 144 Hz monitor", fps == ["30", "60", "90"], fps)
    await p.page.click("text='Window'")
    check("in a window: the size", await p.js(rows) == ["Display Mode", "Resolution", "FPS Limit"], await p.js(rows))
    await p.page.click("text='1280x720'")
    await p.page.click("#setBody .opt:last-child .btn >> nth=0")
    sent = await p.sent("setSetting")
    check("each choice is saved", [s[1] for s in sent] == [["display", "Window"], ["resolution", "1280x720"], ["sampFps", "30"]], sent)
    await p.press("Escape")
    check("ESC goes back to the first page", await p.js("S.screen") == "sMain")
    await p.page.click("#bSet")
    await p.page.click("#tabs .tab >> nth=1")
    check("and the choices are still there", await p.js("[S.settings.display, S.settings.resolution, S.settings.sampFps]") == ["Window", "1280x720", 30])
    await p.page.click("#tabs .tab >> nth=3")
    await p.page.click("text='CHANGE'")
    check("Game Folder asks Windows for a folder", ["pickFolder", ["installPath"]] in await p.sent())
    await p.press("Escape")
    await p.press("Escape")
    check("ESC on the first page asks before it closes", await p.js("document.getElementById('modal').classList.contains('on')"))
    await p.press("Escape")
    check("ESC again: stay", not await p.js("document.getElementById('modal').classList.contains('on')"))
    await p.sent()
    await p.page.click("#btnPlay")
    check("PLAY sends the name", ["play", ["Haikal_Zulkifli"]] in await p.sent())
    await p.js("MCL.on('playError', {message: 'Game data incomplete'})")
    check("and can be pressed again after a problem", not await p.js("document.getElementById('btnPlay').disabled"))
    await p.page.screenshot(path=str(out / "launcher.png"))
    check("no script errors in the launcher", not p.errors, p.errors)
    await p.page.close()


async def main(folder):
    out = pathlib.Path(folder)
    out.mkdir(parents=True, exist_ok=True)
    path = shutil.which("google-chrome") or shutil.which("chromium")
    async with async_playwright() as p:
        browser = await (p.chromium.launch(executable_path=path, headless=True) if path else p.chromium.launch(headless=True))
        await game(browser, out)
        await launcher(browser, out)
        await browser.close()
    print(f"{failed} checks failed")
    return 1 if failed else 0


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("usage: check_pc.py <output folder>")
    sys.exit(asyncio.run(main(sys.argv[1])))
