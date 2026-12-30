"""Teken de peilproef opnieuw met één ijking voor de hele meetreeks."""
import csv
from pathlib import Path

here = Path(__file__).resolve().parent
with (here.parent / 'tests/ijking_cm/herijking.csv').open() as f:
    data = {int(r['seq']): r for r in csv.DictReader(f)}

first, last = 7340, 8335
ink, soft, water = '#11324b', '#496780', '#0378b8'
red, green, orange = '#bf3940', '#00836d', '#db731d'
svg = ['''<svg xmlns="http://www.w3.org/2000/svg" width="1240" height="452" viewBox="0 0 1240 452" role="img" aria-labelledby="title desc">
<title id="title">Waterpeil tijdens de proef op 20 cm</title>
<desc id="desc">De droge sonde gaat na ongeveer anderhalve minuut in het water. Het peil blijft twee minuten rond 20 cm. Na het uitnemen zijn er tijdelijk metingen onder de stroomgrens.</desc>
<rect width="1240" height="452" rx="18" fill="#f3f8fc"/>
<g font-family="Arial, Helvetica, sans-serif">''']


def label(x, y, msg, size=17, color=soft, anchor='start', weight=400):
    svg.append(f'<text x="{x}" y="{y}" text-anchor="{anchor}" font-size="{size}" fill="{color}" font-weight="{weight}">{msg}</text>')


def x(seq):
    return round(84 + 972 * (seq - first) / (last - first), 1)


def y(cm):
    return round(348 - cm * 9.6, 1)


label(35, 44, 'Waterpeil tijdens de proef op 20 cm', 29, ink, weight=700)
label(1204, 43, 'ESP32-C3    /    2 metingen per seconde', 17, soft, 'end')
svg.append('<rect x="84" y="108" width="972" height="240" fill="white"/>')
for seq, caption in [(7428, 'Droog'), (7645, 'Op 20 cm'), (8019, 'Na het uitnemen')]:
    label(x(seq), 89, caption, 18, ink, 'middle', 700)
for n in range(0, 26, 5):
    color = {10: green, 15: red}.get(n, '#d2e0eb')
    dash = 'stroke-dasharray="8 6"' if n in [10, 15] else ''
    svg.append(f'<path d="M84 {y(n)}h972" stroke="{color}" stroke-width="1.6" {dash}/>')
    label(67, y(n)+6, str(n), 17, soft, 'end')
label(67, 87, 'cm', 17, soft, 'end')
for h, color, msg in [(15, red, 'Aan bij 15 cm'), (10, green, 'Uit bij 10 cm')]:
    label(1073, y(h)+6, msg, 18, color, weight=700)
for minute in range(9):
    pos = x(first+minute*120)
    svg.append(f'<path d="M{pos} 108v240" stroke="#bed1df" opacity=".55"/>')
    label(pos, 391, f'{minute}:00', 16, soft, 'middle')
label(1073, 391, 'minuten', 16)
curve, low, draw = [], [], 'M'
for seq in range(first, last+1):
    r = data.get(seq, {'c3_status': ''})
    if r['c3_status'] == '4':
        cm = max(0, min(100, (int(r['c3_uV'])-152380)/3541.2))
        curve.append(f'{draw}{x(seq)} {y(cm)}')
        draw = 'L'
    else:
        draw = 'M'
        if r['c3_status'] == '2':
            low.append(f'M{x(seq)} 356v9')
svg.append(f'<path d="{" ".join(curve)}" stroke="{water}" fill="none" stroke-width="2.6" stroke-linejoin="round" stroke-linecap="round"/>')
svg.append(f'<path d="{" ".join(low)}" stroke="{orange}" stroke-width="1.8"/>')
for pos, color, caption in [(84, water, 'Peil volgens de nieuwe ijking'), (465, orange, 'Stroom onder 3,6 mA · geen geldig peil')]:
    svg.append(f'<rect x="{pos}" y="419" width="25" height="6" rx="3" fill="{color}"/>')
    label(pos+36, 428, caption, 17, ink)
svg.append('</g></svg>')
(here / 'peilproef.svg').write_text('\n'.join(svg)+'\n')
