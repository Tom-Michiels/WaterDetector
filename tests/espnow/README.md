# ESP-NOW met de droge TL-136

**Beide borden zijn geflasht en de verbinding herstelde na een onderbreking.** Bij de USB-opstelling ontving de gateway 239 van 240 meetberichten in twee controleperiodes van één minuut. Alle teruggevonden spanningen kwamen tot op de microvolt overeen met de TX-log van de C3. De sensor lag droog. Het radiobereik op de uiteindelijke plaats en de kalibratie in water zijn nog niet getest.

## Gemeten op de borden

| Controle | Resultaat |
| --- | --- |
| C3 naar S3 vóór de onderbreking | 120 van 120, volgnummers 104 t/m 223 |
| C3 naar S3 na de herstart | 119 van 120, volgnummers 0 t/m 119. Volgnummer 44 ontbreekt in de S3-log. |
| Langste tijd tussen verwerkte berichten binnen de twee meetreeksen | 0,96 s |
| S3 naar C3 | De teller voor ontvangen bakens liep van 1 naar 86 en na de herstart van 0 naar 85. De C3 bleef op kanaal 1. |
| Signaalsterkte aan de S3 | Gemiddeld −80,7 dBm, van −96 tot −75 dBm |
| Spanning op de C3 | Gemiddeld 151,925 mV, van 149,305 tot 154,209 mV |
| Peil op de S3 | 0 tot 2 mm bij het ingestelde meetbereik van 1 m |
| Storingen bij normale communicatie | Geen ADC- of stroomfout, geen stijgingsmelding en geen hoogwateralarm |

De [meetgegevens](berichten.csv) koppelen de USB-logs aan elkaar op basis van de testfase en het volgnummer. De borden hielden elk hun eigen tijd in milliseconden bij. De teller voor bakens is cumulatief sinds de start van de C3. De S3 logt de laatst verwerkte waarde vanuit de taak voor de uitgangen. Een ontbrekend nummer bewijst op zichzelf niet waar het bericht verloren ging. Lege velden betekenen dat de gateway voor dat nummer geen waarde logde. Status 4 betekent geldige meting en 0 betekent offline.

## Onderbreking en herstel

De C3 werd via USB ongeveer acht seconden in de opstartmodus gehouden. De gateway bleef aan. Tussen het sluiten van de eerste C3-monitor en de onderbreking ontving de S3 nog twee berichten, 224 en 225. De [gatewaylog](onderbreking.txt) laat zien dat de S3 5,04 seconden na het laatste verwerkte bericht offline meldde. De offline-regel toont het vorige pakket met status 0. De webpagina verbergt dan het peil. Na de herstart verwerkte de S3 meteen het eerste nieuwe bericht met volgnummer 0 en keerde hij terug naar status 4. De offline-status duurde 4,80 seconden. De S3 hoefde niet te herstarten.

## Firmware en kalibratie

ESP-IDF 5.4.2 en esptool 4.11.0. Vooraf zijn de chips gecontroleerd en de twee volledige flashgeheugens uitgelezen. Esptool heeft op elk bord de bootloader, de partitietabel en de toepassing na het schrijven geverifieerd. De [controlesommen](firmware.sha256) horen bij de oorspronkelijke droogtest. De latere S3-versie met instelbare cm-grenzen heeft [nieuwe controlesommen](../ijking_cm/firmware.sha256) voor de bestanden onder [Firmware](../../Firmware/). Controleer vanuit de projectmap met `shasum -a 256 -c tests/ijking_cm/firmware.sha256`.

De C3 verstuurt elke halve seconde het gemiddelde van 50 groepen van 32 conversies over 400 ms. De gebruiker bevestigde dat de 100 nF op GPIO3 is gemonteerd. Het [droge nulpunt](../sensor_usb/README.md) is vast ingesteld op 152,583 mV. De S3 gebruikt een voorlopige bovengrens van 808,206 mV op basis van de nominale helling. De elektrische foutgrenzen van 3,6 en 21 mA gebruiken de nominale weerstandswaarden en zijn onafhankelijk van de peilkalibratie.

De webfunctie voor een tweede ijkpunt op bekende diepte is getest met gesimuleerde gegevens. Zie [kalibratie in water](../../README.md#kalibreren-bij-een-bekende-waterhoogte). De S3 startte zijn instelnetwerk op 192.168.4.1. Voor deze proef is geen thuisnetwerk ingesteld. Herhaal de ontvangstproef met de sensor en gateway op hun definitieve plek.
