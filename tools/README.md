# tools

Skrip build, semak data, salin upstream.

- `ci/`: skrip GitHub Actions (semak token GL, ringkasan ralat compile/link).
- `compile_check/`: uji compile unit GTA di Linux.
- `demo/demo_launcher.py`: demo gambar (+ video) launcher HTML pada saiz skrin iPhone 13 Pro landskap, untuk ditunjuk
  kepada user sebelum tulis kod UI (Playwright + Chrome). Contoh:
  `python3 -I tools/demo/demo_launcher.py <salinan folder assets/launcher> /tmp/demo --video`
