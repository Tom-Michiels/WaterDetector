[WaterDetector](../README.md) / **Sensor** · [Gateway](../gateway/README.md) · [Handleiding (pdf)](../docs/WaterDetector.pdf)

# Sensor · ESP32-C3

De sensor meet de stroom door de [TL-136](https://www.amazon.de/dp/B089M4RZ45). Hij verstuurt de gemeten spanning en status elke halve seconde via ESP-NOW. De gateway rekent die spanning om naar centimeters. Installeer alleen de sonde in het water. De geprinte behuizing moet droog blijven.

[![Sensor met de aangesloten TL-136 en de volledige kabel opgerold naast het kastje](renders/dicht.png)](renders/dicht.png)

De [maattekening van de TL-136](https://www.amazon.de/dp/B089M4RZ45) geeft een lengte van 108 mm en een diameter van 28 mm voor de rvs-sonde. Het model toont de opgegeven 5 m kabel opgerold naast de behuizing. De mantel is gemodelleerd op de gemeten Ø 7,2 mm. De bak met deksel meet 116 × 78 × 30 mm zonder lipjes.

| [Binnenkant en sonde](renders/open.png) | [Volledige set van boven](renders/sonde_bovenaanzicht.png) |
|:---:|:---:|
| ![Open behuizing met de kabel vast in de klem en de sonde ervoor](renders/open.png) | ![Opgerolde kabel tussen TL-136 en sensorbak](renders/sonde_bovenaanzicht.png) |

[Detail van de meetkop](renders/sonde.png) · [Bedrading en kabelklem](renders/bovenaanzicht.png) · [Blender-script voor de renders](cad/render.py)

## Onderdelen

| Aantal | Onderdeel | Uitvoering |
|---:|---|---|
| 1 | ESP32-C3 SuperMini | 22,8 × 18,2 mm, USB-C |
| 1 | Step-up | 5 V naar 24 V, 37,5 × 18 mm |
| 1 | TL-136 | Tweedraads zender, 4–20 mA, kabel 5 m × Ø 7,2 mm |
| 1 | uPesy Mini v1 | 51,05 × 38,35 mm, gaten 30,48 mm hart op hart |
| 1 elk | R1, R2 en R3 | 470 Ω / 0,5 W, 10 kΩ / 0,25 W en 1 kΩ / 0,25 W, tolerantie 1% |
| 1 | C1 | 100 nF keramisch, zo dicht mogelijk bij GPIO3 |
| 8 | ruthex RX-M3×5,7 | Vier voor het deksel, twee voor de print, twee voor de kabelklem |
| 4 + 2 + 2 | M3-bolkopschroeven | 8 mm voor deksel, 6 mm voor print, 12 mm voor klem |
| 2 + 2 | Kabelbinders en wandschroeven | Eén binder per module en twee passende schroeven van circa Ø 4 mm |

Voorzie een stabiele USB-voeding van 5 V, geïsoleerde draad en passende pluggen. Gebruik lage dekselschroeven met een kop van maximaal Ø 6,4 × 1,8 mm.

## Aansluitschema

[![Aansluitschema van de sensor](schema.svg)](schema.svg)

**Stel de step-up eerst afzonderlijk op 24 V af.** Schakel de voeding uit voor elke wijziging. Controleer de polariteit en de vereiste voedingsspanning op de sonde. Bij 20 mA valt er circa 9 V over de meetkring. Van 24 V blijft dan ongeveer 15 V over voor de sonde en kabel.

| Van | Naar |
|---|---|
| USB 5 V / VBUS | IN+ van de step-up, mits de aansluiting de benodigde stroom kan leveren |
| GND van de C3 | IN−, OUT−, J13 en massa van C1 |
| OUT+ van de step-up | Plus van de sonde |
| Min van de sonde | Meetpunt M op J5 |
| J9 | GPIO3, ADC1 kanaal 3, met C1 naar GND |

**Sluit 24 V of M nooit rechtstreeks aan op GPIO3.** Controleer vooral R3 en de massaverbinding. Als die loskomen, kan de ingang beschadigd raken. De opgebouwde schakeling gebruikt drie weerstanden en een condensator. Er zit geen zenerdiode of reeks siliciumdiodes in.

## Soldeerplan

Houd de componentzijde naar je toe en volg de opdruk van de print. Controleer met de multimeter dat op elke gebruikte rij F tot en met J doorverbonden zijn en de rijen onderling gescheiden zijn. Bij een print met losse eilandjes moet je de verbindingen zelf maken.

| Rij | Plaatsing | Aansluiting |
|---|---|---|
| 5 | F5 naar F13 via **R1** en H5 naar H9 via **R2** | J5 is M, de retour van de sonde |
| 9 | I9 naar I13 via **R3** | J9 gaat naar GPIO3 |
| 13 | F13, I13 en J13 samen | J13 gaat naar GND |

R1 zet stroom om in spanning. R2 en R3 delen de spanning op M door elf. C1 onderdrukt snelle storingen op de ingang. Bekijk het getekende soldeerplan op pagina 3 van de [handleiding](../docs/WaterDetector.pdf).

1. Meet de losse print zonder voeding, sonde of C3. Verwacht ongeveer 451 Ω tussen M en GND en 913 Ω tussen J9 en GND.
2. Sluit de sonde en voeding volgens het schema aan. Meet eerst M en J9 tegenover GND voordat je de ADC aansluit. Neem de spanning weg bij het aansluiten.
3. Bij een droge sonde gaf de multimeter in deze opstelling **23,83 V**, **1,713 V op M** en **157–158 mV op GPIO3**. Gebruik voor de ijking de meting van de C3. [Bekijk de vergelijking](../tests/ijking_cm/README.md).

## Printen en monteren

| [Witte bak](print/bak.stl) | [Ruimte onder de trimmer](renders/step_up.png) | [Deksel in twee kleuren](print/deksel_blauw_wit.3mf) |
|:---:|:---:|:---:|
| ![Bak met de acht insertposities](renders/bak.png) | ![Uitsparing onder de step-up](renders/step_up.png) | ![Deksel met witte druppel](renders/deksel.png) |

1. Pas de [proefstukken](print/proefstukken/) en print op ware grootte. Plaats de buitenzijde van het deksel op de plaat. Kies blauw voor de basis en wit voor de inleg. Er is ook een [eenkleurig deksel](print/deksel_eenkleur.stl).
2. Breng de acht inserts recht aan in de boringen van **Ø 4,0 mm en 7 mm diep**. Laat ze afkoelen. Bevestig de gaatjesprint op de twee steunen bij rij 3 en 15. Houd de koppen vrij van soldeerpads.
3. Steek de binders onder de bedjes. De C3 past in 23 × 19,2 mm met USB naar de opening. De step-up rust op twee rails in 38 × 18,2 mm. De vrije ruimte van 34 × 15 × 6 mm onder de print vangt de pinnetjes van de trimmer op.
4. Voer de kabel door het gat van Ø 8,2 mm. Daarin zit al 0,3 mm printcorrectie. Zet de [kabelklem](print/klem.stl) om de buitenmantel. De gesloten groef is 7,1 mm hoog. Draai links en rechts gelijkmatig aan en houd een eventueel ontluchtingskanaal open.
5. Controleer of de USB-stekker vrij past. Sluit het deksel en bevestig de lipjes via de gaten van Ø 4,8 mm op **94 mm hartafstand**. De totale breedte met lipjes is 110 mm. De boormal staat op pagina 4 van de handleiding.

Pas de maatvoering aan in [sensor.scad](cad/sensor.scad) en controleer ook het [tweekleurige deksel](cad/deksel_blauw_wit.scad) als de buitenmaten veranderen. Exporteer elk onderdeel afzonderlijk na renderen met F6.

## Software en controle

[Broncode](main/) · [Firmware](firmware/) · [Installatie en ijking](../docs/installatie.md) · [Droogtest](../tests/sensor_usb/README.md) · [ESP-NOW-proef](../tests/espnow/README.md)

De C3 neemt 50 groepen van 32 ADC-conversies over 400 ms. Hij stelt het nulpunt bij het opstarten nooit automatisch bij. Zo kan het systeem ook starten met de sonde onder water.
