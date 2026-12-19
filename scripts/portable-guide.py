#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = []
# ///
"""Bundle only the public examples and editor captures for offline listening."""
import base64
from pathlib import Path
import re

root = Path(__file__).resolve().parents[1]
site = root / '_site'
guide = (site / 'index.html').read_text()
mime = {'.png':'image/png', '.wav':'audio/wav', '.mid':'audio/midi', '.txt':'text/plain'}
for rel in set(re.findall(r'\./(?:Screenshots|Demos|Source/standalone)/[a-zA-Z.-]+', guide)):
    asset = site / rel
    encoded = base64.b64encode(asset.read_bytes()).decode('ascii')
    guide = guide.replace(rel, f'data:{mime[asset.suffix]};base64,{encoded}')
guide = guide.replace('download>Download this MIDI', 'download="Dueto.mid">Download this MIDI')
guide = guide.replace('>Player guide</a>', ' download="PLAY.txt">Player guide</a>')
dest = root / 'Downloads'
dest.mkdir(exist_ok=True)
(dest / 'Dueto-Listening-Guide.html').write_text(guide)
