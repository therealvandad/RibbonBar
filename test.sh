#!/bin/bash
set -eu
mkdir -p build
flags=(-framework CoreAudio -framework AVFoundation -framework WebKit -framework QuartzCore -fobjc-arc -framework Cocoa -framework IOKit)
clang "${flags[@]}" test.m -o build/test
build/test
python3 - <<'PY'
import json
from pathlib import Path
cfg=json.loads(Path('default.json').read_text())
actions=cfg['actions']
for page,keys in cfg['pages'].items():
    assert all(k in actions for k in keys),page
for i,look in enumerate(cfg['looks'],1):
    assert all(k in actions for k in look['keys']),look
    assert Path(f'gallery/{i:02}.png').read_bytes().startswith(b'\x89PNG')
ideas=json.loads(Path('catalog.json').read_text())
assert [r[0] for r in ideas]==list(range(1,1101))
print(len(cfg['looks']),'designs,',len(cfg['pages']),'pages,',len(ideas),'catalog rows validated')
PY
