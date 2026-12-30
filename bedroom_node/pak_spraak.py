"""Verpak de acht WAV-bestanden in de volgorde van notice_t."""
from pathlib import Path
import struct
import wave

base = Path(__file__).resolve().parent
parts = []
offsets = [9 * 4]
for i in range(8):
    path, = list((base/'spraak').glob(f'{i:02}_*.wav'))
    with wave.open(str(path), 'rb') as f:
        if f.getparams()[:3] != (1, 2, 16000) or not f.getnframes():
            raise ValueError(f'{path.name} vereist 16 kHz, mono, signed PCM16')
        part = f.readframes(f.getnframes())
        offsets.append(offsets[-1] + len(part))
        parts.append(part)
data = struct.pack('<9I', *offsets) + b''.join(parts)
(base/'spraak.bin').write_bytes(data)
print(len(data), 'bytes')
