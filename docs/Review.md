# Softwarecontrole van WaterDetector

De controle omvat de meetmodule, de S3- en C3-gateways, de gedeelde peilberekening, het dashboard, de spraakbestanden en de hulpprogramma’s voor de USB-tests. De geïnstalleerde combinatie bestaat uit een ESP32-C3 als meetmodule en een ESP32-S3 als gateway.

## Wat de gateway doet

| Gebeurtenis | Gedrag |
| --- | --- |
| Meetwaarde onder 3,6 mA | De gateway houdt de laatste geldige hoogte en een bestaand hoogwateralarm vast. Het dashboard toont de actuele stroom en geeft aan dat de hoogte van de laatste geldige meting komt. |
| Minstens 3 seconden onder 3,6 mA | De eerstvolgende bevestigende meting activeert de storing. De rode led knippert. De knop geeft uitleg. Eén geldige meting beëindigt de storing. |
| Hoog water | Alarm vanaf 15 cm en herstel bij 10 cm. Beide grenzen zijn instelbaar. De spraakmelding herhaalt elke minuut. |
| Snelle stijging | Standaard uit. Na inschakelen volgt een waarschuwing bij minstens 1 cm stijging in 30 seconden. |
| ADC-fout of meer dan 21 mA | Meteen een meetfout. |
| Meer dan 5 seconden zonder ESP-NOW | Meetmodule offline. |
| Onderbreking van thuiswifi | De gateway probeert opnieuw te verbinden. Na 60 seconden volgt een waarschuwing. Water en meetfouten hebben voorrang. |

## Belangrijkste wijzigingen

- [Meetgegevens](../gateway_node/main/level_monitor.c) gebruiken de tijdstempel van de sensor voor de [stroomvertraging](../common/level_filter.h). Herhaald lezen van één bericht kan geen fout bevestigen. Een herstart van de sensor of een verbroken verbinding wist de timer.
- [Wifi en instellingen](../gateway_node/main/gateway_main_v2.c) gebruiken een consistente kopie van de netwerklijst bij het opnieuw verbinden. Het eerste verbindingsverzoek start direct en de gateway geeft bij dezelfde netwerknaam voorrang aan een sterker signaal. De gateway meldt een mislukte opslag en houdt de actieve configuratie intact.
- De [formulierverwerking](../gateway_node/main/form_http.h) leest het volledige bericht en valideert veldlengtes, getallen en codering. De gateway houdt rekening met oudere clients zonder instelling voor stijgend water. De [pagina](../gateway_node/main/index.html) onderscheidt het radiosignaal van de sensor van dat van het thuisnetwerk.
- Het instelnetwerk heeft een eigen code per gateway. De code is lokaal zichtbaar via de seriële monitor wanneer het instelnetwerk start. Deel geen onbewerkte monitorlogs. SMTP-aanmelding vereist TLS. De firmware gebruikt de [certificaatbundel van Espressif](https://docs.espressif.com/projects/esp-idf/en/v5.4.2/esp32s3/api-reference/protocols/esp_crt_bundle.html), controleert de servernaam en geldigheidsduur en gebruikt indien nodig [SNTP](https://docs.espressif.com/projects/esp-idf/en/v5.4.2/esp32s3/api-reference/system/system_time.html) voor de klok.
- De S3 bewaart de netwerken, de ijking en de alarmgrenzen bij de update. De S3-app neemt 2.011.856 bytes van de 3 MiB-partitie in. Bij de alternatieve C3-gateway blijft 31.008 bytes vrij in de app-partitie van 1 MiB. Controleer de grootte opnieuw bij uitbreidingen.

## Uitgevoerde controles

| Onderdeel | Uitkomst |
| --- | --- |
| C-tests op de computer | Peil, hysteresegedrag, klok, prioriteiten, leds, knop, herhaling, formulieren en trend geslaagd. De losse logische tests zijn ook uitgevoerd met AddressSanitizer en UndefinedBehaviorSanitizer. |
| Gatewaytest met nagebootste tijd, NVS en HTTP | De echte ontvanger en instellingenhandler verwerken deelberichten, configuratiewijzigingen, sensorherstart en verbindingsuitval correct. |
| [Eerdere droogtest](../tests/ijking_cm/README.md) | Herberekening met 562 pakketten. Eén van de 52 dips duurt lang genoeg voor een stroommelding. |
| ESP-IDF 5.4.2 | De meetmodule, beide gatewayvarianten en vijf tijdelijke USB-testprogramma’s zijn gebouwd. De alternatieve C3-gateway is alleen gecompileerd. |
| Browser | Zowel brede als smalle weergave getest. De gesimuleerde verbindingsuitval behoudt een bestaand alarm en verbergt verouderde gegevens na de wachttijd als er geen alarm is. |
| Fysieke S3 met C3 | De geschreven app is via USB-JTAG geverifieerd. De instelling voor stijgend water is via de webpagina aan en uit gezet en in beide standen teruggelezen. De eindstand is uit. IJking en grenzen bleven behouden. |
| Radio op de werkbank | 75 afzonderlijke statusmetingen, alle 75 geldig. Mediaan thuiswifi −97 dBm en ESP-NOW −66 dBm. De hoogte lag tussen 0 en 0,4 cm. Dit is een steekproef van de webstatus. |

## Wat nog op de definitieve locatie moet worden gecontroleerd

Het thuiswifisignaal was zwak. Probeer de gateway dichter bij een toegangspunt en vergelijk beide signaalwaarden. Controleer tegelijk of de sensor bereikbaar blijft. De exacte omschakelhoogten van 15 en 10 cm en het meetbereik boven 20 cm vragen nog een fysieke proef. De test met snel stijgend water en de vertragingen gebruikte opgenomen gegevens en gesimuleerde tijd. Tijdens deze softwarecontrole is geen testmail verstuurd. De eerste installatie met een leeg geheugen is niet op de al ingestelde gateway doorlopen.

Het lokale dashboard gebruikt HTTP zonder gebruikersaanmelding. De ESP-NOW-verbinding gebruikt broadcast zonder koppeling aan één afzender. Gebruik een vertrouwd netwerk, één meetmodule binnen bereik en een onafhankelijke waarschuwing waar nodig.

## Herhalen vanuit de projectmap

~~~sh
./tests/test.sh
shasum -a 256 -c tests/ijking_cm/firmware.sha256
~~~

De [bouwinstructies](../README.md) beschrijven de drie doelen. Zie ook de [RAM-test voor de gateway](../tests/gateway_usb/README.md) en de [RAM-tests voor de sensor](../tests/sensor_usb/README.md). De optie `--build-only` bouwt zonder een bord te resetten.
