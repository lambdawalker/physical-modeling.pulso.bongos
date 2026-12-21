#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../Source"
v=$(cat ../VERSION)
mkdir -p build
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
for name in audio panel; do
  "${CXX:-g++}" -std=c++20 -O2 -I. -Ibuild "tests/$name.cpp" -o "build/$name-test"
  HOME="$work" "build/$name-test"
done
"${CXX:-g++}" -std=c++20 -O3 -I. tools/render.cpp -o build/render
if [[ $(uname -sm) == 'Linux x86_64' && -d ../bin/Dueto-$v.vst3 && -d ../bin/DuetoMulti-$v.vst3 ]]; then
  "${CXX:-g++}" -std=c++20 -IDPF/distrho/src tests/buses.cpp -ldl -o build/buses-test
  build/buses-test ../bin/Dueto-$v.vst3/Contents/x86_64-linux/Dueto-$v.so 1
  build/buses-test ../bin/DuetoMulti-$v.vst3/Contents/x86_64-linux/DuetoMulti-$v.so 7
fi
