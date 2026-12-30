"""Maak de A4-handleiding met de actuele diagrammen, renders en webpagina."""
from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory
import reportlab
from PIL import Image
from reportlab.lib.colors import HexColor
from reportlab.lib.pagesizes import A4, landscape
from reportlab.lib.units import mm
from reportlab.lib.utils import ImageReader
from reportlab.lib.utils import simpleSplit
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.pdfgen.canvas import Canvas
from pypdf import PdfReader, PdfWriter, Transformation

root = Path(__file__).resolve().parents[1]
folder = TemporaryDirectory()
tmp = Path(folder.name)
for name, arial, vera in [('R', 'Arial', 'Vera'), ('B', 'Arial Bold', 'VeraBd')]:
    path = Path('/System/Library/Fonts/Supplemental') / (arial + '.ttf')
    if not path.exists():
        path = Path(reportlab.__file__).parent / 'fonts' / (vera + '.ttf')
    pdfmetrics.registerFont(TTFont(name, str(path)))

for name in ['sensor', 'gateway']:
    run(['rsvg-convert', '-f', 'pdf', root/name/'schema.svg', '-o', tmp/(name+'.pdf')], check=True)
for name in ['overzicht', 'peilproef']:
    run(['rsvg-convert', '-w', '1850', root/'docs'/(name+'.svg'), '-o', tmp/(name+'.png')], check=True)

W, H = landscape(A4)
c = Canvas(str(tmp/'boek.pdf'), pagesize=(W, H), pageCompression=1)
ink = '#102f4b'
soft = '#446380'
blue = '#0954bb'
green = '#007867'
warm = '#ad4b04'
pale = '#eef5fc'
repo = 'https://github.com/Tom-Michiels/WaterDetector'


def text(x, y, msg, size=11, color=ink, face='R', align='left'):
    c.setFillColor(HexColor(color))
    c.setFont(face, size)
    draw = {'left': c.drawString, 'center': c.drawCentredString, 'right': c.drawRightString}
    draw[align](x, H-y, msg)


def line(x, y, x2, y2, col='#c5d7e8', pen=1):
    c.setStrokeColor(HexColor(col))
    c.setLineWidth(pen)
    c.line(x, H-y, x2, H-y2)


def rect(x, y, w, h, color=pale, r=8):
    c.setFillColor(HexColor(color))
    c.roundRect(x, H-y-h, w, h, r, stroke=0, fill=1)


def pic(src, x, y, w, h):
    src = root/src
    # Embed the full-resolution CAD renders as JPEG in the PDF, keep line art lossless.
    if src.parent.name == 'renders':
        cached = tmp / (src.parent.parent.name + '-' + src.stem + '.jpg')
        with Image.open(src) as original:
            original.convert('RGB').save(cached, quality=91, optimize=True)
        src = cached
    img = ImageReader(str(src))
    iw, ih = img.getSize()
    scale = min(w/iw, h/ih)
    c.drawImage(str(src), x+(w-scale*iw)/2, H-y-(h+scale*ih)/2, iw*scale, ih*scale, mask='auto')


def block(x, y, width, heading, body, color=blue, size=11):
    text(x, y, heading, 13, color, 'B')
    for s in simpleSplit(body, 'R', size, width):
        y += 16
        text(x, y, s, size)
    return y


def page(n, section, title='', subtitle=''):
    if title:
        text(32, 34, 'WaterDetector', 15, ink, 'B')
        text(W-32, 34, section.upper(), 10, blue, 'B', 'right')
        line(32, 46, W-32, 46)
        text(32, 81, title, 26, ink, 'B')
        text(32, 103, subtitle, 12, soft)
    text(32, H-13, 'github.com/Tom-Michiels/WaterDetector', 8, soft)
    c.linkURL(repo, (30, 8, 205, 25), relative=0)
    text(W-32, H-13, f'{n}   /   8', 9, soft, 'B', 'right')


page(1, 'Montage en gebruik', 'Waterpeil meten en alarm slaan',
     'Een draadloze sensor bij het water en een gateway met Vlaamse spraak in de slaapkamer.')
pic(tmp/'overzicht.png', 32, 120, W-64, 101)
for x, name, title, desc in [
        (32, 'sensor', 'Sensor  /  ESP32-C3 en TL-136', '2  Schema     ·     3  Soldeerplan     ·     4  Montage en boormal'),
        (431, 'gateway', 'Gateway  /  ESP32-S3', '5  Schema     ·     6  Montage     ·     7  Gebruik     ·     8  IJking')]:
    pic(name+'/renders/dicht.png', x, 239, 378, 207)
    text(x+189, 471, title, 17, ink, 'B', 'center')
    text(x+189, 491, desc, 11, soft, 'R', 'center')
rect(32, 513, W-64, 44)
text(46, 531, 'De TL-136 heeft een kabel van 5 m. Alleen de sonde gaat in het water. Houd beide kastjes droog.', 11.5, blue, 'B')
text(46, 548, 'Controleer de hoogtes met een meetlat. Gebruik bij risico op schade ook een onafhankelijke waarschuwing.', 10.5)
c.showPage()

page(2, 'Sensor')
c.showPage()

page(3, 'Sensor   /   Soldeerplan', 'Drie weerstanden op de uPesy Mini v1',
     'Componentzijde. Gebruik de rij- en kolomnummers op de print. De tekening is schematisch.')
rect(32, 126, 398, 345)
left, top = 74, 160


def pad(col, row):
    return left + col*30 + (42 if col >= 5 else 0), top + (row-1)*17.5


for i, col in enumerate('ABCDEFGHIJ'):
    text(pad(i, 1)[0], 147, col, 10, soft, 'B', 'center')
for row in range(1, 18):
    y = pad(0, row)[1]
    color = {5: green, 9: blue, 13: ink}.get(row, '#adc2d7')
    text(45, y+3, str(row), 9, color if row in (5, 9, 13) else soft, 'B')
    for base in (0, 5):
        tone = color if base == 5 else '#adc2d7'
        line(pad(base, row)[0], y, pad(base+4, row)[0], y, tone, 2)
        for k in range(base, base+5):
            c.setFillColor(HexColor(tone))
            c.circle(pad(k, row)[0], H-y, 3.2, fill=1, stroke=0)
    if row in (3, 15):
        c.setStrokeColor(HexColor(soft))
        c.setLineWidth(1)
        c.circle(230, H-y, 9, fill=0)
        text(230, y+3, 'M3', 7, soft, 'B', 'center')
for col, start, end, name, color in [(5, 5, 13, 'R1', green), (7, 5, 9, 'R2', blue), (8, 9, 13, 'R3', ink)]:
    x, y = pad(col, start)
    end_y = pad(col, end)[1]
    mid = (y+end_y)/2
    if name == 'R1':
        # Route the resistor beside the holes to show that row 9 is not connected.
        line(x, y, x-25, y, color, 2.4)
        line(x, end_y, x-25, end_y, color, 2.4)
        x -= 25
    line(x, y, x, end_y, color, 2.4)
    rect(x-12, mid-17, 24, 34, color, 4)
    text(x, mid+3, name, 10, '#ffffff', 'B', 'center')
text(231, 458, 'Twee gescheiden banken per rij   ·   A–E en F–J', 10, soft, 'R', 'center')
for y, name, msg, col in [
        (145, 'R1   /   470 Ω    ·    0,5 W', 'Soldeer R1 alleen op F5 en F13. Laat F9 vrij. Sluit de retour van de sonde aan op J5, het meetpunt M.', green),
        (219, 'R2   /   10 kΩ    ·    0,25 W', 'H5 naar H9. Leg vanaf J9 een korte draad naar GPIO3 op de C3.', blue),
        (293, 'R3   /   1 kΩ    ·    0,25 W', 'I9 naar I13. Verbind J13 met GND van de C3 en de massa van de step-up.', ink),
        (367, 'C1   /   100 nF keramisch', 'Soldeer C1 tussen GPIO3 en GND vlak bij de C3. Gebruik weerstanden met 1% tolerantie.', blue),
        (441, 'Controleer de doorverbindingen', 'F5, H5 en J5 horen bij elkaar. Controleer ook H9, I9 en J9, daarna F13, I13 en J13.', blue)]:
    block(458, y, 347, name, msg, col)
rect(32, 502, W-64, 56, '#fff3e7')
text(46, 522, 'Meet de losse print zonder voeding, sonde of C3.', 12, warm, 'B')
text(46, 542, 'Verwacht circa 451 Ω tussen J5 en J13 en 913 Ω tussen J9 en J13. Controleer vooral R3 en de massa vóór aansluiting.', 11)
c.showPage()

page(4, 'Sensor   /   Montage', 'De wandbehuizing monteren',
     'Bak 116 × 78 × 26 mm zonder lipjes. Met het deksel is de sensor 30 mm hoog. De lipjes maken hem 110 mm breed.')
pic('sensor/renders/bovenaanzicht.png', 32, 121, 366, 207)
pic('sensor/renders/step_up.png', 410, 121, 199, 144)
pic('sensor/renders/sonde.png', 613, 121, 197, 104)
text(712, 241, 'Meetkop van de TL-136', 11, ink, 'B', 'center')
text(712, 257, 'Sonde 108 mm × Ø 28 mm', 10, soft, 'R', 'center')
block(420, 286, 382, 'Pinnen onder de step-up', 'De print rust op twee rails. Tussen de rails blijft 34 × 15 × 6 mm ruimte voor de soldeerpennen van de trimmer.')
block(32, 355, 366, '1   Plaats acht ruthex RX-M3×5,7-inserts',
      'De gaten zijn Ø 4,0 mm en 7 mm diep. Plaats vier inserts in de hoeken, twee in de printsteunen en twee in de klemvoet.')
block(420, 355, 380, '2   Monteer de modules en de gaatjesprint',
      'Zet de C3 en step-up met binders vast. Gebruik twee M3 × 6 voor de print. De schroefgaten liggen 30,48 mm uit elkaar.')
block(32, 422, 366, '3   Klem de kabel van Ø 7,2 mm',
      'Voer de mantel door Ø 8,2 mm. Draai beide M3 × 12 gelijkmatig aan. Houd een eventueel luchtkanaal open.')
block(420, 422, 380, '4   Sluit de bak en gebruik de lipjes',
      'Gebruik vier lage M3 × 8 voor het deksel. De wandgaten zijn Ø 4,8 mm. Kies schroeven en pluggen voor je muur.')
rect(32, 474, W-64, 87)
text(46, 496, 'Boormal op ware grootte', 12, blue, 'B')
text(46, 515, 'Druk af op werkelijk formaat.', 10)
text(46, 531, 'Controleer eerst de lijn van 50 mm.', 10)
a, b = 278, 278+94*mm
for x in [a, b]:
    c.setStrokeColor(HexColor(ink))
    c.circle(x, H-522, 6, stroke=1)
    line(x-12, 522, x+12, 522, ink)
    line(x, 510, x, 534, ink)
line(a+12, 522, b-12, 522, soft, .6)
text((a+b)/2, 509, '94 mm hart op hart', 10, ink, 'B', 'center')
a, b = 633, 633+50*mm
line(a, 522, b, 522, ink)
for x in [a, b]:
    line(x, 515, x, 529, ink)
text((a+b)/2, 509, '50 mm', 10, ink, 'B', 'center')
c.showPage()

page(5, 'Gateway')
c.showPage()

page(6, 'Gateway   /   Montage', 'Het kastje voor de slaapkamer',
     'Bak 112 × 76 × 35 mm. Hoogte inclusief deksel 39 mm. De USB-C-aansluiting zit achteraan.')
pic('gateway/renders/open.png', 32, 122, 482, 235)
pic('gateway/renders/voorkant.png', 525, 122, 285, 235)
for x, y, title, body in [
        (32, 381, '1   Print het front met de buitenkant omlaag', 'Open de 3MF als één object met twee onderdelen. Kies blauw voor de basis en wit voor de inleg van 0,8 mm. Print de bak en de beugel wit.'),
        (430, 381, '2   Plaats zes ruthex RX-M3×5,7-inserts', 'Plaats vier inserts in de bak en twee in het deksel. De gaten zijn Ø 4,0 mm en 7 mm diep. Gebruik zes M3 × 8 met bolkop voor deksel en beugel.'),
        (32, 462, '3   Monteer de luidspreker en de bediening', 'Leg de luidspreker van 31 × 28 × 15 mm tegen het rooster. Gebruik circa 0,8 mm zacht schuim langs de rand en zet de beugel vast. Monteer de knop van 12 mm en de leds van 6 mm. Groen zit van buitenaf links, rood rechts.'),
        (430, 462, '4   Zet de printjes vast met kabelbinders', 'Plaats de S3 van 18,2 × 25,5 mm achteraan en de versterker van 18 × 19 mm vooraan. Rijg binders van 2,5 tot 4,8 mm door de tunnels. Houd de antenne, de stekker en de knopjes vrij. Sluit het deksel zonder draden te klemmen.')]:
    block(x, y, 367, title, body)
c.showPage()

page(7, 'Bediening   /   Dashboard', 'De gateway instellen en testen',
     'De afbeeldingen tonen voorbeeldwaarden in de webinterface. De lokale leds en spraak werken via de S3.')
pic('docs/peilvoorbeeld.png', 32, 122, 377, 205)
pic('docs/hoogwater.png', 431, 122, 377, 205)
for x, y, title, body in [
        (32, 352, '1   Installeer de juiste firmware', 'Gebruik sensor/firmware voor de C3 en gateway/firmware voor de S3. Volg docs/installatie.md voor het schrijven via USB. De C3 zoekt de S3 automatisch via ESP-NOW.'),
        (431, 352, '2   Verbind de S3 met thuiswifi', 'Lees bij de eerste start de instelcode via USB op 115200 baud. Verbind met WaterGateway-Setup. Open 192.168.4.1 en voeg onder Wifi en netwerken je 2,4GHz-netwerk toe.'),
        (32, 436, '3   Open http://water.local op je thuisnetwerk', 'Stel onder Hoogwateralarm en kalibratie beide grenzen in. Standaard gaat het alarm aan bij 15 cm en uit bij 10 cm. Snel stijgend water geeft alleen een alarm als je dit inschakelt.'),
        (431, 436, '4   Vraag de status op met de knop', 'Groen betekent normale werking. Rood knippert bij een probleem. Druk op de knop om de reden te horen. Bij een wateralarm klinkt de stem meteen en daarna elke minuut.')]:
    block(x, y, 368, title, body)
rect(32, 510, W-64, 48)
text(46, 530, 'Drie afzonderlijke wachttijden', 11.5, blue, 'B')
text(46, 547, '3 seconden onder 3,6 mA    /    Meer dan 5 seconden zonder sensordata    /    60 seconden zonder thuiswifi', 11)
c.showPage()

page(8, 'Meetproef   /   IJking', 'De sonde ijken op twee hoogtes',
     'De grafiek toont de gemeten spanning omgerekend naar centimeter. De webpagina toont het volledige bereik tot 100 cm.')
pic(tmp/'peilproef.png', 32, 119, W-64, 252)
for x, y, title, body in [
        (32, 397, '1   Meet eerst met een droge sonde', 'Open Sonde ijken voor 0 tot 100 cm. Vul 0 in, kies IJkpunt meten en wacht op tien geldige updates. Het droge gemiddelde van de referentieproef was 152,380 mV.'),
        (431, 397, '2   Meet bij een bekende waterhoogte', 'Houd het meetpunt stil op bijvoorbeeld 20 cm diepte. Vul 20 in en kies IJkpunt meten. Controleer het resultaat en kies Instellingen opslaan. Bij 20 cm maten we 223,204 mV.'),
        (32, 481, '3   Vergelijk met een meetlat', 'De gateway gaf bij 20 cm gemiddeld 19,98 cm aan over 67 aflezingen. De waarde van 506,500 mV bij 100 cm is berekend. Controleer op een derde diepte en bij beide alarmgrenzen.'),
        (431, 481, '4   Controleer bij schommelingen', 'Laat de sonde rustig uitlekken. Bij te lage stroom blijft tijdelijk de laatste geldige hoogte staan. Controleer bij een blijvende fout eerst voeding, retour, weerstanden en massa.')]:
    block(x, y, 365, title, body)
c.showPage()
c.save()

book = PdfReader(tmp/'boek.pdf')
writer = PdfWriter()
schematics = {2: 'sensor', 5: 'gateway'}
for n, sheet in enumerate(book.pages, 1):
    sheet = writer.add_page(sheet)
    if n in schematics:
        item = PdfReader(tmp/(schematics[n]+'.pdf')).pages[0]
        scale = min(W/float(item.mediabox.width), (H-12)/float(item.mediabox.height))
        offset = (W-float(item.mediabox.width)*scale)/2
        sheet.merge_transformed_page(item, Transformation().scale(scale).translate(offset, 12))
for n, title in enumerate(['Overzicht', 'Sensor – schema', 'Soldeerplan', 'Wandmontage',
                           'Gateway – schema', 'Montage gateway', 'Bediening', 'IJking']):
    writer.add_outline_item(title=title, page_number=n)
writer.add_metadata({'/Title': 'WaterDetector | Montage en gebruik', '/Author': 'WaterDetector'})
writer.write(root/'docs/WaterDetector.pdf')
folder.cleanup()
