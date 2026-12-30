# WaterDetector voor de TL-136

Een **ESP32-C3** meet het waterpeil met een TL-136. Via ESP-NOW stuurt hij de meting naar een **ESP32-S3** in de slaapkamer. Die toont het peil op een lokale webpagina, bedient twee leds en spreekt bij hoog water elke minuut een Nederlandstalige melding uit. Met de knop hoor je de actuele status.

| Meetmodule met kabelklem | Slaapkamerstation |
|:---:|:---:|
| ![Open meetmodule](Waterpeil_V3/Waterpeil_open_V3.png) | ![Gesloten gateway](Slaapkamer_S3/Gateway_dicht.png) |

[Schema meetmodule](Waterpeil_V3/Schema_en_montage_V3.pdf) · [Schema gateway](Slaapkamer_S3/Aansluitschema.svg) · [Printplaat voor Bambu Studio](WaterDetector_printplaat.3mf) · [Softwarecontrole en testresultaten](docs/Review.md)

> **Prototype.** Controleer de ijking, de alarmhoogten en de verbinding op de uiteindelijke plaats. Zorg voor een onafhankelijke waarschuwing als water schade kan veroorzaken.

## Projectbestanden

| Onderdeel | Broncode | Bouwbestanden |
|---|---|---|
| Meetmodule, ESP32-C3 | [sensor_node](sensor_node/main) | [Schema en montage](Waterpeil_V3/Schema_en_montage_V3.pdf) · [OpenSCAD](Waterpeil_V3/Waterpeil_V3.scad) · [STL](Waterpeil_V3/STL/) · [Blauw-wit deksel (3MF)](Waterpeil_V3/Deksel_blauw_wit/Deksel_blauw_wit.3mf) |
| Slaapkamerstation, ESP32-S3 Mini | [bedroom_node](bedroom_node/) · [Bediening](gateway_node/main/bedroom.c) | [Montage](Slaapkamer_S3/README.md) · [Schema](Slaapkamer_S3/Aansluitschema.svg) · [OpenSCAD](Slaapkamer_S3/Slaapkamer.scad) · [STL](Slaapkamer_S3/STL/) · [Blauw-wit front (3MF)](Slaapkamer_S3/STL/Front_blauw_wit.3mf) |
| Alternatieve gateway, ESP32-C3 | [gateway_node](gateway_node/main/gateway_main_v2.c) | ESP-NOW-led op GPIO4, wifi-led op GPIO3, alarm-led op GPIO5 en zoemer op GPIO6 |
| Gedeelde onderdelen | [Meetlogica](common/water_level.h) · [Trendanalyse](common/bedroom_logic.h) · [Dashboard](gateway_node/main/index.html) | [Voorgebouwde firmware](Firmware/) · [Tests](tests/) |

[Meetmodule dicht](Waterpeil_V3/Waterpeil_dicht_V3.png) · [Binnenkant van de gateway](Slaapkamer_S3/Binnenkant.png) · [Spraakvoorbeelden](Slaapkamer_S3/Meldingen.mp3)

De twee ledmodules met ingebouwde weerstand delen de 3V3-pin. Groen gaat met de min naar GPIO8 en rood met de min naar GPIO9. De bijgeleverde S3-firmware schakelt de leds actief laag.

Kies één gateway. De S3 ondersteunt spraak en de alternatieve C3 gebruikt een zoemer. Beide verwachten berichten met de gemeten spanning. Oude firmware voor een binaire watersensor gebruikt een ander pakketformaat.

## 1. De sensor aansluiten

Volg het [V3-schema](Waterpeil_V3/Schema_en_montage_V3.pdf) en controleer de uitvoering op het typeplaatje. De [TL-136 uit de bestelling](https://www.amazon.de/dp/B089M4RZ45) gebruikt een 4–20 mA-aansluiting. De webpagina van de slaapkamer toont 0 tot 100 cm. Deze weergaveschaal staat los van het nominale bereik op het typeplaatje.

- De C3 gebruikt **GPIO3, ADC1 kanaal 3, 6 dB**, met 50 groepen van 32 gekalibreerde conversies over 400 ms. Elke 500 ms verstuurt de C3 het gemiddelde. Een leesfout maakt het hele bericht ongeldig. De oude binaire ingang op GPIO10 wordt niet gebruikt.
- Stel de step-up eerst los af op 24 V. De sensorretour M gaat via 470 Ω / 0,5 W naar massa en via 10 kΩ naar GPIO3. Van GPIO3 naar massa komen 1 kΩ en 100 nF parallel. Gebruik 1%-weerstanden en een gemeenschappelijke massa. Er zijn geen diodes nodig voor dit schema.
- **Verbind M of 24 V nooit rechtstreeks met de ESP.** Controleer spanningsloos de aansluitingen en meet de spanning van de deler voordat je GPIO3 aansluit. Voed de sensor en de ESP samen. Alleen het sensorkastje bevat 24 V. Het slaapkamerstation werkt op 5 V.
- Nominaal komen 4, 12 en 20 mA overeen met ongeveer 163,91, 491,72 en 819,53 mV. De firmware telt de belasting van de spanningsdeler mee. De berekende stroom is een schatting uit de spanning. De stroomcontrole blijft onafhankelijk van de peilkalibratie.
- Via de USB-monitor van de C3 zie je de spanning in µV, de geschatte stroom in µA, het kanaal, het volgnummer en het aantal ontvangen gatewaybakens. De gateway past de opgeslagen kalibratie toe. De gateway meldt te lage stroom zodra de metingen minstens drie seconden onder 3,6 mA blijven. Een waarde vanaf 3,6 mA stopt de wachttijd. Boven 21 mA en bij een ADC-fout verschijnt de storing meteen. Na meer dan vijf seconden zonder bericht meldt de gateway dat de meetmodule offline is.

Voor een tweekleurige uitvoering print je de [bak](Waterpeil_V3/STL/bak.stl) en de [kabelklem](Waterpeil_V3/STL/klem.stl) met het [nieuwe 3MF-deksel](Waterpeil_V3/Deksel_blauw_wit/README.md). De oude printset en `STL/deksel.stl` bevatten de gegraveerde eenkleurige uitvoering. De M3-insertboringen in de bak zijn Ø 4,0 mm.

## 2. Firmware installeren

De sensor en de slaapkamergateway zijn gebouwd met ESP-IDF 5.4.2 en via USB geflasht. De mappen `Firmware/sensor_node` en `Firmware/bedroom_node` bevatten de geïnstalleerde versies. De losse C3-gateway is een alternatieve build zonder spraak. Alleen de S3-ontvanger is met de nieuwe meldingen op de hardware getest. De commando’s hieronder overschrijven de firmware van het gekozen bord. Maak eerst een reservekopie als je de bestaande toepassing wilt behouden. Gebruik het juiste bord en pas de seriële poort aan. Sluit voor de duidelijkheid één bord tegelijk aan.

### Bouwen uit de broncode

Voer dit uit in de hoofdmap van WaterDetector. De nieuwe buildmappen houden de oudere builds apart.

```bash
source ~/esp/esp-idf/export.sh
python -m serial.tools.list_ports -v
idf.py -C sensor_node -B "$PWD/sensor_node/build-peil" -DIDF_TARGET=esp32c3 build
idf.py -C bedroom_node -B "$PWD/bedroom_node/build-peil" -DIDF_TARGET=esp32s3 build
```

Installeer op het juiste bord met bijvoorbeeld de volgende commando’s. Vervang de poortnamen door die uit de lijst. Sluit een actieve monitor af met Ctrl+].

```bash
idf.py -C sensor_node -B "$PWD/sensor_node/build-peil" -p /dev/cu.usbmodemSENSOR flash monitor
idf.py -C bedroom_node -B "$PWD/bedroom_node/build-peil" -p /dev/cu.usbmodemSLAAPKAMER flash monitor
```

Voor de alternatieve C3-gateway is het bouwcommando `idf.py -C gateway_node -B "$PWD/gateway_node/build-peil" -DIDF_TARGET=esp32c3 build`. Beide gateways delen de broncode in `gateway_node/main`. Alleen het S3-doel neemt de I²S-driver en de audio op. De gateway gebruikt compilatie met optimalisatie voor grootte. De flashindeling van de S3 voorziet één app van 3 MiB op een bord met 4 MiB flash, zonder OTA. PSRAM is niet nodig.

### Of de meegeleverde firmware gebruiken

Activeer dezelfde ESP-IDF-omgeving. Kies de map onder `Firmware/` die bij het aangesloten bord hoort en voer het juiste commando uit vanuit die map. Laat de bootloader, de partitietabel, het appbestand en `flash_args` bij elkaar staan.

```bash
# Vanuit de hoofdmap van WaterDetector, telkens met het juiste bord aangesloten
(cd Firmware/sensor_node && python -m esptool --chip esp32c3 --port /dev/cu.usbmodemSENSOR write_flash @flash_args)
(cd Firmware/bedroom_node && python -m esptool --chip esp32s3 --port /dev/cu.usbmodemSLAAPKAMER write_flash @flash_args)
```

## 3. Webpagina en alarm

De sensor zoekt het radiokanaal via ESP-NOW-bakens van de gateway. Zonder opgeslagen thuisnetwerk start de gateway het netwerk `WaterGateway-Setup`. De gateway maakt bij de eerste installatie een eigen wachtwoord van 16 tekens en bewaart het in NVS.

1. Sluit de gateway aan via USB. Open de seriële monitor op 115200 baud en druk op RESET. Bij het starten van het instelnetwerk staat de code op de regel met **Instelcode**. Bewaar die code privé.
2. Verbind met `WaterGateway-Setup` en open [192.168.4.1](http://192.168.4.1/). Voeg een of meer 2,4GHz-netwerken toe.
3. Ga op je thuisnetwerk naar [water.local](http://water.local/) of het IP-adres van de gateway. Een reeds ingestelde gateway houdt de opgeslagen netwerken en ijking bij een normale update.

De gateway probeert het thuisnetwerk meteen te herstellen. Na **60 seconden** onafgebroken uitval volgt een wifiwaarschuwing en start het instelnetwerk opnieuw. Zonder ingesteld thuisnetwerk blijft die waarschuwing uit. Als de browser geen gegevens krijgt, markeert hij de laatste meting meteen als verouderd. Na 60 seconden meldt de pagina de uitval. Een bestaande alarmmelding blijft zichtbaar.

Onder **Meetgegevens en verbinding** staan de signaalsterkte van de sensor en die van de thuiswifi afzonderlijk. De meetmodule heeft geen internet nodig. Voor ESP-NOW geldt een aparte uitvalgrens van vijf seconden.

**Netwerk en e-mail.** Gebruik het dashboard alleen binnen een vertrouwd lokaal netwerk. Het gebruikt HTTP zonder aanmeldscherm. Stel geen poort naar internet open. De ESP-NOW-broadcast heeft geen versleuteling of koppeling aan één afzender. Laat één meetmodule actief binnen bereik. E-mail is optioneel. Gebruik voor SMTP met aanmelding een server met een vertrouwd certificaat en STARTTLS of TLS. De gateway synchroniseert hiervoor zo nodig de tijd via `pool.ntp.org`. Gebruik voor mail bij voorkeur een afzonderlijk app-wachtwoord. De webpagina verstuurt instellingen lokaal over HTTP.

### Alarm instellen in centimeters

![Instelvenster met alarm vanaf 15 cm en herstel bij 10 cm](docs/Alarm.png)

Open **Hoogwateralarm en kalibratie**. Vul bij **Alarm vanaf (cm)** de hoogte in waarop het hoogwateralarm moet starten en bij **Alarm uit bij (cm)** de lagere hoogte voor herstel. Kies **Instellingen opslaan**. De S3 bewaart de instellingen in NVS en gebruikt ze na een herstart. Een nieuwe installatie schakelt in bij 15 cm en uit bij 10 cm. Je kunt beide grenzen in stappen van één cm aanpassen. De schaal blijft 0 tot 100 cm. Onder **Meetgegevens en verbinding** vind je de spanning, de geschatte lusstroom en de radio-ontvangst.

**Ook waarschuwen bij snel stijgend water** staat standaard uit. Vink dit aan en kies **Instellingen opslaan** voor een extra waarschuwing bij minstens 1 cm stijging in 30 seconden. De S3 bewaart je keuze. Het hoogwateralarm werkt in beide standen. Zie de [bediening van de slaapkamer](Slaapkamer_S3/README.md).

Tijdens de eerste drie seconden met te lage stroom blijft het laatste geldige peil staan. Een actief hoogwateralarm blijft dan ook aan. De webpagina toont onder de meetgegevens de actuele stroom en spanning. De kalibratie en de berekening van de stijging slaan deze ongeldige meetpunten over. Bij de start zonder geldig peil staat er een streepje. Na bevestiging van een stroomfout vervalt het peil. Zie de [test met de eerdere metingen](tests/ijking_cm/README.md).

### Kalibreren bij een bekende waterhoogte

De geteste S3 bewaart voorlopig 152,380 mV voor 0 cm en 506,500 mV voor 100 cm. Het tweede getal is berekend uit de meting van 223,204 mV op 20 cm. Bij de [controle na het uitnemen](tests/ijking_cm/README.md) wisselde de gateway tussen 0 cm en een melding van te lage stroom. Deze proef ging vooraf aan de wachttijd van drie seconden. Controleer het droge signaal en de omschakelhoogten voordat je op het alarm vertrouwt.

1. Open **Hoogwateralarm en kalibratie** en dan **Sonde ijken voor 0 tot 100 cm**.
2. Gebruik voor een nieuw nulpunt alleen een droge sonde met een stabiel en geldig signaal. Vul 0 in bij **Bekende hoogte (cm)** en kies **IJkpunt meten**. De bestaande helling blijft behouden tot je het tweede punt meet.
3. Plaats de sonde op een bekende diepte. Meet vanaf het meetpunt van de sonde tot de waterspiegel. Vul de hoogte in cm in en kies **IJkpunt meten**. Houd de sonde stil. Het dashboard gebruikt tien verversingen en rekent de spanning bij 100 cm uit.
4. Controleer beide waarden en kies **Instellingen opslaan**. Controleer daarna het peil op een andere diepte. De S3 herijkt zichzelf nooit automatisch bij opstarten.

De webpagina gebruikt `level_mm`, `trip_cm` en `reset_cm` van `GET /api/status`. De oude procentvelden blijven voor bestaande API-clients beschikbaar. De webpagina verstuurt via `POST /api/level` de velden `empty_uv`, `full_uv`, `span_cm=100`, `trip_cm`, `reset_cm` en `rise_enabled` (0 of 1). Als een oudere client het laatste veld weglaat, blijft de keuze bewaard. De status bevat `rise_enabled` en `low_pending`. Tijdens de wachttijd is `low_pending` waar en geeft `sensor_status` de waarde `ok` bij een vastgehouden peil of `waiting` als er nog geen peil is.

## 4. Controle

Zie het [reviewrapport](docs/Review.md) voor de uitgevoerde controles en resterende beperkingen. Voer `./tests/test.sh` uit met een lokale C-compiler. Dit test onder meer de omzetting van spanning naar peil, foutgrenzen, pakketten, onderbrekingen, stijging, drukknop en minuutmelding. De knop, de beide leds en de spraakweergave van de gesoldeerde gateway zijn [via USB getest](tests/gateway_usb/README.md). De [eerste droogtest](tests/sensor_usb/README.md) liet te veel schommelingen zien. De geteste middeling over 400 ms draait nu op de C3. De [ESP-NOW-proef met beide borden](tests/espnow/README.md) beschrijft de ontvangen pakketten en de onderbrekingsproef. Controleer de nulpuntstabiliteit, de ijking op een andere diepte en de verbinding op de uiteindelijke plaats. Gebruik voor de proef eerst de kleine passtukken. Deze opstelling is een prototype en kan geen afwezigheid van water garanderen.

Technische referenties voor de meting zijn de [ADC-driver van Espressif](https://docs.espressif.com/projects/esp-idf/en/v5.4.2/esp32c3/api-reference/peripherals/adc_oneshot.html) en de [kalibratie van ADC1](https://docs.espressif.com/projects/esp-idf/en/v5.4.2/esp32c3/api-reference/peripherals/adc_calibration.html).
