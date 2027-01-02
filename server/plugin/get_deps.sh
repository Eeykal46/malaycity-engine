#!/usr/bin/env bash
# Bash, server/plugin/get_deps.sh: source luar untuk membina plugin, dikunci pada satu commit setiap satu. Tak masuk repo.
#   SDK open.mp (MPL-2.0), open.mp-network (pembaca mesej), header AMX dari pawn open.mp
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p deps && cd deps

get() {  # folder url commit
    if [ "$(git -C "$1" rev-parse HEAD 2>/dev/null)" = "$3" ]; then return; fi
    rm -rf "$1"
    git init -q "$1"
    git -C "$1" fetch -q --depth 1 "$2" "$3"
    git -C "$1" checkout -q FETCH_HEAD
}

get sdk https://github.com/openmultiplayer/open.mp-sdk.git 08cc69a32d96c0eb8fe063d26c78259e54ca853f
get network https://github.com/openmultiplayer/open.mp-network.git dc3eac9d5dc30f96edcf4e7e64f33d8c241d49ff
get pawn https://github.com/openmultiplayer/compiler.git 5904ab8eac2a24706f303422cf1c307b319f76f0
git -C sdk submodule update -q --init --depth 1
echo "server plugin: dependencies ready"
