[WaterDetector](../README.md) / **Tests en alarmen** · [Installatie](installatie.md)

# Alarmgedrag en testresultaten

De [sensor](../sensor/main/) verstuurt de ruwe meting. De [gateway](../gateway/main/) past de ijking en alarmgrenzen toe. Hij stuurt ook de leds, de luidspreker en de webpagina aan.

## Wanneer meldt de gateway een probleem?

| Gebeurtenis | Gedrag |
|---|---|
| Geldig peil, geen storing | Groen brandt continu. Druk op de knop om de status te horen. |
| Vanaf 15 cm | Rood knippert. De stem waarschuwt meteen en elke volgende minuut. Het alarm stopt bij 10 cm of lager. Beide grenzen zijn instelbaar. |
| Snel stijgend water | Standaard uit. Na inschakelen volgt een alarm vanaf 1 cm stijging in 30 seconden. Bij hoogstens 0,3 cm stijging stopt het. De eerste vergelijking van twee gemiddelden van vijf seconden vraagt circa 35 seconden. |
| Onder 3,6 mA | De laatste geldige hoogte en een bestaand hoogwateralarm blijven tijdens de wachttijd behouden. De webpagina markeert de laatste geldige meting. |
| Minstens 3 seconden aaneengesloten onder 3,6 mA | De eerste bevestigende meting activeert de storing. Eén geldige meting beëindigt die. |
| ADC-fout of meer dan 21 mA | Direct een meetfout. Controleer de bedrading en voeding. |
| Meer dan 5 seconden zonder ESP-NOW | De sensor is offline. Controleer eerst de C3 en het bereik. |
| Uitval van geconfigureerde thuiswifi | Meteen opnieuw verbinden. Na 60 seconden volgt een waarschuwing. Meetfouten en wateralarmen hebben voorrang. |
| Browser bereikt gateway niet | De pagina markeert verouderde gegevens. Na 60 seconden verdwijnt een gewone oude meting. Een al actief hoogwateralarm blijft zichtbaar, met de tijd van de laatste update. |

Bij storingen knippert de rode led. De knop spreekt de oorzaak uit. Automatische herhaling geldt alleen voor wateralarmen. De knop schakelt de bewaking niet uit.

## Wat is fysiek getest?

De werkbankproeven gebeurden vóór de herindeling van de broncode. De nieuwe binaries zijn opnieuw gebouwd en nog niet op de borden getest.

| Proef | Resultaat |
|---|---|
| [Gateway via USB](../tests/gateway_usb/README.md) | Knop, beide leds en gesproken melding zijn op de gesoldeerde S3 bevestigd. |
| [Droge sensor via USB](../tests/sensor_usb/README.md) | De spreiding nam af bij middelen over 400 ms. De droge spanning ligt dicht bij de elektrische ondergrens. |
| [Draadloze verbinding](../tests/espnow/README.md) | 239 van 240 berichten teruggevonden. Offline na 5,04 seconden, herstel bij het eerste ontvangen pakket na de herstart. |
| [IJking met water](../tests/ijking_cm/README.md) | 67 aflezingen bij 20 cm, gemiddeld 19,98 cm. Het alarm stopte bij het uitnemen. |
| Werkbank met thuiswifi | In een steekproef van 75 geldige webstatussen was de mediaan −97 dBm voor thuiswifi en −66 dBm voor ESP-NOW. De optie voor snel stijgend water is via de pagina in beide standen gecontroleerd en daarna uitgezet. |

Een zwak thuiswifisignaal kan de webpagina en e-mail hinderen. Controleer onder **Meetgegevens en verbinding** beide signalen op de definitieve locatie. Test de twee alarmgrenzen met een meetlat en controleer ook een derde diepte. De waarde bij 100 cm is geëxtrapoleerd. Gebruik bij risico op schade een onafhankelijke waarschuwing.

## Wat is in software getest?

- De [peilberekening](../common/water_level.h) en [grensproef](../tests/test_centimeters.c) controleren de twee ijkpunten, de schaal van 0–100 cm en het schakelen op 15 en 10 cm.
- De [stroomcontrole](../common/level_filter.h) gebruikt de sensortijd. Herhaald lezen van één pakket telt de timer niet verder. Bij het [opnieuw verwerken](../tests/test_alarm_filter.c) van 562 droge pakketten blijven 51 van de 52 onderschrijdingen korter dan drie seconden. Alleen de lange dip geeft een melding.
- De [bediening](../common/gateway_logic.h) en [tests](../tests/test_gateway.c) bestrijken prioriteiten, knop, leds, herhaling, trendmeting en wifiwachttijd.
- De [ontvangsttest](../tests/monitor/gateway.c) gebruikt de echte [meetverwerking](../gateway/main/level_monitor.c) met nagebootste tijd, opslag en HTTP. Ook deelberichten, gewijzigde instellingen, herstart en uitval worden getest.
- De [browsertest](../tests/dashboard.cjs) controleert de weergave in cm, kalibratie, instelbare grenzen, afzonderlijke radio-indicatoren en verbindingsverlies op een gesimuleerde gateway.
- Beide projecten en de vijf tijdelijke USB-testprogramma’s zijn gebouwd met ESP-IDF 5.4.2. De S3-app met spraak en dashboard is 2.011.344 bytes groot. De app-partitie is 3 MiB.

## Herhalen vanuit de projectmap

Voer de logische tests met een C11-compiler uit. De projectcontrole gebruikt Python 3 en controleert interne koppelingen, grafische bestanden, de spraakbundel en de meegeleverde firmware.

```sh
./tests/test.sh
python3 tests/project.py
shasum -a 256 -c docs/firmware.sha256
```

Met Node.js, `playwright-core` en een lokale Chrome-installatie kun je het dashboard testen en de [voorbeeldafbeeldingen](voorbeelden.cjs) vernieuwen. Hieronder staat het standaardpad van Chrome op macOS. De test gebruikt gesimuleerde API-antwoorden.

```sh
export CHROME="/Applications/Google Chrome.app/Contents/MacOS/Google Chrome"
export NODE_PATH="$(npm root)"
node tests/dashboard.cjs
node docs/voorbeelden.cjs
python3 docs/peilproef.py
```

De [installatiegids](installatie.md) beschrijft de twee firmwarebuilds. Voor diagnostiek zonder flashen kun je de [gatewaytest](../tests/gateway_usb/README.md) of de [sensorproeven](../tests/sensor_usb/README.md) gebruiken. Met `--build-only` blijven de aangesloten borden ongemoeid.

## Projectindeling

Oudere versies deelden code tussen een C3-ontvanger met zoemer en de S3 met spraak. De huidige gateway is uitsluitend de S3. De [oude versie](https://github.com/Tom-Michiels/WaterDetector/tree/9243b30a0869e06bc79e76ce31662ee2fe852e9a) blijft beschikbaar in de geschiedenis. Voor bestaande clients zijn oudere veldnamen in de status-API en het opslagformaat behouden. Nieuwe toepassingen lezen `level_mm` en delen door tien voor centimeter. Gebruik `trip_cm` en `reset_cm` voor de alarmgrenzen.

De [pdf-generator](handleiding.py) gebruikt de SVG-schema’s, de CAD-renders en de voorbeelden in deze map. Installeer ReportLab, Pillow, pypdf en het programma `rsvg-convert` van librsvg. Voer vervolgens `python3 docs/handleiding.py` uit. De boormal is getekend in millimeters op liggend A4.
