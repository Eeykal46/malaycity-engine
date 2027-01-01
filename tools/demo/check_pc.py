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

NATIVE = """window.__sent = []; window.__modal = 0; window.__pointer = 0; window.__keys = 0; window.__hots = [];
window.mcNative = {send: (e, j) => __sent.push([e, JSON.parse(j || '[]')]), setModal: b => { __modal = b ? 1 : 0 }, setHot() {}, setHots: t => { __hots = JSON.parse(t) },
  showIme() {}, takeKeys: on => { __keys = on }, setPointer: n => { __pointer = +n || 0 }};"""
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
    hidden = await p.js("['#kp', '#tk', '#pb'].every(s => getComputedStyle(document.querySelector(s)).display === 'none')")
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
    box = "[document.getElementById('cbIn').value, MC.page.S.cb, __modal]"
    await p.js("MC.key('chat', 'f6')")
    now = await p.js(box)
    check("F6 opens the box, and what was not sent is still in it", now == ["/me waves", True, 1], now)
    await p.press("F6")
    check("F6 closes it", await p.js("!MC.page.S.cb && !__modal"))
    await p.js("MC.key('chat', '`')")
    await p.js("MC.type('\\b\\bXY')")
    now = await p.js(box)
    check("letters typed at once continue that text", now[0] == "/me wavXY", now)
    await p.js("MC.away()")
    check("ALT+TAB closes it", await p.js("!MC.page.S.cb && !__modal"))
    await p.js("MC.key('chat', 't')")
    await p.page.keyboard.press("Control+A")
    await p.press("Backspace", "Enter")
    await p.sent()
    await p.js("MC.key('chat', 't')")
    check("deleted text does not come back", (await p.js(box))[0] == "")
    for name, wanted in (("F4", "f4"), ("F5", "f5"), ("F7", "f7"), ("F9", "f9"), ("F10", "f10")):
        await p.press(name)
        sent = await p.sent("hotkey")
        check(f"{name} in the chat box goes to the game", sent == [["hotkey", [wanted, 1]]] + ([["hotkey", [wanted, 0]]] if name in ("F5", "F10") else []), sent)
    await p.page.keyboard.type("not sent")
    await p.press("Alt+Enter")
    sent = [s[0] for s in await p.sent() if s[0] in ("window", "chat_send", "chat_close")]
    now = await p.js(box)
    check("ALT+ENTER in the chat box: window or full screen, the text stays and is not sent", sent == ["window"] and now == ["not sent", True, 1], [sent, now])
    await p.page.keyboard.press("Control+A")
    await p.press("Backspace")
    await p.page.keyboard.down("F5")
    await p.js("window.dispatchEvent(new Event('blur'))")
    sent = await p.sent("hotkey")
    check("another window in front while F5 is held: let go", sent == [["hotkey", ["f5", 1]], ["hotkey", ["f5", 0]]], sent)
    await p.page.keyboard.up("F5")
    check("once", not await p.sent("hotkey"))
    await p.press("F8")
    check("F8 in the chat box takes a picture", len(await p.sent("picture")) == 1)
    await p.press("b")
    check("B is a letter while typing, not a voice key", not await p.sent("vkey") and (await p.js(box))[0] == "b")
    await p.press("Backspace", "Escape")

    # log chat tanpa kotak taip
    await p.recv(states.chat() + states.chat())
    top = "document.getElementById('ch').scrollTop"
    end = await p.js(top)
    await p.js("MC.key('older')")
    await p.page.wait_for_timeout(60)
    up = await p.js(top)
    check("PAGE UP reads older lines without the box", 0 <= up < end and await p.js("document.getElementById('ch').classList.contains('up')"), (up, end))
    await p.recv(states.chat(1))
    check("a new line does not throw the reader back", await p.js(top) == up)
    for _ in range(4):
        await p.js("MC.key('newer')")
    await p.page.wait_for_timeout(60)
    check("PAGE DOWN back to the newest", await p.js("(c => c.scrollTop + c.clientHeight >= c.scrollHeight - 2 && !c.classList.contains('up'))(document.getElementById('ch'))"))
    await p.recv(states.chat(1))
    check("and it follows the new lines again", await p.js("(c => c.scrollTop + c.clientHeight >= c.scrollHeight - 2)(document.getElementById('ch'))"))
    rows = await p.js("(c => { const b = c.getBoundingClientRect(), l = c.lastElementChild.getBoundingClientRect(); return [Math.round(b.bottom - l.bottom), c.clientHeight, c.scrollHeight > c.clientHeight] })(document.getElementById('ch'))")
    check("the newest line sits on the last row", rows[0] == 0, rows)

    # F1
    await p.sent()
    await p.js("MC.key('help')")
    listed = "[...document.querySelectorAll('#dlBody .keys b')].map(b => b.textContent + ' = ' + b.nextSibling.textContent)"
    rows = await p.js(listed)
    check("F1 opens the list of keys, without voice chat on this server", len(rows) == 12 and rows[2] == "F1 = This list" and not any("Talk" in r for r in rows), rows)
    check("and no key that does nothing", not any(r.startswith("F11") for r in rows), rows)
    fits = await p.js("(p => { const b = p.getBoundingClientRect(), t = document.querySelector('#dlBody .keys'); return [b.top >= 0, b.bottom <= innerHeight, t.scrollHeight <= t.clientHeight] })(document.querySelector('#dl .panel'))")
    check("all of it fits", fits == [True, True, True], fits)
    await p.page.screenshot(path=str(out / "f1.png"))
    await p.press("F1")
    check("F1 again closes it, the server is not told", not await p.js("MC.page.S.dl") and not await p.sent("dlg_resp"))
    await p.recv([["tk", {"v": 1, "x": 0, "k": 90}]])
    await p.js("MC.key('chat', 't')")
    await p.page.keyboard.type("half a line")
    await p.press("F1")
    rows = await p.js(listed)
    check("F1 while typing: the list, with the voice key of this server", "Z = Talk (hold)" in rows and not await p.js("MC.page.S.cb"), rows)
    await p.press("Escape")
    await p.js("MC.key('chat', 't')")
    check("ESC closes the list, the text waited in the chat box", not await p.js("MC.page.S.dl") and await p.js("document.getElementById('cbIn').value") == "half a line")
    await p.press("Control+A", "Backspace", "Escape")
    await p.js("MC.key('players')")
    await p.js("MC.key('help')")
    check("F1 closes the player list first", await p.js("[MC.page.S.sb, MC.page.S.dl]") == [False, True])
    await p.press("Enter")
    await p.recv([["ld", {"p": 0.5}]])
    await p.js("MC.key('help')")
    check("nothing opens behind the loading screen", not await p.js("MC.page.S.dl"))
    await p.recv([["ld", {"off": 1}]])
    await p.page.wait_for_function("!McLoading.on()")
    await p.sent()
    await p.recv([["dlg", states.RULES]])
    await p.press("F1")
    check("a dialog of the server is left alone", await p.js("MC.page.dialog().id") == states.RULES["id"] and not await p.js(listed))
    await p.press("Enter")
    check("and answered as usual", len(await p.sent("dlg_resp")) == 1)

    # kekunci yang ditukar dalam launcher: chat = Y, senarai = butang tetikus 4, penumpang = T, kekunci voice server (Z) = X
    await p.recv([["keys", {"84": ["Y", 89], "89": ["MOUSE 4", 0], "9": ["MOUSE 5", 0], "71": ["T", 84], "90": ["X", 88], "88": ["Z", 90]}]])
    await p.js("MC.key('help')")
    rows = await p.js(listed)
    check("changed keys: the list shows what to press", {"Y, `, F6 = Chat", "MOUSE 5 = Player list", "T = Enter a vehicle as passenger", "X = Talk (hold)",
                                                         "MOUSE 4, N, H, 2, ALT = Keys for the server's own scripts"} <= set(rows), rows)
    await p.press("F1")
    await p.recv([["tds", 1]])
    await p.press("t")
    before = await p.js("MC.page.S.cb")
    await p.press("y")
    check("while choosing a TextDraw: Y opens the chat, T does not", not before and await p.js("MC.page.S.cb"))
    await p.press("Escape")
    await p.recv([["tds", 0], ["keys", {}]])
    await p.js("MC.key('chat', 'SPACE')")
    await p.page.evaluate("dispatchEvent(new KeyboardEvent('keydown', {key: ' ', code: 'Space', keyCode: 32, repeat: true, cancelable: true, bubbles: true}))")
    check("SPACE as chat key: held down, it types nothing", await p.js("document.getElementById('cbIn').value") == "")
    await p.press("Escape")

    # F5
    await p.recv([["stats", states.NETWORK]])
    place = await p.js("(b => [b.left, b.top, b.right, b.bottom])(document.getElementById('net').getBoundingClientRect())")
    check("F5: the graphs, top left", place[:2] == [22, 50] and place[2] < 400 and place[3] < 500, place)
    hidden = "['ch', 'kf'].map(i => getComputedStyle(document.getElementById(i)).visibility)"
    check("chat and kill feed make room", await p.js(hidden) == ["hidden", "hidden"])
    text = await p.js("[...document.querySelectorAll('#net [data-v]')].map(e => e.textContent)")
    check("the numbers", text == ["60", "38", "18.4 / 6.1", "0.0 %", "14", "87", "612", "1", "30 ms", "214 MB", "912 MB"], text)
    line = await p.js("document.querySelector('#net [data-p=ping]').getAttribute('d')")
    points = [[float(v) for v in q.split()] for q in line.replace("M", "L").split("L") if q]
    check("120 points, the newest at the right edge", len(points) == 120 and points[0][0] == 0 and points[-1][0] == 320, line[:60])
    check("the ping peak is the highest point", min(points, key=lambda q: q[1])[0] == round(43 * 320 / 119, 1), min(points, key=lambda q: q[1]))
    await p.page.screenshot(path=str(out / "f5.png"))
    short = {**states.NETWORK, "ping": -1, "h": [[60, 61], [-1, -1], [1, 2], [0, 0]]}
    await p.recv([["stats", short]])
    lines = await p.js("['fps', 'ping', 'speed'].map(k => document.querySelector(`#net [data-p=${k}]`).getAttribute('d'))")
    check("a second after the start: a short line at the right, no ping yet", lines[0].startswith("M317.3 ") and lines[0].count("L") == 1 and lines[1] == "", lines)
    check("an unknown ping is a dash", await p.js("document.querySelector('#net [data-v=ping]').textContent") == "-")
    await p.recv([["stats", None]])
    check("let go: gone, the chat is back", await p.js("getComputedStyle(document.getElementById('net')).display") == "none" and await p.js(hidden) == ["visible", "visible"])

    # F7, F9, F10
    shown = "['#ch', '#kf'].map(s => getComputedStyle(document.querySelector(s)).display !== 'none')"
    outline = "getComputedStyle(document.querySelector('#ch .l')).textShadow !== 'none'"
    now = [await p.js(shown), await p.js(outline)]
    await p.recv([["chat_mode", 1]])
    now.append([await p.js(shown), await p.js(outline)])
    await p.recv([["chat_mode", 0]])
    now.append(await p.js(shown))
    await p.recv([["chat_mode", 2], ["kf_on", 0]])
    now.append([await p.js(shown), await p.js(outline)])
    await p.recv([["kf_on", 1], ["clean", 1]])
    now.append([await p.js(shown), await p.js("getComputedStyle(document.body).opacity")])
    await p.recv([["clean", 0]])
    now.append(await p.js("getComputedStyle(document.body).opacity"))
    wanted = [[True, True], True, [[True, True], False], [False, True], [[True, False], True], [[True, True], "0"], "1"]
    check("F7: normal, no outline, hidden; F9: kill feed; F10: everything", now == wanted, now)

    # voice
    await p.recv([["mic", {"st": 1, "t": 0}]])
    check("the island says that the microphone is on", "Talking" in await p.js("document.getElementById('isl').textContent"))
    await p.recv([["mic", {"st": 0, "t": 0}]])
    check("and stops", await p.js("document.getElementById('isl').classList.contains('hide')"))

    # huruf yang ditaip sebelum kotak sempat memegang papan kekunci (mc_pc_ui.cpp menyimpannya)
    async def empty_box():
        await p.page.keyboard.press("Control+A")
        await p.press("Backspace", "Escape")

    async def early(text, in_the_box=""):
        opened = await p.js("MC.key('chat', 't')")
        await p.page.wait_for_timeout(100)
        await p.page.keyboard.type(in_the_box)
        await p.page.evaluate("t => MC.type(t)", text)
        return opened

    check("T says that the box is open", await early("he", "llo") is True)
    value = await p.js("[document.getElementById('cbIn').value, document.getElementById('cbIn').selectionStart, document.getElementById('cbCnt').textContent]")
    check("early letters come before the ones typed in the box", value == ["hello", 5, "5/128"], value)
    await empty_box()
    await p.sent()
    await early('/pm 3 "quo\\te" helo\blo\n')
    sent = await p.sent("chat_send")
    check("early ENTER sends, BACKSPACE deletes", sent == [["chat_send", ['/pm 3 "quo\\te" hello']]], sent)
    await closed("after an early ENTER")
    await early("oops\x1b")
    sent = [s[0] for s in await p.sent()]
    check("early ESC closes the box without sending", "chat_close" in sent and "chat_send" not in sent and not await p.js("MC.page.S.cb"), sent)
    await p.js("MC.key('chat', 't')")
    await empty_box()
    await p.js("MC.key('chat', 't')")
    repeats = "[1, 2, 3].map(() => !document.getElementById('cbIn').dispatchEvent(new KeyboardEvent('keydown', {key: 't', repeat: true, bubbles: true, cancelable: true})))"
    check("T still held: its repeats are no letters", await p.js(repeats) == [True] * 3)
    await p.page.keyboard.type("a")
    check("until another key is pressed", await p.js(repeats) == [False] * 3)
    await empty_box()
    await p.recv([["dlg", states.RULES]])
    check("a dialog is open: T says no", await p.js("MC.key('chat')") is False)
    await p.press("Enter")
    await p.sent()

    # senarai pemain
    await p.js("MC.key('players')")
    await p.recv([["players", states.PLAYERS]])
    check("TAB opens the player list with the server's name", await p.js("document.querySelector('#sb .gat').textContent") == states.PLAYERS["srv"])
    sent = [s[0] for s in await p.sent()]
    check("and asks the game for the players, and to hide radar and money", sent.count("sb_open") == 1 and "sb_close" not in sent and "hotkey" in sent, sent)
    owners = "[__modal, __keys, __pointer, JSON.stringify(__hots)]"
    now = await p.js(owners)
    check("the mouse belongs to the list, the keyboard to the game: the player can walk on", now == [0, 0, 1, "[[0,0,1,1]]"], now)
    chat = "[getComputedStyle(document.getElementById('ch')).visibility, getComputedStyle(document.getElementById('kf')).visibility]"
    check("chat and kill feed are out of the way, like SA-MP PC", await p.js(chat) == ["hidden", "hidden"])
    await p.js("MC.key('players')")
    sent = await p.sent()
    check("TAB again closes it", [s[0] for s in sent].count("sb_close") == 1 and not [s for s in sent if s[0] == "sb_open"], sent)
    check("they are back, and so is the display of the game", await p.js(chat) == ["visible", "visible"] and ["hotkey", ["list", 0]] in sent, sent)
    now = await p.js(owners)
    check("and the mouse turns the camera again", now[:3] == [0, 0, 0] and now[3] != "[[0,0,1,1]]", now)
    for leave in ("Tab", "Escape"):
        await p.js("MC.key('players')")
        await p.page.click("#sbSearch")
        check("a click on the search box: the keyboard is the page's", (await p.js(owners))[:3] == [0, 1, 1])
        await p.page.keyboard.type("Kajii")
        rows = await p.js("[...document.querySelectorAll('#sbList .row')].map(r => r.textContent)")
        check("it takes letters", 0 < len(rows) < 40 and all("Kajii" in r for r in rows), rows[:4])
        await p.press(leave)
        check(f"{leave} closes the list and gives everything back", (await p.js(owners))[:3] == [0, 0, 0] and not await p.js("MC.page.S.sb"))
    await p.js("MC.key('players')")
    await p.page.click("#sbSearch")
    await p.page.click("#sbList .row")
    marked = await p.js("[...document.querySelectorAll('#sbList .row.mark')].map(r => +r.dataset.id)")
    check("one click marks a name", not await p.sent("sb_click") and marked == [states.PLAYERS["p"][0][0]] and await p.js("MC.page.S.sb"), marked)
    await p.page.wait_for_timeout(600)
    await p.page.dblclick("#sbList .row")
    sent = await p.sent("sb_click")
    check("two clicks choose it", sent == [["sb_click", [states.PLAYERS["p"][0][0]]]], sent)
    await p.page.wait_for_timeout(200)
    await p.js("MC.key('players')")
    spot = await p.js("(r => [r.x + 200, r.y + r.height / 2])(document.querySelectorAll('#sbList .row')[2].getBoundingClientRect())")
    await p.page.mouse.move(*spot)
    await p.page.mouse.click(*spot)
    await p.page.mouse.down(click_count=2)
    fewer = {**states.PLAYERS, "p": [[*r[:4], r[4] + 9, *r[5:]] for r in states.PLAYERS["p"][1:]]}  # orang pertama keluar, semua ping bertukar
    await p.recv([["players", fewer]])
    await p.page.mouse.up(click_count=2)
    sent = await p.sent("sb_click")
    check("the list changes while the button is down: still the name that was pressed", sent == [["sb_click", [states.PLAYERS["p"][2][0]]]], sent)
    rows = await p.js("[...document.querySelectorAll('#sbList .row')].map(r => [...r.children].map(c => c.textContent).join('|'))")
    wanted = [f"{r[0]}|{r[1]}|{r[3]}|{r[4]}" for r in fewer["p"]]
    check("every row shows the new numbers", [r.replace(" BOT", "") for r in rows] == wanted, (rows[:3], wanted[:3]))
    await p.page.wait_for_timeout(200)
    await p.js("MC.key('players')")
    await p.js("MC.key('chat')")
    check("T with the list open: the chat box", await p.js("__modal && MC.page.S.cb && !MC.page.S.sb"))
    await p.press("Escape")
    await p.js("MC.key('players')")
    await p.page.click("#sbSearch")
    await p.recv([["dlg", states.RULES]])
    check("a dialog over the list has the keyboard", await p.js("__modal"))
    await p.press("Enter")
    await p.js("MC.back()")
    await closed("after the list and the dialog")

    # klik di luar kotak chat atau senarai menutupnya (samp.dll pun)
    size = p.page.viewport_size
    await p.js("MC.key('chat')")
    await p.page.keyboard.type("kept")
    await p.page.mouse.click(size["width"] * .7, size["height"] * .8)
    check("a click beside the chat box closes it", not await p.js("MC.page.S.cb"))
    await p.js("MC.key('chat')")
    check("what was typed is still there", await p.js("document.querySelector('#cbIn').value") == "kept")
    await p.page.fill("#cbIn", "")
    line = await p.js("(r => [r.x + 90, r.y + r.height / 2])(document.querySelector('#ch > :last-child').getBoundingClientRect())")
    await p.page.mouse.click(*line)
    check("a click on the chat lines too: they are not a button here", not await p.js("MC.page.S.cb"))
    await p.js("MC.key('chat')")
    label = await p.js("(r => [r.x + 18, r.y + r.height / 2])(document.querySelector('#cb .cbin').getBoundingClientRect())")
    await p.page.mouse.click(*label)
    await p.page.keyboard.type("on")
    check("a click on SAY: the box keeps the keyboard", await p.js("MC.page.S.cb && document.querySelector('#cbIn').value") == "on")
    await p.page.fill("#cbIn", "")
    await p.press("Escape")
    await p.js("MC.key('players')")
    await p.page.wait_for_timeout(100)
    await p.page.mouse.click(size["width"] * .97, size["height"] * .8)
    check("a click beside the list closes it", not await p.js("MC.page.S.sb"))
    await closed("after clicks beside them")

    # dialog
    await p.sent()
    await p.recv([["dlg", states.TELEPORT]])
    await p.press("ArrowDown", "ArrowDown", "ArrowDown", "ArrowUp", "Enter")
    sent = await p.sent("dlg_resp")
    check("list: the arrows choose, ENTER is the left button", sent == [["dlg_resp", [30, 1, 2, "Race"]]], sent)
    row = "#dlList tr[data-i] >> nth="
    await p.recv([["dlg", states.TELEPORT]])
    for n in (0, 1, 1):  # yang pertama sudah ditanda; klik satu-satu, bukan klik dua kali
        await p.page.click(row + str(n))
        await p.page.wait_for_timeout(600)
    marked = await p.js("[...document.querySelectorAll('#dlList tr[data-i]')].findIndex(r => r.classList.contains('on'))")
    sent = await p.sent("dlg_resp")
    check("list: a click only marks a row", marked == 1 and not sent, (marked, sent))
    await p.page.dblclick(row + "2")
    sent = await p.sent("dlg_resp")
    check("a double click is the left button", sent == [["dlg_resp", [30, 1, 2, "Race"]]], sent)
    await p.recv([["dlg", states.TELEPORT]])
    await p.press("End")
    rows = await p.js("(() => { const l = document.querySelector('#dl .dlist').getBoundingClientRect(), r = document.querySelector('#dlList tr.on').getBoundingClientRect(); return [r.bottom <= l.bottom + 1, r.top >= l.top - 1]; })()")
    check("the chosen row is scrolled into sight", rows == [True, True], rows)
    await p.press("Escape")
    sent = await p.sent("dlg_resp")
    check("ESC is the right button", sent and sent[0][1][:2] == [30, 0], sent)
    await p.recv([["dlg", states.LOGIN]])
    await p.page.wait_for_timeout(150)
    await p.page.click("#dlBody .dtext")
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
    for name, on, off, why in (("class selection", ["spawn", {"v": 1, "c": 1, "n": 3, "s": 0}], ["spawn", {"v": 0}], 1),
                               ("a server menu", ["menu", states.MENU], ["menu_hide", None], 2), ("the object editor", ["oe", {"m": 1, "a": 1}], ["oe", 0], 3),
                               ("choosing an object", ["so", 1], ["so", 0], 3)):
        await p.recv([on])
        shown = await p.js("__pointer")
        await p.recv([off])
        check(f"{name}: the mouse pointer is there, and gone afterwards", shown == why and await p.js("__pointer") == 0, shown)

    # menu server: baris yang dipilih papan kekunci datang dari game
    await p.recv([["menu", states.MENU], ["menu_sel", 2]])
    mark = "[...document.querySelectorAll('#mnRows .r')].findIndex(r => r.classList.contains('on'))"
    check("a menu row chosen with the arrows is marked", await p.js(mark) == 2)
    await p.page.wait_for_timeout(350)
    await p.sent()
    await p.page.click("#mnRows .r >> nth=1")
    sent = [s for s in await p.sent() if s[0].startswith("menu")]
    check("a click marks another one and tells the game", await p.js(mark) == 1 and sent == [["menu_at", [states.MENU["id"], 1]]], sent)
    await p.recv([["menu_hide", 1]])

    # pilih TextDraw dengan tetikus
    await p.recv([["tds", 1]])
    await p.page.mouse.move(700, 500)
    await p.page.wait_for_timeout(60)
    sent = [s[1] for s in await p.sent("td_touch")]
    check("TextDraw selection: the pointer marks without a click", sent and sent[-1][0] == 1 and abs(sent[-1][1] - 700 / 1351) < .002 and await p.js("__modal"), sent)
    await p.page.mouse.down()
    await p.page.mouse.up()
    await p.page.wait_for_timeout(60)
    sent = [s[1][0] for s in await p.sent("td_touch")]
    check("a click, and it is still marked afterwards", sent == [0, 2, 1], sent)
    for _ in range(12):
        await p.recv([["cmsg", {"c": "FFFFFF", "t": "a long line of the chat in front of the buttons that the server has drawn there"}]])
    line = await p.js("(r => [r.x + 200, r.y + r.height / 2])(document.querySelector('#ch > :last-child').getBoundingClientRect())")
    await p.page.mouse.move(*line)
    await p.page.mouse.down()
    await p.page.mouse.up()
    sent = [s[1][0] for s in await p.sent("td_touch")]
    check("a TextDraw behind the chat lines can be clicked", sent == [1, 0, 2, 1] and not await p.js("MC.page.S.cb"), sent)
    await p.press("b")
    sent = await p.sent("vkey")
    check("voice keys work there", sent == [["vkey", [66, 1]], ["vkey", [66, 0]]], sent)
    await p.press("t")
    await p.page.keyboard.type("hi")
    check("T opens the chat, without its own letter", await p.js(box) == ["hi", True, 1])
    await p.press("Enter")
    check("and the selection goes on", await p.js("MC.page.S.tds && !MC.page.S.cb && __modal === 1"))
    await p.press("Tab")
    check("TAB opens the list", await p.js("MC.page.S.sb"))
    await p.press("Tab")
    await p.sent()
    await p.press("Escape")
    check("ESC leaves the selection", len(await p.sent("td_cancel")) == 1)
    await p.recv([["tds", 0]])
    await closed("after the TextDraw selection")
    await p.recv([["spawn", {"v": 1, "c": 1, "n": 3, "s": 0}]])
    await p.sent()
    await p.page.click("#spw .spb >> nth=1")
    sent = [s[0] for s in await p.sent()]
    check("class selection: a click on SPAWN", "sp_spawn" in sent, sent)
    await p.page.screenshot(path=str(out / "game.png"))
    check("no script errors in the game page", not p.errors, p.errors)
    await p.page.close()


async def controls(p, out):
    """Tab Controls: kotak kekunci. Yang dipaparkan dibandingkan dengan yang asal + yang diminta."""
    keys = "Object.fromEntries([...document.querySelectorAll('.keys > div')].map(d => [d.firstChild.textContent, d.lastChild.textContent]))"
    tab = lambda name: p.page.click(f"#tabs .tab:text-is('{name}')")  # noqa: E731
    pick = lambda action: p.page.click(f".keys > div:has(button[aria-label='{action}']) button")  # noqa: E731
    await tab("Controls")
    usual = await p.js(keys)
    check("Controls: 15 keys", usual == {"Forward": "W", "Backward": "S", "Left": "A", "Right": "D", "Sprint": "SPACE", "Jump": "L SHIFT", "Crouch": "C", "Aim": "MOUSE R",
                                         "Fire": "MOUSE L", "Enter / Exit Car": "F", "Passenger": "G", "Look Back": "MOUSE M", "Chat": "T", "Player List": "TAB", "Voice": "B"}, usual)
    await p.page.click("#setBody .opt:has-text('Steer With Mouse') .sw")
    check("Steer With Mouse", await p.sent("setSetting") == [["setSetting", ["steerWithMouse", "true"]]])

    async def now(name, *saved, **changed):
        shown = await p.js(keys)
        check(name, shown == {**usual, **{k.replace("_", " "): v for k, v in changed.items()}}, shown)
        sent = [[s[1][0], *(json.loads(s[1][1])[k] for k in ("forward", "backward"))] for s in await p.sent("setSetting")]
        check("  saved" if saved else "  nothing is saved", sent == ([["keys", *saved]] if saved else []), sent)

    await pick("Forward")
    await p.page.screenshot(path=str(out / "launcher_controls.png"))
    await now("a click: the box waits", Forward="PRESS A KEY")
    await p.press("e")
    await now("E is Forward", "KeyE", "KeyS", Forward="E")
    await pick("Backward")
    await p.press("e")
    await now("a key in use: the two change places", "KeyS", "KeyE", Forward="S", Backward="E")
    await pick("Forward")
    await p.press("Escape")
    await now("ESC: nothing changes", Forward="S", Backward="E")
    check("and the settings stay open", await p.js("S.screen") == "sSet")
    await pick("Sprint")
    await p.press("F5")
    await now("F5 belongs to SA-MP: refused, it goes on waiting", Forward="S", Backward="E", Sprint="PRESS A KEY")
    check("and says so", await p.js("document.getElementById('isTxt').textContent") == "This key cannot be used")
    await p.press("Tab")
    await now("TAB is a key like the others", "KeyS", "KeyE", Forward="S", Backward="E", Sprint="TAB", Player_List="SPACE")
    await pick("Crouch")
    await tab("Voice")  # butang kiri: kekunci, bukan klik
    await p.page.wait_for_timeout(120)
    changed = {"Forward": "S", "Backward": "E", "Sprint": "TAB", "Player List": "SPACE", "Crouch": "MOUSE L", "Fire": "C"}
    await now("the left mouse button is Crouch", "KeyS", "KeyE", **changed)
    check("and the tab under it did not open", await p.js("S.tab") == "k")
    await pick("Voice")
    await p.page.click("#setBody", button="right")
    await p.page.wait_for_timeout(120)
    await now("the right one is Voice", "KeyS", "KeyE", **changed, Voice="MOUSE R", Aim="B")
    await pick("Passenger")
    await p.js("['mousedown', 'mouseup'].forEach(n => document.body.dispatchEvent(new MouseEvent(n, {button: 3, bubbles: true, cancelable: true})))")
    await p.page.wait_for_timeout(120)
    changed.update({"Voice": "MOUSE R", "Aim": "B", "Passenger": "MOUSE 4"})
    await now("button 4 is Passenger", "KeyS", "KeyE", **changed)
    await pick("Passenger")
    await p.js("dispatchEvent(new Event('blur'))")
    await now("another window in front: it stops waiting", **changed)
    await tab("Voice")
    check("the next click is a click again", await p.js("S.tab") == "v")
    await p.press("Escape")
    check("ESC goes back when nothing waits", await p.js("S.screen") == "sMain")
    await p.page.click("#bSet")
    await tab("Controls")
    await now("the keys are still there", **changed)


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
    await p.js("MCL.on('check', {status: 'app_update', apkUrl: 'malaycity:update'})")
    await p.page.click("#modalBtns >> text='Update'")
    check("a new build of the app: Update", ["openUrl", ["malaycity:update"]] in await p.sent())
    await p.js("MCL.on('selfupd', {state: 'start'})")
    check("it says that it is updating", "Updating" in await p.js("document.getElementById('isTxt').textContent"))
    await p.js("MCL.on('selfupd', {state: 'error', message: 'Not enough disk space.'})")
    check("or why it could not", await p.js("document.getElementById('mP').textContent") == "Not enough disk space.")
    await p.page.click("#modalBtns >> text='OK'")
    await p.page.click("#bSet")
    tabs = await p.js("[...document.querySelectorAll('#tabs .tab')].map(t => t.textContent)")
    check("the tabs the user chose", tabs == ["SA-MP", "Graphics", "Controls", "Voice", "Launcher", "Game Files"], tabs)
    rows = "[...document.querySelectorAll('#setBody .opt .n')].map(n => n.textContent)"
    check("SA-MP: address and switch", await p.js(rows) == ["Server Address", "SA-MP Client"], await p.js(rows))
    await p.page.click(".sampaddr input")
    await p.page.keyboard.press("Control+a")
    await p.page.keyboard.type("127.0.0.1:7777")
    await p.press("Enter")
    sent = await p.sent("setSetting")
    check("a new address is saved", sent == [["setSetting", ["sampAddress", "127.0.0.1:7777"]]], sent)
    await p.page.click("#tabs .tab >> nth=1")
    check("Graphics", await p.js(rows) == ["Display Mode", "Resolution", "FPS Limit", "Anti-Aliasing", "Draw Distance"], await p.js(rows))
    choices = "n => [...[...document.querySelectorAll('#setBody .opt')].find(o => o.querySelector('.n').textContent === n).querySelectorAll('.btn')].map(b => b.textContent)"
    fps = await p.page.evaluate(choices, "FPS Limit")
    check("FPS up to 120 on a 144 Hz monitor", fps == ["30", "60", "90", "120"], fps)
    sizes = await p.page.evaluate(choices, "Resolution")
    check("full screen: size of the picture, up to the monitor's", sizes[-1] == "3840x2160", sizes)
    await p.page.click("text='1600x900'")
    await p.page.click("text='4x'")
    await p.page.click("text='Window'")
    sizes = await p.page.evaluate(choices, "Resolution")
    check("in a window: size of the window", sizes[-1] == "2560x1440", sizes)
    await p.page.click("text='1280x720'")
    await p.page.click("text='30'")
    await p.page.focus(".rng input")
    await p.press("ArrowLeft")
    sent = await p.sent("setSetting")
    check("each choice is saved", [s[1] for s in sent] == [["picture", "1600x900"], ["antialiasing", "4x"], ["display", "Window"], ["resolution", "1280x720"], ["sampFps", "30"],
                                                           ["drawDistance", "95"]], sent)
    await p.press("Escape")
    check("ESC goes back to the first page", await p.js("S.screen") == "sMain")
    await p.page.click("#bSet")
    await p.page.click("#tabs .tab >> nth=1")
    check("and the choices are still there", await p.js("[S.settings.display, S.settings.resolution, S.settings.sampFps]") == ["Window", "1280x720", 30])

    await p.sent()
    await controls(p, out)
    await p.page.click("#tabs .tab >> nth=3")
    check("Voice", await p.js(rows) == ["Voice Chat", "Microphone", "Microphone Volume", "Microphone Test", "Voices Volume"], await p.js(rows))
    check("Windows is asked for its microphones", ["microphones", []] in await p.sent())
    devices = "[...document.querySelectorAll('.devs button')].map(b => (b.classList.contains('on') ? '*' : '') + b.textContent)"
    saved = "Headset (Logitech G435 Gaming Headset)"
    check("before the answer: the saved one", await p.js(devices) == ["Default device", "*" + saved], await p.js(devices))
    await p.js("MCL.on('microphones', ['Webcam C270'])")
    check("it is not connected now", await p.js(devices) == ["Default device", "Webcam C270", "*" + saved + " (not connected)"], await p.js(devices))
    await p.page.click("text='Webcam C270'")
    check("another one is chosen and saved", await p.sent("setSetting") == [["setSetting", ["microphone", "Webcam C270"]]] and
          await p.js(devices) == ["Default device", "*Webcam C270"], await p.js(devices))
    await p.page.click("text='Default device'")
    await p.js("MCL.on('microphones', [])")
    check("none connected", await p.js(devices) == ["*No microphone found"] and await p.sent("setSetting") == [["setSetting", ["microphone", ""]]], await p.js(devices))
    slider = p.page.locator(".rng input >> nth=0")
    where = await slider.bounding_box()
    await p.page.mouse.move(where["x"] + where["width"] / 2, where["y"] + where["height"] / 2)
    await p.page.mouse.down()
    await p.page.mouse.move(where["x"] + where["width"] * .8, where["y"] + where["height"] / 2, steps=5)
    label = "[...document.querySelectorAll('.rng span')].map(s => s.textContent)"
    check("a slider shows its value while it moves, and is not saved yet", (await p.js(label))[0] in ("155%", "160%", "165%") and not await p.sent("setSetting"), await p.js(label))
    await p.page.mouse.up()
    sent = await p.sent("setSetting")
    check("let go: saved", len(sent) == 1 and sent[0][1][0] == "micVolume" and sent[0][1][1] + "%" == (await p.js(label))[0], sent)
    level = "[document.querySelector('.lvl button').textContent, document.querySelectorAll('.lvl i.on').length]"
    check("the test waits", await p.js(level) == ["TEST", 0], await p.js(level))
    await p.page.click(".lvl button")
    check("TEST", await p.sent("micTest") == [["micTest", ["true"]]])
    await p.js("MCL.on('micTest', {state: 'listen', level: 50})")
    check("speak: the bar moves", await p.js(level) == ["SPEAK", 12], await p.js(level))
    await p.page.screenshot(path=str(out / "launcher_voice.png"))
    await p.js("MCL.on('micTest', {state: 'play', level: 100})")
    check("then it is played back", await p.js(level) == ["PLAYING", 24], await p.js(level))
    await p.page.click(".lvl button")
    check("pressed again: it stops", await p.sent("micTest") == [["micTest", ["false"]]])
    await p.js("MCL.on('micTest', {state: 'off', level: 0})")
    check("and waits again", await p.js(level) == ["TEST", 0], await p.js(level))
    await p.js("MCL.on('micTest', {state: 'failed', level: 0})")
    check("a microphone that cannot be opened: said so", await p.js("document.getElementById('isTxt').textContent") == "Microphone did not open")
    await p.js("MCL.on('micTest', {state: 'listen', level: 10})")
    await p.page.click("#setBody .sw")
    check("Voice Chat off", ["setSetting", ["voice", "false"]] in await p.sent("setSetting"))
    check("the test goes on in the redrawn tab", await p.js(level) == ["SPEAK", 0] or await p.js(level) == ["SPEAK", 2], await p.js(level))
    await p.page.click("#tabs .tab >> nth=4")
    await p.js("MCL.on('micTest', {state: 'listen', level: 10})")
    check("another tab: the test is stopped", ["micTest", ["false"]] in await p.sent("micTest"))
    await p.page.click("#tabs .tab >> nth=5")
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
