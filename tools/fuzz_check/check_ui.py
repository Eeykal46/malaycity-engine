# Python 3, tools/fuzz_check/check_ui.py, Linux/macOS (Playwright + Chrome).
# mcui SEBENAR (mc/ui/mcui/index.html) terima setiap mesej yang teras hantar masa ujian fuzz:
#   MC_FUZZ_UI=/tmp/ui.txt <fuzz_check> <corpus>/*
#   python3 -I tools/fuzz_check/check_ui.py /tmp/ui.txt
# Gagal kalau ada ralat JavaScript, atau teks dari server jadi HTML (server nakal jalankan skrip dalam WebView). Setiap
# jenis mesej juga diulang dengan teks HTML dalam setiap medan teksnya, satu demi satu.
import asyncio
import json
import pathlib
import shutil
import sys
import tempfile

from playwright.async_api import async_playwright

REPO = pathlib.Path(__file__).resolve().parents[2]

STUB = """<script>
window.SENT=[];window.HACKED=0;window.P=function(){window.HACKED++};window.ERRORS=[];
window.mcNative={send:function(e,j){SENT.push([e,j])},setModal:function(){},setHot:function(){}};
window.addEventListener('error',function(e){ERRORS.push(String(e.message)+' line '+e.lineno)});
window.addEventListener('unhandledrejection',function(e){ERRORS.push('promise: '+String(e.reason))});
</script>
"""

RUN = """async(list)=>{
  let bad=[];
  for(const m of list){
    const before=ERRORS.length;
    try{MC.recv(m[0],m[1])}catch(e){bad.push([m,String(e&&e.stack||e)])}
    if(ERRORS.length>before)bad.push([m,ERRORS[ERRORS.length-1]]);
  }
  await new Promise(r=>setTimeout(r,30));
  // elemen yang hanya boleh datang dari teks server
  const img=[...document.querySelectorAll('img')].filter(i=>i.getAttribute('src')==='x').length;
  return {bad:bad.slice(0,20),count:bad.length,hacked:HACKED,img:img,errors:ERRORS.slice(-5)};
}"""


HOSTILE = "<img src=x onerror=P()>'\"&<b>x</b><script>P()</script>\n{FF0000}\t</div>"


def text_leaves(value, path=()):
    if isinstance(value, str):
        yield path
    elif isinstance(value, dict):
        for k, v in value.items():
            yield from text_leaves(v, path + (k,))
    elif isinstance(value, list):
        for i, v in enumerate(value):
            yield from text_leaves(v, path + (i,))


def replaced(value, path, new):
    if not path:
        return new
    copy = dict(value) if isinstance(value, dict) else list(value)
    copy[path[0]] = replaced(value[path[0]], path[1:], new)
    return copy


def hostile_messages(messages):
    samples = {}
    for ev, data in messages:
        shape = json.dumps([ev, sorted(data) if isinstance(data, dict) else type(data).__name__,
                            data.get("st") if isinstance(data, dict) else None], default=str)
        samples.setdefault(shape, []).append([ev, data])
    for group in samples.values():
        for ev, data in group[:6]:
            for path in list(text_leaves(data))[:40]:
                yield [ev, replaced(data, path, HOSTILE)]


async def main(path):
    messages = [json.loads(line) for line in pathlib.Path(path).read_text(encoding="utf-8").splitlines() if line]
    messages += list(hostile_messages(messages))
    work = pathlib.Path(tempfile.mkdtemp(prefix="check_ui_"))
    shutil.copytree(REPO / "mc/ui/mcui", work / "mcui")
    shutil.copytree(REPO / "platform/ios/launcher/assets/launcher/media/fonts", work / "launcher/media/fonts")
    page_file = work / "mcui/fuzz.html"
    html = (work / "mcui/index.html").read_text(encoding="utf-8")
    page_file.write_text(html.replace("<head>", "<head>" + STUB, 1), encoding="utf-8")
    chrome = shutil.which("google-chrome") or shutil.which("chromium")
    failed = 0
    async with async_playwright() as p:
        browser = await (p.chromium.launch(executable_path=chrome, headless=True) if chrome else
                         p.chromium.launch(headless=True))
        page = await browser.new_page(viewport={"width": 844, "height": 390})
        await page.goto(page_file.as_uri())
        await page.wait_for_timeout(300)
        # ujian ni sendiri mesti nampak suntikan: masukkan satu, kemudian buang
        seen = await page.evaluate("""async()=>{const d=document.createElement('div');document.body.appendChild(d);
            d.innerHTML='<img src=x onerror=P()>';await new Promise(r=>setTimeout(r,200));
            const n=HACKED;d.remove();HACKED=0;return n}""")
        if seen != 1:
            print("FAIL the test page does not notice injected HTML")
            failed += 1
        await page.evaluate("MC.recv('conn',1)")
        for i in range(0, len(messages), 500):
            r = await page.evaluate(RUN, messages[i:i + 500])
            for message, error in r["bad"][:5]:
                print("FAIL", json.dumps(message)[:300], "->", error[:300])
            failed += r["count"]
            if r["hacked"] or r["img"]:
                print("FAIL server text became HTML: script ran %d times, %d <img> (messages %d-%d)" %
                      (r["hacked"], r["img"], i, i + 499))
                failed += 1
        await browser.close()
    shutil.rmtree(work, ignore_errors=True)
    print("mcui: %d messages, %d problems" % (len(messages), failed))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(asyncio.run(main(sys.argv[1])))
