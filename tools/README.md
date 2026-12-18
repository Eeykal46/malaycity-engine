# tools

Skrip build, semak data, salin upstream.

- `ci/`: skrip GitHub Actions (semak token GL, ringkasan ralat compile/link).
- `compile_check/`: uji compile unit GTA di Linux.
- `demo/demo_launcher.py`: demo gambar (+ video) launcher HTML pada saiz skrin iPhone 13 Pro landskap, untuk ditunjuk
  kepada user sebelum tulis kod UI (Playwright + Chrome). Contoh:
  `python3 -I tools/demo/demo_launcher.py <salinan folder assets/launcher> /tmp/demo --video`
- `demo/demo_chat.html` + `demo_chat.py`: demo log chat S4 gaya A/B/C (`?v=A|B|C`, `&k=1` menaip, `&chat=0` tanpa
  log, `&tags=0` tanpa nametag/gelembung). `demo/check_chat.py`: mcui sebenar (mesej `cmsg`) atas demo `&chat=0`,
  banding kawasan log chat dengan demo A.
- `nametag_check/`: kod teras nametag + gelembung chat (`nametags.cpp`) dilukis atas latar demo, banding dengan demo
  Chrome: `check.py` (nametag B, `demo_nametag.html`), `check_bubble.py` (gelembung + nametag, `demo_chat.html`).
- `net_test/`: client SA-MP tanpa GTA untuk CI (`samp_test`, game palsu `fake_game.cpp`).
- `material_text_check/`: teks bahan objek S12e (`mc/samp/core/material_text.cpp`) dilukis tanpa GTA ke fail RGBA,
  `sheet.py` jadikan PNG atas papan dam (piksel telus nampak) untuk disemak dengan mata.
