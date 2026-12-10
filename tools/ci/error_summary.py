#!/usr/bin/env python3
"""Ringkas log compile Ninja (ninja -k 0): unit gagal, ralat paling kerap, simbol link tak jumpa / berganda.

    python3 tools/ci/error_summary.py <compile.log> <akar repo> <keluar.md> <keluar.tsv>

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
UNDEF_SYMBOL = re.compile(r'^\s+"(.+)", referenced from:\s*$')
REFERRER = re.compile(r"^\s{4,}(.+?) in (\S+)\s*$")
DUPLICATE = re.compile(r"^(?:ld: )?duplicate symbol '?(.+?)'? in:\s*$")


def link_problems(lines):
    """{simbol: perujuk pertama} untuk "Undefined symbols", dan senarai simbol berganda"""
    undefined, duplicates = {}, []
    symbol = None
    in_block = False
    for line in lines:
        if line.startswith("Undefined symbols for architecture"):
            in_block = True
            symbol = None
            continue
        m = DUPLICATE.match(line)
        if m:
            duplicates.append(m.group(1))
            continue
        if not in_block:
            continue
        m = UNDEF_SYMBOL.match(line)
        if m:
            symbol = m.group(1)
            undefined.setdefault(symbol, "")
            continue
        m = REFERRER.match(line)
        if m and symbol is not None:
            if not undefined[symbol]:
                undefined[symbol] = f"{m.group(1)} ({os.path.basename(m.group(2))})"
            continue
        if line.startswith("ld:") or not line.startswith(" "):
            in_block = False
    return undefined, duplicates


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

    undefined, duplicates = link_problems(lines)

    with open(out_tsv, "w") as f:
        for src, errs in failed:
            first = f"{rel(errs[0][0])}:{errs[0][1]}: {errs[0][2]}" if errs else "(no error line in the log)"
            f.write(f"{rel(src)}\t{first}\n")

    md = [f"## iOS compile: {len(failed)} units failed (Ninja steps: {total})", ""]
    if failed:
        md += ["### Most frequent errors (unit count)", "", "| Units | Error | Example |", "|---:|---|---|"]
        for msg, n in by_msg.most_common(40):
            file, line = where[msg]
            md.append(f"| {n} | `{msg.replace('|', '¦')}` | `{file}:{line}` |")
        md += ["", "### All failed units (first error)", ""]
        for src, errs in failed:
            first = f"`{rel(errs[0][0])}:{errs[0][1]}`: {errs[0][2]}" if errs else "(no error line)"
            md.append(f"- `{rel(src)}`: {first}")
    else:
        md.append("All units compiled without errors.")
    if undefined:
        md += ["", f"### Undefined symbols at link time ({len(undefined)})", "", "| Symbol | Referenced by |", "|---|---|"]
        for symbol, referrer in sorted(undefined.items()):
            md.append(f"| `{symbol}` | `{referrer}` |")
    if duplicates:
        md += ["", f"### Duplicate symbols ({len(duplicates)})", ""]
        md += [f"- `{d}`" for d in sorted(set(duplicates))]
    with open(out_md, "w") as f:
        f.write("\n".join(md) + "\n")

    print(f"Failed units: {len(failed)} (Ninja steps: {total})")
    if undefined:
        print(f"Undefined symbols: {len(undefined)}")
        for symbol, referrer in sorted(undefined.items()):
            print(f"  UNDEF {symbol}  <-  {referrer}")
    for d in sorted(set(duplicates)):
        print(f"  DUP {d}")
    for msg, n in by_msg.most_common(40):
        file, line = where[msg]
        print(f"  {n:4d}  {msg}  [{file}:{line}]")
    for msg, n in by_msg.most_common(10):
        file, line = where[msg]
        print(f"::error file={file},line={line}::({n} unit) {msg}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
