# WaterDetector voor de slaapkamer

De [ESP32-S3-gateway](../bedroom_node) ontvangt het peil van de C3 via ESP-NOW. Hij speelt acht korte boodschappen uit zijn eigen flash af en heeft geen internet nodig voor spraak. De behuizing van 112 × 76 × 39 mm is bedoeld voor op een nachtkastje. De USB-C-aansluiting zit achteraan.

## Witte onderbak van 35 mm

[Alleen de witte onderbak voor de H2D](STL/Gateway_wit_35mm.3mf) · [STL](STL/bak.stl) · [Proefstrook voor beide printjes](STL/Passtrook.3mf) · [OpenSCAD](Slaapkamer.scad)

De onderbak is 7 mm lager. De buitenmaten van het deksel, de vier M3-bevestigingen en de luidsprekerbeugel zijn gelijk gebleven. De twee printjes zitten nu naast de beugel. De schroefkoppen boven de oude houders zouden anders te weinig ruimte laten. USB-C zit nog steeds aan de achterzijde, op 11,6 mm boven de tafel. Het midden ligt nu op 60,5 mm vanaf de linker buitenwand, van bovenaf gezien met USB achteraan.

| Onderdeel | Printmaat (breedte × lengte) | Vrije ruimte in de houder |
|---|---|---|
| ESP32-S3 | 18,2 × 25,5 mm | 18,9 × 26,1 mm |
| Audiomodule | 18 × 19 mm | 18,6 × 19,6 mm |

Onder beide printjes zit een dwarssleuf van 6,4 × 3,2 mm met een bredere ingang aan beide kanten. Schuif het bandje eerst door de sleuf, leg dan het printje op de steun en trek het bandje licht aan. De proefstrook heeft dezelfde twee houders en USB-C-opening als de onderbak. De lengte van de S3 en beide maten van de audiomodule zijn overgenomen van de metingen. De S3-breedte en USB-hoogte zijn gebaseerd op de vorige passing. Controleer de echte onderdelen en de bekabeling vóór het vastschroeven.

[Lege bak](Bak_wit.png) · [Plaatsing printjes](Printplaatjes.png) · [Volledige printset](../WaterDetector_printplaat.3mf) met de witte bak op plaat 1 en beide tweekleurige deksels, luidsprekerbeugel en kabelklem op plaat 2.

![Gesloten gateway met de groene led aan](Gateway_dicht.png)

[Studioaanzicht](Gateway.png) · [Achterkant met USB-C](Achterkant_USB-C.png) · [Bovenaanzicht in perspectief](Voorbeeld.png) · [Binnenkant](Binnenkant.png)

## Wat je ziet en hoort

- **Groen brandt continu** als er voeding is, de sensor geldige gegevens stuurt en er geen alarm is. Bij een ingestelde thuiswifi krijgt de verbinding 60 seconden om te herstellen. Zonder ingesteld thuisnetwerk werkt het alarm zelfstandig.
- **Rood knippert** bij een probleem. Druk kort op de knop om de belangrijkste melding te horen. Een meetfout of ontbrekend signaal krijgt voorrang, daarna komen hoog water, stijgend water en wifi. Bij groen bevestigt de stem dat alles in orde is.
- **Automatische spraak** klinkt bij hoog water en vervolgens elke 60 seconden zolang het alarm aanhoudt. Je kunt daarnaast een melding bij snel stijgend water inschakelen. De knop vraagt de actuele status op en dempt het alarm niet. Bij een meetfout vervalt het wateralarm en knippert rood. Een druk op de knop verklaart de storing.
- **Beide leds uit** kan wijzen op uitgevallen voeding. Dit gebeurt ook tijdens het wachten op de eerste geldige meting bij te lage stroom. Dit prototype heeft geen accu of onafhankelijke bewaking van de luidspreker.

De gateway meldt een lusstroom onder 3,6 mA pas na drie seconden aaneengesloten lage metingen. Tot dan behoudt hij het laatste geldige peil en een eventueel hoogwateralarm. Herstel onderbreekt de wachttijd. Ontbrekende ESP-NOW-berichten leiden na vijf seconden tot een aparte storing.

**Ook waarschuwen bij snel stijgend water** staat standaard uit. Je kunt dit aanvinken onder **Hoogwateralarm en kalibratie**. Als je deze optie inschakelt, vergelijkt de software twee gemiddelden van vijf seconden die 30 seconden uit elkaar liggen. Vanaf 1 cm stijging is er een waarschuwing en bij hoogstens 0,3 cm stijging valt die weg. De eerste trendmeting vraagt ongeveer 35 seconden. De aparte hoogwatergrens werkt direct, ook bij een zeer trage stijging. Standaard gaat die aan bij 15 cm en uit bij 10 cm. Open **Hoogwateralarm en kalibratie**, stel beide grenzen in centimeters in en kies **Instellingen opslaan**. De S3 bewaart de grenzen in het lokale geheugen. De schaal loopt van 0 tot 100 cm. De trenddrempels staan in [bedroom_logic.h](../common/bedroom_logic.h).

## Onderdelen en bedrading

Volg het [aansluitschema](Aansluitschema.svg). Controleer de pinnamen van de printjes voor het solderen. Gebruik de GPIO-nummers, ook als het bord andere D-nummers vermeldt.

| Aansluiting op S3 | Verbinding |
|---|---|
| GPIO4, GPIO5, GPIO6 | Naar respectievelijk BCLK, LRC of WS en DIN op de [Hailege MAX98357](https://www.amazon.de/dp/B0CJY1C287) |
| GPIO7 | Eén contact van de [GUUZI-drukknop van 12 mm](https://www.amazon.de/dp/B095SD62TM), het andere naar GND. Normaal open, interne pull-up actief |
| 3V3 | Plusdraad van beide [Gebildet-ledmodules van 6 mm](https://www.amazon.de/dp/B09L7X2KPP) met ingebouwde weerstand |
| GPIO8 | Mindraad van de groene led |
| GPIO9 | Mindraad van de rode led |
| 5 V en GND | Voeding voor S3 en versterker |
| OUT+ en OUT− van de versterker | De twee draden van één [APKLVSR-luidspreker van 4 Ω en 3 W](https://www.amazon.de/dp/B0H4LKRLR2) |

**De luidsprekeruitgang is een brug.** Alleen OUT+ en OUT− gaan naar de luidspreker. Geen van beide mag aan massa. Sluit de 24 V van de sensormodule nergens op het slaapkamerstation aan. Gebruik een degelijke USB-voeding van 5 V met voldoende marge, bijvoorbeeld 2 A. Controleer of de 5V/VBUS-verbinding van jouw S3-bord de stroom naar de versterker aankan. Voed beide anders parallel vanuit dezelfde 5V-bron. Vermijd terugvoeding naar de USB-poort van een computer. Zet 470 µF / 10 V en 100 nF parallel bij VIN en GND van de versterker, met de min van de elco aan GND. Houd de digitale audiolijnen kort en draai de twee luidsprekerdraden samen.

**De leds zijn actief laag.** De plusdraden delen de 3V3-pin. Een lage uitgang laat de led branden, een hoge uitgang schakelt ze uit. Gebruik alleen 3,3 V voor deze verbindingen. Voor de aangegeven modules met ingebouwde weerstand vervallen de extra weerstanden, transistoren en het aparte ledprintje. Controleer bij de eerste ingebruikname of de stroom per led geschikt is voor de GPIO van de S3. De [elektrische specificaties van Espressif](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf#page=65) beschrijven de uitgangsbelasting.

De aansturing is omgekeerd ten opzichte van de vroegere schakeling met transistoren. Gebruik de [bijbehorende S3-firmware](../Firmware/bedroom_node/) bij deze bedrading. De meetmodule en de alternatieve C3-gateway blijven ongewijzigd.

## Eerst passen, dan printen

1. Pas de twee printjes, de USB-stekker en de kabelbinders op de [proefstrook](STL/usbproef.stl). Gebruik eventueel de [frontproef](STL/pasproef.stl) voor de speaker, de knop en de leds. Pas de afmetingen of speling zo nodig aan in [OpenSCAD](Slaapkamer.scad).
2. Print [de bak](STL/bak.stl) en [de beugel](STL/beugel.stl) in de aangeleverde richting. Open [Front_blauw_wit.3mf](STL/Front_blauw_wit.3mf) in Bambu Studio als project. Het front is één object met twee uitgelijnde onderdelen. Filament 1 is blauw voor het deksel en filament 2 is wit voor het symbool. De buitenkant ligt op het printbed. De witte inleg is 0,8 mm dik. Bij het meegeleverde H2D-profiel van 0,16 mm met een eerste laag van 0,20 mm gebruiken de eerste vijf lagen beide kleuren. Controleer vóór het printen of de gekozen spoelen en materiaalprofielen kloppen.
3. Monteer zes ruthex M3-inserts van 5,7 mm in de gaten van Ø 4,0 mm en 7 mm diep. Vier gaan in de bak en twee in de achterzijde van het deksel. Gebruik M3 × 8 mm met bolkop voor het front en de beugel. Meet voor de montage de echte lengte onder de kop. Draai aan tot het onderdeel vastligt.
4. Monteer de 12 mm-drukknop en beide 6 mm-leds met hun moeren. De printgaten zijn 12,4 en 6,4 mm. Gezien vanaf de buitenkant zit groen links en rood rechts. De luidspreker van 31 × 28 × 15 mm ligt met het geluid naar het rooster. Leg dun schuim langs de rand en houd de opening vrij. De beugel klemt op de achterkant, onafhankelijk van de oorafstand. Vul de speling op met zacht schuim tot ongeveer 0,8 mm samengedrukte dikte.
5. Leg de S3 en de versterker op de twee bedjes en gebruik kabelbinders van 2,5 tot 4,8 mm breed. Laat de antenne, de twee S3-knopjes en de USB-stekker vrij. Controleer dat de beugelschroeven ruim boven de printjes blijven en dat de draden nergens tussen zitten.

![Plaatsing vóór de bedrading. De elektronische onderdelen zijn schematisch weergegeven.](Binnenkant.png)

## Audio en ingebruikname

[Beluister de acht meldingen](Meldingen.wav) of open de [MP3](Meldingen.mp3). De firmware bevat de afzonderlijke gesproken meldingen als mono PCM van 16 kHz en 16 bit. De twee I²S-kanalen krijgen hetzelfde signaal. De acht fragmenten duren samen 33,65 seconden. Met index gebruikt de bundel 1.076.840 bytes. De gebouwde app is 2.011.856 bytes groot en past in de app-partitie van 3 MiB. Er is geen SD-kaart nodig.

Je kunt de genummerde WAV-bestanden in [spraak](../bedroom_node/spraak/) vervangen. Behoud de nummering, de volgorde en het formaat. Voer daarna vanuit WaterDetector het commando `python3 bedroom_node/pak_spraak.py` uit en bouw de S3-firmware opnieuw. De digitale volumefactor staat in `VOICE_PERCENT` in [bedroom.c](../gateway_node/main/bedroom.c) en staat aanvankelijk op 55. Begin op een rustige stand en test op de werkbank.

Volg de [instructies voor beide bordjes](../README.md). Test na montage met de meetmodule uit, aan en met een bekende waterhoogte. Controleer de kleur, melding, herhaling na één minuut en terugkeer naar normaal. Dit is een prototype. Controleer de werking op de echte hardware voordat je er voor waarschuwingen op vertrouwt.
