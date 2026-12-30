# WaterDetector

WaterDetector meet het waterpeil van **0 tot 100 cm** en waarschuwt met licht en een Vlaamse stem. De sensor hangt bij het water. De gateway staat in de slaapkamer en toont het peil ook op je telefoon.

[Handleiding en schema’s (pdf)](docs/WaterDetector.pdf) · [Printbestanden](#3d-printen) · [Firmware en installatie](docs/installatie.md) · [Testresultaten](docs/controle.md) · [Alles downloaden (zip)](https://github.com/Tom-Michiels/WaterDetector/archive/refs/heads/main.zip)

| [Sensor · ESP32-C3](sensor/README.md) | [Gateway · ESP32-S3](gateway/README.md) |
|:---:|:---:|
| [![Sensor met de rvs-sonde TL-136, opgerolde kabel van 5 m en blauw-wit deksel](sensor/renders/dicht.png)](sensor/renders/dicht.png) | [![Gateway met luidspreker, twee leds en drukknop op het nachtkastje](gateway/renders/dicht.png)](gateway/renders/dicht.png) |
| De TL-136 hangt aan 5 m kabel. De C3 verstuurt elke halve seconde een meting. | Bewaakt het peil, spreekt alarmen uit en verzorgt de webpagina. |

![Van TL-136 via de C3 en ESP-NOW naar de S3 en het dashboard](docs/overzicht.svg)

De **gateway is het slaapkamerkastje**. Je bouwt dus twee toestellen. Elk krijgt een eigen USB-voeding. De sensor en gateway communiceren rechtstreeks via ESP-NOW. De lokale leds, knop en luidspreker werken ook zonder thuiswifi zolang de gateway de sensor ontvangt.

## Het dashboard

| Normaal peil | Hoogwateralarm |
|:---:|:---:|
| ![Webpagina met 8,4 cm en de twee signaalsterktes](docs/peilvoorbeeld.png) | ![Webpagina met 20,0 cm en actief alarm](docs/hoogwater.png) |

Dit zijn voorbeeldwaarden in de [echte webinterface](gateway/main/index.html). Onder **Meetgegevens en verbinding** zie je de lusstroom, spanning en de aparte signalen van de sensor en je thuiswifi.

<table>
<tr>
<td width="35%"><img alt="Instellingen met 15 cm als alarmgrens, 10 cm als herstelgrens en de stijgingsmelding uit" src="docs/alarm.png"></td>
<td valign="middle">

**Wat hoor en zie je?**

- **Groen** betekent dat de gateway werkt en geen probleem meldt.
- **Rood knippert** bij alarm of storing. Druk op de knop om de oorzaak te horen.
- **Vanaf 15 cm** klinkt meteen een waarschuwing en vervolgens elke minuut. Bij **10 cm of lager** stopt ze. Het verschil voorkomt herhaald schakelen bij golfjes.
- Beide grenzen zijn instelbaar. De waarschuwing voor snel stijgend water staat standaard uit.

[Beluister de acht meldingen (mp3)](gateway/spraak/meldingen.mp3) · [Alle alarmen en wachttijden](docs/controle.md)

</td>
</tr>
</table>

## Meetproef op 20 cm

![Grafiek in centimeter met de gemeten hoogte, de alarmgrenzen en de stroomonderbrekingen](docs/peilproef.svg)

Bij een diepte van **20 cm** gaf de gateway na het ijken gemiddeld **19,98 cm** aan over 67 aflezingen. Het alarm stond bij alle 67 aan en stopte bij het uitnemen. De grafiek toont de C3-metingen met dezelfde ijking over de hele proef. De verticale as is ingezoomd tot 25 cm. Oranje streepjes markeren ongeldige metingen onder 3,6 mA.

**Nog te controleren** — 100 cm is berekend uit de ijkpunten op 0 en 20 cm. Controleer de hoogte met een meetlat bij het passeren van beide alarmgrenzen en op een derde diepte. Gebruik dit prototype voorlopig met een onafhankelijke waarschuwing.

[Proefverslag](tests/ijking_cm/README.md) · [Ruwe meetgegevens](tests/ijking_cm/herijking.csv) · [Spanningsgrafiek](tests/ijking_cm/verloop.svg) · [Berekening van de grafiek](docs/peilproef.py)

## Binnenin

| Sensor | Gateway |
|:---:|:---:|
| [![Open sensor met kabelklem, 5 m opgerolde kabel en de aangesloten TL-136](sensor/renders/open.png)](sensor/renders/open.png) | [![Open gateway met ESP32-S3, versterker en luidsprekerbeugel](gateway/renders/open.png)](gateway/renders/open.png) |
| [Onderdelen en montage](sensor/README.md) · [Binnenkant](sensor/renders/bovenaanzicht.png) · [Volledige set](sensor/renders/sonde_bovenaanzicht.png) | [Onderdelen en montage](gateway/README.md) · [USB-zijde](gateway/renders/usb.png) |

De renders tonen de mechanische plaatsing. Gebruik de schema’s hieronder voor de elektrische verbindingen. Klik op een schema om in te zoomen.

## Aansluitschema van de sensor

| [Meetkop van de TL-136](sensor/renders/sonde.png) | [Aansluiting in de sensorbak](sensor/renders/bovenaanzicht.png) |
|:---:|:---:|
| [![De openingen in de afgeschuinde rvs-meetkop](sensor/renders/sonde.png)](sensor/renders/sonde.png) | [![De kabel loopt door de wand naar de blauwe kabelklem](sensor/renders/bovenaanzicht.png)](sensor/renders/bovenaanzicht.png) |

Alleen de sonde gaat in het water. De kabel loopt naar de droge wandbehuizing. De blauwe klem houdt de buitenmantel vast. Houd het ontluchtingskanaal in de kabel vrij.

[![Sensor met USB-voeding, 24 V step-up, TL-136, weerstanden en 100 nF op GPIO3](sensor/schema.svg)](sensor/schema.svg)

[Soldeerplan en meetpunten](sensor/README.md#soldeerplan) · [Firmware C3](sensor/firmware/) · [Broncode C3](sensor/main/)

## Aansluitschema van de gateway

[![Gateway met ESP32-S3, I²S-versterker, luidspreker, drukknop en twee leds](gateway/schema.svg)](gateway/schema.svg)

[Pinbezetting en montage](gateway/README.md) · [Firmware S3](gateway/firmware/) · [Broncode S3](gateway/main/) · [Spraakbestanden](gateway/spraak/)

## 3D-printen

| Onderdeel | Sensor | Gateway |
|---|---|---|
| Witte bak | [Wandmodel met lipjes](sensor/print/bak.stl) | [35 mm hoog](gateway/print/bak.stl) · [Bambu-project](gateway/print/bak_wit_35mm.3mf) |
| Blauw-wit deksel | [Deksel met symbool](sensor/print/deksel_blauw_wit.3mf) | [Front met rooster](gateway/print/deksel_blauw_wit.3mf) |
| Bevestiging | [Kabelklem](sensor/print/klem.stl) | [Luidsprekerbeugel](gateway/print/beugel.stl) |
| Aanpassen | [OpenSCAD](sensor/cad/) · [Proefstukken](sensor/print/proefstukken/) | [OpenSCAD](gateway/cad/) · [Passtrook](gateway/print/passtrook.3mf) |

Heb je de sensorbak al geprint? In het [Bambu Studio-project voor de H2D](docs/printplaten_h2d.3mf) staat de gatewaybak op plaat 1. Plaat 2 bevat beide deksels met de zichtzijde naar beneden, de kabelklem en de luidsprekerbeugel. Controleer de filamentkeuze vóór het printen.

## Ingebruikname

1. [Bouw de sensor](sensor/README.md) en controleer de voeding en de meetpunten.
2. [Bouw de gateway](gateway/README.md) en controleer de kleuren en de knop.
3. [Installeer beide programma’s, verbind de gateway en ijk de sonde](docs/installatie.md).
4. [Test de verbinding en alarmen](docs/controle.md) op de plek waar je de kastjes gebruikt.

De mappen [sensor](sensor/) en [gateway](gateway/) bevatten elk het volledige toestel. De [gedeelde meet- en alarmlogica](common/) en [tests](tests/) staan op projectniveau.
