#!/usr/bin/env python3
"""Ringkas log compile Ninja (ninja -k 0): unit gagal, ralat paling kerap.

    python3 tools/ci/ringkas_ralat.py <compile.log> <akar repo> <keluar.md> <keluar.tsv>

keluar.md: ringkasan Markdown (untuk $GITHUB_STEP_SUMMARY).
keluar.tsv: satu baris setiap unit gagal: fail source <TAB> ralat pertama.
stdout: ringkasan teks + anotasi ::error untuk 10 ralat berbeza paling kerap.
"""
import collections
import os
import re
import sys

ERROR = re.compile(r"^(.*?):(\d+):(\d+): (?:fatal )?error: (.*)$")
SOURCE = re.compile(r'\s-c\s+("[^"]+"|\S+)')
PROGRESS = re.compile(r"^\[(\d+)/(\d+)\]")


def main():
    log_path, repo, out_md, out_tsv = sys.argv[1:5]
    repo = os.path.abspath(repo)
    with open(log_path, errors="replace") as f:
        lines = f.read().splitlines()

    total = 0
    failed = []  # (source, [ (file, line, msg) ])
    current = None
    for i, line in enumerate(lines):
        m = PROGRESS.match(line)
        if m:
            total = max(total, int(m.group(2)))
            current = None
            continue
        if line.startswith("FAILED: "):
            src = None
            if i + 1 < len(lines):
                s = SOURCE.search(lines[i + 1])
                if s:
                    src = s.group(1).strip('"')
            current = (src or line[8:].strip(), [])
            failed.append(current)
            continue
        m = ERROR.match(line)
        if m and current is not None:
            current[1].append((m.group(1), int(m.group(2)), m.group(4)))

    def rel(path):
        path = os.path.abspath(path)
        return os.path.relpath(path, repo) if path.startswith(repo + os.sep) else path

    by_msg = collections.Counter()
    where = {}
    for src, errs in failed:
        seen = set()
        for file, line, msg in errs:
            if msg not in seen:
                seen.add(msg)
                by_msg[msg] += 1
                where.setdefault(msg, (rel(file), line))

    with open(out_tsv, "w") as f:
        for src, errs in failed:
            first = f"{rel(errs[0][0])}:{errs[0][1]}: {errs[0][2]}" if errs else "(tiada baris error dalam log)"
            f.write(f"{rel(src)}\t{first}\n")

    md = [f"## Compile iOS: {len(failed)} unit gagal (langkah Ninja: {total})", ""]
    if failed:
        md += ["### Ralat paling kerap (bilangan unit)", "", "| Unit | Ralat | Contoh |", "|---:|---|---|"]
        for msg, n in by_msg.most_common(40):
            file, line = where[msg]
            md.append(f"| {n} | `{msg.replace('|', '¦')}` | `{file}:{line}` |")
        md += ["", "### Semua unit gagal (ralat pertama)", ""]
        for src, errs in failed:
            first = f"`{rel(errs[0][0])}:{errs[0][1]}`: {errs[0][2]}" if errs else "(tiada baris error)"
            md.append(f"- `{rel(src)}`: {first}")
    else:
        md.append("Semua unit compile tanpa ralat.")
    with open(out_md, "w") as f:
        f.write("\n".join(md) + "\n")

    print(f"Unit gagal: {len(failed)} (langkah Ninja: {total})")
    for msg, n in by_msg.most_common(40):
        file, line = where[msg]
        print(f"  {n:4d}  {msg}  [{file}:{line}]")
    for msg, n in by_msg.most_common(10):
        file, line = where[msg]
        print(f"::error file={file},line={line}::({n} unit) {msg}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
