[WaterDetector](../../README.md) / [Testoverzicht](../../docs/controle.md)

# USB-test van de gateway

Dit verslag beschrijft de eerdere RAM-test. Inmiddels zijn beide borden geflasht en is de [draadloze verbinding getest](../espnow/README.md).

**Geslaagd op de gesoldeerde ESP32-S3.** De gebruiker zag beide leds werken en hoorde de Nederlandse spraakmelding via de luidspreker. De [meetlog](meting.txt) loopt van de start van de test tot na het loslaten van de knop. De tijden na `DIAG` zijn milliseconden vanaf de start.

| Onderdeel | Waarneming |
| --- | --- |
| Knop op GPIO7 | Ingedrukt na 22.681 ms en losgelaten na 26.596 ms. In die 3,915 seconden startte de melding precies één keer. |
| Groen op GPIO8, rood op GPIO9 | Eerst twee seconden groen, daarna drie rode flitsen van elk een halve seconde. Beide leds zijn actief laag. De teruggelezen pinniveaus kwamen telkens overeen met de aansturing. |
| I²S op GPIO4, GPIO5 en GPIO6 | Tijdens de spraak mat de S3 intern een bitklok van circa 512 kHz, een woordklok van 16 kHz en pulsen op de datalijn. Alle 61.120 frames van `00_normaal.wav` zijn verzonden. De test gebruikte 18% van de oorspronkelijke signaalamplitude. |

Voor de test meldde de opstartcode `invalid header: 0xffffffff`. Er startte geen geldige firmware uit de flash. De test draaide alleen in RAM en schreef niets naar de flash. Na een reset of stroomonderbreking verdwijnt de test. De [gatewayfirmware](../../gateway/firmware/) is later afzonderlijk geïnstalleerd. De huidige build is beschreven in de [installatiegids](../../docs/installatie.md).

De verbinding met de watersensor, het alarm bij stijgend water en de hoorbaarheid op de uiteindelijke plaats in de slaapkamer vallen buiten deze proef.

## Herhalen via USB

Gebruik ESP-IDF 5.4.2 met esptool 4.11.0. Voer dit uit vanuit de hoofdmap van WaterDetector. Pas de poort aan als de Mac een ander nummer toewijst. De test herstart de aangesloten S3 en onderbreekt daarmee een eventueel draaiende toepassing.

```sh
source ~/esp/esp-idf/export.sh
python tests/gateway_usb/test_usb.py --port /dev/cu.usbmodem101
```

Wacht op de twee zachte testtonen en de eerste volledige lichtreeks. Druk dan de knop in en laat hem weer los. Controleer of de spraak klinkt en beide leds opnieuw oplichten. Sluit de seriële monitor met Ctrl+C. Een reset beëindigt de RAM-test.

Met `python tests/gateway_usb/test_usb.py --build-only` bouw je de test zonder verbinding met het bord.
