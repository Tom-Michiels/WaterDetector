[WaterDetector](../README.md) / [Sensor](../sensor/README.md) · **Gateway** · [Handleiding (pdf)](../docs/WaterDetector.pdf)

# Gateway · ESP32-S3

De gateway is het kastje in de slaapkamer. Hij ontvangt de metingen van de sensor, berekent het peil in centimeters en verzorgt de webpagina, leds en gesproken meldingen. Met de knop hoor je de huidige toestand. Een actief wateralarm blijft zich elke minuut herhalen.

| Op het nachtkastje | Binnenkant vóór de bedrading |
|:---:|:---:|
| ![Gateway met blauw-wit deksel](renders/dicht.png) | ![S3 en versterker in de bak, luidspreker in het deksel](renders/open.png) |

## Onderdelen

| Aantal | Onderdeel | Uitvoering |
|---:|---|---|
| 1 | ESP32-S3 SuperMini | 18,2 × 25,5 mm, één USB-C-poort |
| 1 | [MAX98357A](https://www.amazon.de/dp/B0CJY1C287) | I²S-versterker, 18 × 19 mm |
| 1 | [Luidspreker](https://www.amazon.de/dp/B0H4LKRLR2) | 4 Ω, 3 W, 31 × 28 × 15 mm |
| 1 | [Drukknop](https://www.amazon.de/dp/B095SD62TM) | Ø 12 mm, momentcontact, normaal open |
| 2 | [Ledmodules](https://www.amazon.de/dp/B09L7X2KPP) | Ø 6 mm, groen en rood, geschikt voor 3,3 V met ingebouwde weerstand |
| 1 elk | C1 en C2 | 470 µF / 10 V en 100 nF, parallel bij de versterker |
| 6 elk | ruthex RX-M3×5,7 en M3 × 8 mm met bolkop | Vier voor het deksel, twee voor de luidsprekerbeugel |
| 2 | Kabelbinders | 2,5 tot 4,8 mm breed |

Voorzie geïsoleerde draad, dun schuim voor de luidspreker en een USB-voeding van 5 V met voldoende marge, bijvoorbeeld 2 A. Controleer de maten en pinlabels van je eigen modules.

## Aansluitschema

[![Aansluitschema van de gateway](schema.svg)](schema.svg)

| Van | Naar |
|---|---|
| 5 V en GND | S3 en VIN en GND van de versterker. C1 met plus aan VIN en min aan GND. C2 parallel aan C1 |
| GPIO4 | BCLK |
| GPIO5 | LRC of WS |
| GPIO6 | DIN van de versterker |
| GPIO7 | Eén contact van de knop, het andere naar GND. De interne pull-up is actief |
| 3V3 | Plus van beide ledmodules |
| GPIO8 | Min van groen |
| GPIO9 | Min van rood |
| OUT+ en OUT− | Uitsluitend de twee aansluitingen van de luidspreker |

**De luidsprekeruitgang is een brug.** Verbind geen van beide uitgangen met GND. Houd de I²S-lijnen kort en draai de twee luidsprekerdraden samen. Laat de standaardinstellingen van de gebruikte versterkermodule voor SD en GAIN intact. Zie de [pinbeschrijving](https://learn.adafruit.com/adafruit-max98357-i2s-class-d-mono-amp/pinouts) en het [gegevensblad van de MAX98357A](https://www.analog.com/media/en/technical-documentation/data-sheets/MAX98357A-MAX98357B.pdf).

Schakel de voeding uit voor het solderen. Gebruik één 5V-bron. Kan de VBUS-aansluiting de versterker niet voeden, sluit de twee modules dan parallel op dezelfde geschikte voeding aan. Voorkom terugvoeding naar de USB-poort van een computer. De 24 V hoort uitsluitend in de sensor.

De leds zijn **actief laag**. De GPIO trekt de minpool naar massa om de led te laten branden. Deze modules hebben al een voorschakelweerstand. Controleer de stroom per module aan de hand van de [elektrische specificaties van de S3](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf). Gebruik bij losse leds een passende serieweerstand.

## Printen en monteren

| [Witte bak](print/bak_wit_35mm.3mf) | [USB-zijde](renders/usb.png) | [Blauw-wit deksel](print/deksel_blauw_wit.3mf) |
|:---:|:---:|:---:|
| ![Bak met bedjes](renders/bak.png) | ![Plaatsing USB-C](renders/usb.png) | ![Deksel met symbool en rooster](renders/voorkant.png) |

1. Pas de [USB-proef](print/usbproef.stl) en de [frontproef](print/pasproef.stl). De behuizing meet **112 × 76 × 39 mm** met een bak van 35 mm en een deksel van 4 mm. Corrigeer de maten zo nodig in [gateway.scad](cad/gateway.scad).
2. Print de [bak](print/bak.stl) en de [beugel](print/beugel.stl). Open het deksel als één object met twee onderdelen. De zichtzijde ligt op de plaat. Kies filament 1 blauw en 2 wit voor het 0,8 mm dikke symbool.
3. Monteer de zes inserts in de boringen van **Ø 4,0 mm en 7 mm diep**. Vier gaan in de bak en twee in de binnenkant van het deksel. Laat ze afkoelen.
4. Monteer de knop in het gat van Ø 12,4 mm en de leds in de gaten van Ø 6,4 mm. Van buitenaf gezien zit groen links en rood rechts. Leg de luidspreker met de geluidszijde naar het rooster. Gebruik zacht schuim langs de rand, circa 0,8 mm dik na samendrukken. Plaats de beugel.
5. Voer de binders door de tunnels van 6,4 × 3,2 mm. De S3 past in 18,9 × 26,1 mm met USB naar achteren. De versterker past in 18,6 × 19,6 mm. Houd antenne, knopjes en stekker vrij.
6. Laat genoeg draad om het deksel opzij te leggen. Controleer de speling boven de printjes en draai de vier schroeven kruislings aan.

## Software en controle

[Broncode](main/) · [Firmware](firmware/) · [Installatie en ijking](../docs/installatie.md) · [Knop-, led- en audiotest](../tests/gateway_usb/README.md)

| Normaal | Hoogwater |
|:---:|:---:|
| ![Voorbeeld met 8,4 cm](../docs/peilvoorbeeld.png) | ![Voorbeeld met 20,0 cm](../docs/hoogwater.png) |

De groene led brandt bij normale werking. Bij een probleem knippert rood. Een druk op de knop vraagt uitleg en laat de bewaking actief. [Bekijk de alarmgrenzen en wachttijden](../docs/controle.md).

### Spraak vervangen

[Beluister alle meldingen (mp3)](spraak/meldingen.mp3) · [WAV](spraak/meldingen.wav) · [Acht losse fragmenten](spraak/)

De acht genummerde WAV-bestanden bevatten samen 33,65 seconden spraak. De bundel van 1.076.840 bytes past in de app-partitie van 3 MiB. Er is geen SD-kaart nodig. De verzamelopnamen dienen om te beluisteren.

Behoud bij vervangen de nummers 00 t/m 07 en de indeling mono PCM, 16 bit, 16 kHz. Voer vanuit de projectmap `python3 gateway/pak_spraak.py` uit en bouw daarna de gateway opnieuw. De volumefactor `VOICE_PERCENT` in [panel.c](main/panel.c) staat op 55. Test op een rustige stand voordat je de behuizing sluit.
