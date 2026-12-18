#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p _site/{Screenshots,Demos,Source/standalone}
cp Screenshots/{Viewport,Steps,Profiles}.png _site/Screenshots/
cp Demos/{Dueto.wav,Dueto.mid,Strokes.wav,Pairs.wav} _site/Demos/
cp Source/standalone/PLAY.txt _site/Source/standalone/
sed -E 's@\.\./(Demos|Screenshots|Source)/@./\1/@g' docs/index.html >_site/index.html
python3 scripts/portable-guide.py
