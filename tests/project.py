"""Check the distributed project, including a ZIP checkout without Git."""
import hashlib
import re
import struct
import wave
import xml.etree.ElementTree as ET
import zipfile
from pathlib import Path
from urllib.parse import unquote, urlsplit

root = Path(__file__).resolve().parents[1]
guides = [root/'README.md', *root.glob('docs/*.md'), root/'gateway/README.md',
          root/'sensor/README.md', *root.glob('tests/*/README.md')]
count = 0
for doc in guides:
    source = doc.read_text(encoding='utf-8')
    for href in re.findall(r'\]\(([^)]+)\)|(?:src|href)="([^"]+)"', source):
        url = urlsplit(href[0] or href[1])
        if url.scheme:
            continue
        target = doc.parent if url.path else doc
        for part in Path(unquote(url.path)).parts:
            if part == '..':
                target = target.parent
            else:
                assert part in {p.name for p in target.iterdir()}, (doc, href)
                target = target/part
        assert target.exists() and root in target.resolve().parents, (doc, href)
        if url.fragment and target.suffix == '.md':
            headings = re.findall(r'^#+ (.+)$', target.read_text(encoding='utf-8'), re.M)
            anchors = {re.sub(r'[^\w -]', '', h.lower()).replace(' ', '-') for h in headings}
            assert url.fragment in anchors, (doc, href)
        count += 1
print(f'{count} local references in {len(guides)} documents OK')

for svg in [*root.glob('docs/*.svg'), *root.glob('*/schema.svg'), *root.glob('tests/*/*.svg')]:
    assert ET.parse(svg).getroot().tag.endswith('}svg'), svg
for model in [*root.glob('docs/*.3mf'), *root.glob('*/print/*.3mf')]:
    with zipfile.ZipFile(model) as archive:
        assert archive.testzip() is None, model
        assert '3D/3dmodel.model' in archive.namelist(), model
        for name in archive.namelist():
            if name.endswith(('.xml', '.model', '.rels')):
                ET.fromstring(archive.read(name))
print('SVG and 3MF files OK')

checks = {}
for row in (root/'docs/firmware.sha256').read_text().splitlines():
    digest, filename = row.split()
    assert hashlib.sha256((root/filename).read_bytes()).hexdigest() == digest, filename
    checks[filename] = digest
for device in ('sensor', 'gateway'):
    args = f'{device}/firmware/flash_args'
    assert args in checks
    for row in (root/args).read_text().splitlines()[1:]:
        assert f'{device}/firmware/{row.split()[1]}' in checks
assert len(checks) == 8

gateway = root/'gateway'
app = (gateway/'firmware/gateway.bin').read_bytes()
assert len(app) <= 3*1024*1024 and (gateway/'main/index.html').read_bytes() in app
bundle = (gateway/'spraak.bin').read_bytes()
assert bundle in app
offsets = struct.unpack_from('<9I', bundle)
assert offsets[0] == 36 and offsets[-1] == len(bundle)
for n in range(8):
    clip, = (gateway/'spraak').glob(f'{n:02}_*.wav')
    with wave.open(str(clip)) as sound:
        assert sound.getparams()[:3] == (1, 2, 16000)
        assert sound.readframes(sound.getnframes()) == bundle[offsets[n]:offsets[n+1]], clip
print('Both firmware sets, embedded dashboard and eight voice clips OK')
