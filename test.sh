#!/bin/bash
set -eu
mkdir -p build
flags=(-framework CoreMedia -framework Carbon -framework EventKit -framework AVKit -framework UniformTypeIdentifiers -framework CoreAudio -framework AVFoundation -framework WebKit -framework QuartzCore -fobjc-arc -framework Cocoa -framework IOKit)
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
assert [r[0] for r in ideas]==list(range(1,101))
assert len(set(r[2] for r in ideas))==100
assert len({r[1] for r in ideas})==10
for name,pack in json.loads(Path("optional.json").read_text()).items():
    assert name not in cfg["pages"] and all(k in pack["actions"] for k in pack["keys"])
assert not any(k["kind"]=="app" and not k["value"].startswith("/System/") and k["value"]!="/Applications/Safari.app" for k in actions.values())
print(len(cfg['looks']),'designs,',len(cfg['pages']),'pages,',len(ideas),'catalog rows validated')
PY
clang -fobjc-arc -framework Cocoa InstallerTests.m -o build/installer-test
build/installer-test
clang -fobjc-arc -framework Cocoa -framework WebKit StudioTests.m -o build/studio-test
build/studio-test
