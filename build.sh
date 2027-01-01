#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$(readlink -f "$0")")"
export PATH="$HOME/.blood/bin:$PATH"
export BLOOD_CC="$HOME/.local/wgpu-native/bin/wgpu-clang"
for tool in blood clang; do
    command -v "$tool" >/dev/null || { echo "Missing build tool: $tool (see README.md)" >&2; exit 1; }
done
for file in include/webgpu/webgpu.h include/webgpu/wgpu.h lib/libwgpu_native.so; do
    [[ -r "$HOME/.local/wgpu-native/$file" ]] || {
        echo "Missing $file. Extract wgpu-native v29 into ~/.local/wgpu-native first." >&2
        exit 1
    }
done
if [[ ! -e "$BLOOD_CC" ]]; then
    install -Dm755 scripts/wgpu-clang "$BLOOD_CC"
fi
[[ -x "$BLOOD_CC" ]] || { echo "Compiler wrapper is not executable: $BLOOD_CC" >&2; exit 1; }
blood check
blood test
blood build hemocore_universal.main -o ./hemocore-universal
echo "Built $(pwd)/hemocore-universal"
