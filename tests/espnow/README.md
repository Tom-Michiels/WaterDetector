[WaterDetector](../../README.md) / [Testoverzicht](../../docs/controle.md)

# ESP-NOW met de droge TL-136

**Beide borden zijn geflasht en de verbinding herstelde na een onderbreking.** Bij de USB-opstelling ontving de gateway 239 van 240 meetberichten in twee controleperiodes van één minuut. Alle teruggevonden spanningen kwamen tot op de microvolt overeen met de TX-log van de C3. De sensor lag droog. Deze proef testte de werkbankopstelling. Daarna volgde de [ijking met water](../ijking_cm/README.md).

## Gemeten op de borden

| Controle | Resultaat |
| --- | --- |
| C3 naar S3 vóór de onderbreking | 120 van 120, volgnummers 104 t/m 223 |
| C3 naar S3 na de herstart | 119 van 120, volgnummers 0 t/m 119. Volgnummer 44 ontbreekt in de S3-log. |
| Langste tijd tussen verwerkte berichten binnen de twee meetreeksen | 0,96 s |
| S3 naar C3 | De teller voor ontvangen bakens liep van 1 naar 86 en na de herstart van 0 naar 85. De C3 bleef op kanaal 1. |
| Signaalsterkte aan de S3 | Gemiddeld −80,7 dBm, van −96 tot −75 dBm |
| Spanning op de C3 | Gemiddeld 151,925 mV, van 149,305 tot 154,209 mV |
| Peil op de S3 | 0 tot 0,2 cm met de toenmalige voorlopige ijking |
| Storingen bij normale communicatie | Geen ADC- of stroomfout, geen stijgingsmelding en geen hoogwateralarm |

De [meetgegevens](berichten.csv) koppelen de USB-logs aan elkaar op basis van de testfase en het volgnummer. De borden hielden elk hun eigen tijd in milliseconden bij. De teller voor bakens is cumulatief sinds de start van de C3. De S3 logt de laatst verwerkte waarde vanuit de taak voor de uitgangen. Een ontbrekend nummer bewijst op zichzelf niet waar het bericht verloren ging. Lege velden betekenen dat de gateway voor dat nummer geen waarde logde. Status 4 betekent geldige meting en 0 betekent offline.

## Onderbreking en herstel

De C3 werd via USB ongeveer acht seconden in de opstartmodus gehouden. De gateway bleef aan. Tussen het sluiten van de eerste C3-monitor en de onderbreking ontving de S3 nog twee berichten, 224 en 225. De [gatewaylog](onderbreking.txt) laat zien dat de S3 5,04 seconden na het laatste verwerkte bericht offline meldde. De offline-regel toont het vorige pakket met status 0. De webpagina verbergt dan het peil. Na de herstart verwerkte de S3 meteen het eerste nieuwe bericht met volgnummer 0 en keerde hij terug naar status 4. De offline-status duurde 4,80 seconden. De S3 hoefde niet te herstarten.

## Andere versies

Deze proef gebruikte ESP-IDF 5.4.2 en esptool 4.11.0. De droogtest dateert van vóór de [tweepuntsijking](../ijking_cm/README.md). De ruwe spanningen in de meetgegevens zijn bewaard. Gebruik voor een nieuwe installatie de [actuele firmware en controlesommen](../../docs/installatie.md). Herhaal de ontvangstproef met de sensor en gateway op hun definitieve plek.
