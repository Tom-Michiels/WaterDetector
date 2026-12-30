# Droogtest van de meetmodule

Dit verslag beschrijft de eerdere RAM-test. Inmiddels zijn beide borden geflasht en is de [draadloze verbinding getest](../espnow/README.md).

**De ESP32-C3 ontvangt een signaal op GPIO3. De huidige meetmethode geeft bij een droge, aangesloten TL-136 geregeld een storingsstatus.** De proef liep via USB op een ESP32-C3 rev. 0.4. De sonde lag volgens de gebruiker in de lucht.

## Resultaten

De C3 gebruikte ADC1, kanaal 3, 6 dB en de kalibratie van ESP-IDF. De eerste test gebruikte rechtstreeks [level_adc.c](../../sensor_node/main/level_adc.c) en [water_level.h](../../common/water_level.h). Elke halve seconde evalueerde de C3 de spanning met de standaardinstellingen. Er traden geen ADC-leesfouten op.

| Meetreeks | Gemiddelde | Minimum – maximum | Onder 3,6 mA |
| --- | ---: | ---: | ---: |
| [Eerste minuut, bestaande meetcode](droog.csv) | 152,78 mV | 140,03 – 172,50 mV | 27 van 120 |
| [Tweede minuut, eerste meting van elk tijdvak](vergelijking.csv) | 151,30 mV | 130,81 – 174,72 mV | 35 van 120 |
| [Tweede minuut, gemiddelde over 400 ms](vergelijking.csv) | 152,58 mV | 149,73 – 154,82 mV | 0 van 120 |

Elke gewone meting is een gemiddelde van 32 ADC-waarden. In de tweede minuut nam de C3 per tijdvak 50 van die metingen, met telkens 8 ms tussen de startmomenten. De laatste twee rijen vergelijken dus dezelfde tijdvakken. De standaardafwijking daalde van 6,88 naar 0,99 mV. De ondergrens bleef gelijk. Dit zijn beoordelingen van de meetwaarden door de software. Er zijn geen alarmmeldingen op de gateway geteld.

Het schema geeft bij 4 mA ongeveer 163,91 mV op GPIO3. Het gemiddelde van 152,58 mV komt met de nominale weerstanden overeen met **3,72 mA**. Dat is een berekende stroom. De ESP meet alleen de ingangsspanning. De marge boven de foutgrens van circa 147,5 mV is klein. Geen enkele meting uit de eerste minuut gaf een hoogwateralarm.

## Aanvullende controles

- De [vergelijking van vier meetbereiken](meetbereiken.csv) gaf bij 0, 2,5, 6 en 12 dB respectievelijk 154,02, 151,27, 152,79 en 149,03 mV gemiddeld. Andere ADC-instellingen verklaren de volledige afwijking niet. Dit is geen onafhankelijke spanningsmeting.
- Bij [10.000 losse metingen op 1 kHz](snel.csv) was het gemiddelde 152,98 mV en de standaardafwijking 37,15 mV. Dit zijn losse ADC-waarden in mV. In de andere bestanden staan de spanningen in µV.

## Controle met de multimeter

De gebruiker heeft na de USB-test de volgende spanningen ten opzichte van massa gemeld bij een droge sonde.

| Meetpunt | Multimeter | Nominaal volgens het [schema](../../Waterpeil_V3/Schema_en_montage_V3.pdf) |
| --- | ---: | ---: |
| Uitgang step-up | 23,8 V | 24 V |
| Sensorretour M | 1,7 V | 1,803 V bij 4 mA |
| GPIO3 | 158 mV | 163,91 mV bij 4 mA |

De voeding ligt 0,8% onder de ingestelde doelwaarde. Met de nominale spanningsdeler van 10 kΩ en 1 kΩ hoort bij 158 mV op GPIO3 een spanning van 1,738 V op M. Afgerond op één decimaal is dat 1,7 V. De twee metingen passen dus bij de verhouding van de deler.

Bij de nominale weerstandswaarden komt 158 mV overeen met een geschatte lusstroom van 3,86 mA. De multimeter geeft op GPIO3 circa 5,91 mV minder aan dan de nominale spanning bij 4 mA. De eerdere ESP32-meting van 152,58 mV ligt nog 5,42 mV lager. De metingen zijn niet gelijktijdig gedaan en de werkelijke weerstandswaarden zijn onbekend. De oorzaak en de precieze stroom zijn hiermee niet vastgesteld.

**Controle op de opgeslagen gegevens.** Zelfs als we als proef 5,417 mV bij elke korte meting optellen, vallen in de eerste minuut nog 2 van 120 waarden onder de foutgrens en in de tweede minuut 10 van 120. Dit is een rekenproef. Er is geen vaste correctie ingesteld. De gemiddelden over 400 ms gaven in de tweede minuut zonder correctie 0 van 120 onderschrijdingen.

Laat de step-up voorlopig op de huidige instelling. Controleer bij de montage de gemeenschappelijke massa en de 100 nF tussen GPIO3 en massa. Voor de kalibratie zijn een stabiele droge meting en een tweede meting bij een bekende waterhoogte nodig, beide met dezelfde meetmethode. De reactie op waterdruk, de invloed van de ingeschakelde radio en de verbinding met de gateway zijn nog niet getest.

## Herhalen

De C3 meldde vooraf bij het opstarten `invalid header: 0xffffffff`. De test draaide alleen in RAM. De flash, de kalibratie-instellingen en de projectfirmware zijn ongewijzigd. De test start het gekozen bord opnieuw op. Kies de USB-poort van de C3. Bij deze proef was dat `/dev/cu.usbmodem1101`. Voer dit uit vanuit de projectmap met ESP-IDF 5.4.2 en esptool 4.11.0.

```sh
source ~/esp/esp-idf/export.sh
python -m serial.tools.list_ports -v
python tests/sensor_usb/ram/test_usb.py compare --port /dev/cu.usbmodem1101
```

Kies `original`, `compare`, `attenuation` of `fast`. Met `--build-only` in plaats van `--port …` bouw je de test zonder het bord te benaderen. De regels met `DRY` en een volgnummer hebben dezelfde kolomvolgorde als de bijbehorende CSV. De snelle test stuurt steeds het startnummer en twintig opeenvolgende waarden in mV.
