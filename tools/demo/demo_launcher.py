# Python 3, tools/demo/demo_launcher.py, Linux/macOS (Playwright + Chrome).
# Demo gambar launcher HTML (CLAUDE.md: "tunjuk demo gambar dulu, user pilih, baru tulis kod"): buka index.html dalam
# mod demo dia sendiri (tanpa window.MCNative, hash #dl #main #news #set) pada saiz skrin iPhone 13 Pro landskap
# (844x390 CSS px, @2x), kawasan selamat takuk disimulasi (--pad/--padr 47px), nilai versi/folder ikut jambatan iOS.
#
#   python3 -I tools/demo/demo_launcher.py <folder launcher (ada index.html)> <folder hasil> [--video]
#
# Hasil: 1_splash.png 2_muat_turun.png 3_utama.png 4_berita.png 5_tetapan.png, dan dengan --video: demo.webm (aliran
# splash -> muat turun -> utama, ~20 s; tukar ke mp4: ffmpeg -i demo.webm -c:v libx264 -preset veryfast -crf 20 ...).
# Fail HTML launcher bukan dalam repo ni (MALAYCITY_FULL, baca sahaja): beri laluan salinan tempatan.
import asyncio
import functools
import http.server
import os
import shutil
import sys
import threading

from playwright.async_api import async_playwright

UA = ("Mozilla/5.0 (iPhone; CPU iPhone OS 18_0 like Mac OS X) AppleWebKit/605.1.15 "
      "(KHTML, like Gecko) Mobile/15E148")
INSET = """document.addEventListener('DOMContentLoaded', function(){
  var s = document.createElement('style');
  s.textContent = ':root{--pad:47px!important;--padr:47px!important}';
  document.head.appendChild(s);
});"""
IOS_STATE = """window.MCL && MCL.on('state', {version:'0.1.0', abi:'arm64', nick:'Ali_Bakar',
  settings:{firstPerson:true, voice:true, dataDir:'Files > On My iPhone > MALAYCITY',
            version:'0.1.0 (14)', deviceId:'3fa9c01b27de', devAllowed:true, devMode:false}})"""
SCREENS = [("1_splash", "", 3.7), ("2_download", "#dl", 12.5), ("3_main", "#main", 9.0),
         ("4_news", "#news", 10.0), ("5_settings", "#set", 10.0)]


def chrome():
    for name in ("google-chrome", "google-chrome-stable", "chromium", "chromium-browser"):
        path = shutil.which(name)
        if path:
            return path
    mac = "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome"
    return mac if os.path.exists(mac) else None


def server(folder):
    class Silent(http.server.SimpleHTTPRequestHandler):
        def log_message(self, *args):
            pass
    srv = http.server.ThreadingHTTPServer(("127.0.0.1", 0), functools.partial(Silent, directory=folder))
    threading.Thread(target=srv.serve_forever, daemon=True).start()
    return srv, "http://127.0.0.1:%d/index.html" % srv.server_address[1]


async def context(browser, **kwargs):
    ctx = await browser.new_context(viewport={"width": 844, "height": 390}, device_scale_factor=2,
                                    is_mobile=True, has_touch=True, user_agent=UA, **kwargs)
    await ctx.add_init_script(INSET)
    return ctx


async def main(folder, out_dir, video):
    os.makedirs(out_dir, exist_ok=True)
    srv, url = server(folder)
    async with async_playwright() as p:
        browser = await p.chromium.launch(executable_path=chrome(), headless=True)
        for name, hash_, wait_s in SCREENS:
            ctx = await context(browser)
            page = await ctx.new_page()
            await page.goto(url + hash_, wait_until="load")
            await page.evaluate(IOS_STATE)
            await page.wait_for_timeout(int(wait_s * 1000))
            await page.screenshot(path=os.path.join(out_dir, name + ".png"))
            await ctx.close()
            print(name)
        if video:
            # saiz video = saiz viewport CSS: lebih besar, Playwright letak frame di penjuru kiri atas + latar kelabu
            ctx = await context(browser, record_video_dir=out_dir, record_video_size={"width": 844, "height": 390})
            page = await ctx.new_page()
            await page.goto(url, wait_until="load")
            await page.evaluate(IOS_STATE)
            await page.wait_for_timeout(19000)
            recording = page.video
            await ctx.close()
            os.replace(await recording.path(), os.path.join(out_dir, "demo.webm"))
            print("demo.webm")
        await browser.close()
    srv.shutdown()


if __name__ == "__main__":
    if len(sys.argv) < 3 or not os.path.isfile(os.path.join(sys.argv[1], "index.html")):
        sys.exit("usage: demo_launcher.py <launcher folder (with index.html)> <output folder> [--video]")
    asyncio.run(main(os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2]), "--video" in sys.argv[3:]))
