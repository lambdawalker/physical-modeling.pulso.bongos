#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../Source"
mkdir -p build
# Only the shared geometry is required for the panel tests.
sed -n '/^namespace dueto/,/^\/\/ One offscreen/{ /^\/\/ One offscreen/!p; }' Scene.hpp >build/mesh.inc
echo '}' >>build/mesh.inc
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
for name in audio panel; do
  "${CXX:-g++}" -std=c++20 -O2 -I. -Ibuild "tests/$name.cpp" -o "build/$name-test"
  HOME="$work" "build/$name-test"
done
"${CXX:-g++}" -std=c++20 -O3 -I. tools/render.cpp -o build/render
if [[ $(uname -sm) == 'Linux x86_64' && -d ../bin/Dueto.vst3 && -d ../bin/DuetoMulti.vst3 ]]; then
  "${CXX:-g++}" -std=c++20 -IDPF/distrho/src tests/buses.cpp -ldl -o build/buses-test
  build/buses-test ../bin/Dueto.vst3/Contents/x86_64-linux/Dueto.so 1
  build/buses-test ../bin/DuetoMulti.vst3/Contents/x86_64-linux/DuetoMulti.so 4
fi
