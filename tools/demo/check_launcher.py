# Python 3, tools/demo/check_launcher.py, Linux/macOS/CI (Playwright + Chrome).
# Semak tab SA-MP launcher (S20): index.html launcher SEBENAR + platform/shared/launcher/samp_settings.js dengan jambatan
# window.MCNative palsu (bentuk sama dengan MCBridge.swift), skrin iPhone 13 Pro landskap 844x390.
#
#   python3 -I tools/demo/check_launcher.py <folder hasil>      keluar 1 kalau ada yang gagal
import asyncio
import json
import os
import pathlib
import shutil
import sys

from playwright.async_api import async_playwright

ROOT = pathlib.Path(__file__).resolve().parents[2]
PAGE = (ROOT / "platform/ios/launcher/assets/launcher/index.html").as_uri()
SCRIPT = (ROOT / "platform/shared/launcher/samp_settings.js").read_text(encoding="utf-8")
SETTINGS = {"dataDir": "Files > On My iPhone > MALAYCITY", "version": "0.1.0 (14)", "deviceId": "3fa9c01b27de", "devMode": False,
            "devAllowed": False, "samp": True, "sampAllowed": True, "sampAddress": "", "sampFps": 60, "screenHz": 120}
# macam MCBridge.userScript(): getSettings segerak dari cache, setSetting ubah cache dan hantar ke native
NATIVE = """(() => {
  const cache = %s, calls = window.__calls = [];
  const api = {getSettings: () => JSON.stringify(cache),
    setSetting: (k, v) => { k = String(k); v = String(v); cache[k] = v === 'true' || v === 'false' ? v === 'true' : isNaN(+v) ? v : +v; calls.push(['setSetting', k, v]); }};
  for (const f of ['ready', 'check', 'download', 'verifyAll', 'query', 'setNick', 'play', 'openUrl', 'exitApp', 'copyText'])
    api[f] = (...a) => calls.push([f, ...a]);
  window.MCNative = api;
  document.addEventListener('DOMContentLoaded', () => { const s = document.createElement('style');
    s.textContent = ':root{--pad:47px!important;--padr:47px!important}'; document.head.appendChild(s); });
})()"""
# tapis tab yang belum berfungsi di iOS (LauncherViewController.swift MCSettingsIOS), sebelum skrip kongsi
IOS_FILTER = """(() => { const hidden = ['firstPerson', 'voice', 'music'];
  TABS = TABS.map(t => Object.assign({}, t, {opts: t.opts.filter(o => !(o.k && hidden.includes(o.k)))})).filter(t => t.opts.length); })()"""
ROWS = """() => ({tabs: [...document.querySelectorAll('#tabs .tab')].map(t => t.textContent + (t.classList.contains('on') ? '*' : '')),
  rows: [...document.querySelectorAll('#setBody .opt')].map(r => r.querySelector('.n').textContent),
  notes: [...document.querySelectorAll('#setBody .opt')].map(r => (r.querySelector('.d') || {}).textContent || ''),
  fps: [...document.querySelectorAll('#setBody .seg .btn')].map(b => b.textContent + (b.classList.contains('hot') ? '*' : '')),
  address: (document.querySelector('.sampaddr input') || {}).value, bad: !!document.querySelector('.sampaddr.bad'),
  island: document.getElementById('isTxt').textContent})"""
failed = 0


def check(name, good, detail=""):
    global failed
    failed += not good
    print(f"{'PASS' if good else 'FAIL'} {name}{'' if good else ' ' + str(detail)}")


async def launcher(browser, errors, size=(844, 390), **settings):
    page = await browser.new_page(viewport={"width": size[0], "height": size[1]}, device_scale_factor=2)
    page.on("pageerror", lambda e: errors.append(str(e)))
    page.on("console", lambda m: errors.append(m.text) if "samp_settings.js" in m.text else None)
    data = {k: v for k, v in {**SETTINGS, **settings}.items() if v is not None}
    await page.add_init_script(NATIVE % json.dumps(data))
    await page.goto(PAGE + "#main")
    await page.evaluate(IOS_FILTER)
    await page.add_script_tag(content=SCRIPT)
    await page.evaluate("MCL.on('state', {version: '0.1.0', abi: 'arm64', nick: 'Ali_Bakar', settings: JSON.parse(MCNative.getSettings())})")
    await page.evaluate("document.fonts.ready")
    await page.evaluate("openSettings()")
    await page.wait_for_timeout(500)
    return page


async def type_address(page, text):
    await page.evaluate("window.__calls.length = 0")
    box = page.locator(".sampaddr input")
    await box.click()
    await box.fill(text)
    await box.press("Enter")
    await page.wait_for_timeout(60)
    return (await page.evaluate("window.__calls.filter(c => c[0] === 'setSetting' || c[0] === 'query')"), await page.evaluate(ROWS))


async def main(out):
    os.makedirs(out, exist_ok=True)
    path, errors = shutil.which("google-chrome") or shutil.which("chromium"), []
    async with async_playwright() as p:
        browser = await (p.chromium.launch(executable_path=path, headless=True) if path else p.chromium.launch(headless=True))
        page = await launcher(browser, errors)
        got = await page.evaluate(ROWS)
        check("SA-MP is the first tab and opens first", got["tabs"] == ["SA-MP*", "Launcher", "Game Files"], got["tabs"])
        check("three rows, as in the picture the user chose", got["rows"] == ["Server Address", "SA-MP Client", "FPS Limit"], got["rows"])
        check("texts under the rows", got["notes"] == ["Public server, IP:port. Empty = test server on this WiFi.",
              "OFF = original GTA without SA-MP.", "90 and 120 only on 120 Hz phones."], got["notes"])
        check("120 Hz screen: 30 60 90 120", got["fps"] == ["30", "60*", "90", "120"], got["fps"])
        calls, got = await type_address(page, " samp://203.0.113.10 ")
        check("address: cleaned, default port, saved, player count asked again",
              calls == [["setSetting", "sampAddress", "203.0.113.10:7777"], ["query"]] and got["address"] == "203.0.113.10:7777" and
              got["island"] == "Server saved", (calls, got))
        await page.wait_for_timeout(900)
        await page.screenshot(path=os.path.join(out, "launcher_samp.png"))
        calls, got = await type_address(page, "play.example.com:7788")
        check("address with a name and a port", calls[0] == ["setSetting", "sampAddress", "play.example.com:7788"], calls)
        for text in ("203.0.113.10:0", "203.0.113.10:99999", "203.0.113.10:77:77", "my server; rm", "http://a.b/c", "<b>"):
            calls, got = await type_address(page, text)
            check(f"not an address: {text}", calls == [] and got["bad"] and got["island"] == "Server address must be IP:port", (calls, got))
        await page.screenshot(path=os.path.join(out, "launcher_bad.png"))
        # tukar tab atau BACK tanpa tekan Done: alamat yang sah tetap disimpan
        await page.evaluate("window.__calls.length = 0")
        await page.locator(".sampaddr input").fill("198.51.100.7:7777")
        await page.evaluate("renderTab('l')")
        check("leaving the tab while typing keeps the address",
              ["setSetting", "sampAddress", "198.51.100.7:7777"] in await page.evaluate("window.__calls"), await page.evaluate("window.__calls"))
        await page.evaluate("renderTab('s')")
        await page.locator(".sampaddr input").fill("198.51.100.8")
        await page.evaluate("goMain()")
        check("so does leaving the settings", ["setSetting", "sampAddress", "198.51.100.8:7777"] in await page.evaluate("window.__calls"))
        await page.evaluate("openSettings()")
        got = await page.evaluate(ROWS)
        check("the address is there the next time", got["address"] == "198.51.100.8:7777", got)
        calls, got = await type_address(page, "")
        check("empty: back to the test server on the WiFi",
              calls == [["setSetting", "sampAddress", ""], ["query"]] and got["island"] == "Test server on this WiFi", (calls, got))
        await page.evaluate("openSettings()")
        check("an empty address stays empty", (await page.evaluate(ROWS))["address"] == "")
        await page.evaluate("window.__calls.length = 0")
        await page.locator("#setBody .seg .btn", has_text="120").click()
        await page.locator("#setBody .sw").click()
        got = await page.evaluate(ROWS)
        check("FPS and the SA-MP switch are saved", await page.evaluate("window.__calls") ==
              [["setSetting", "sampFps", "120"], ["setSetting", "samp", "false"]] and got["fps"][-1] == "120*", got)
        await page.close()

        page = await launcher(browser, errors, screenHz=60, sampFps=60)
        got = await page.evaluate(ROWS)
        check("60 Hz screen: 30 60", got["fps"] == ["30", "60*"], got["fps"])
        await page.close()
        page = await launcher(browser, errors, screenHz=120, sampFps=48)
        got = await page.evaluate(ROWS)
        check("another value from sa-mp.cfg is shown too", got["fps"] == ["30", "48*", "60", "90", "120"], got["fps"])
        box = await page.evaluate("""() => { const b = document.getElementById('setBody').getBoundingClientRect();
            return [...document.querySelectorAll('#setBody .opt')].every(r => { const q = r.getBoundingClientRect();
              return q.right <= b.right && q.bottom <= b.bottom && r.scrollWidth <= r.clientWidth + 1; }); }""")
        check("everything fits on the screen", box)
        await page.close()
        page = await launcher(browser, errors, size=(667, 375), screenHz=60)
        fits = await page.evaluate("[...document.querySelectorAll('#setBody .opt')].every(r => r.scrollWidth <= r.clientWidth + 1)")
        await page.screenshot(path=os.path.join(out, "launcher_small.png"))
        check("small phone (667 x 375): it fits too", fits)
        await page.close()
        page = await launcher(browser, errors, sampAllowed=None)
        got = await page.evaluate(ROWS)
        check("an app without SA-MP has no such tab", got["tabs"] == ["Launcher*", "Game Files"] or got["tabs"] == ["Launcher", "Game Files"], got)
        await page.close()
        await browser.close()
    check("no script errors", not errors, errors)
    print(f"{failed} checks failed")
    return 1 if failed else 0


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("usage: check_launcher.py <output folder>")
    sys.exit(asyncio.run(main(sys.argv[1])))
