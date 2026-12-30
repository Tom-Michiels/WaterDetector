[WaterDetector](../../README.md) / [Testoverzicht](../../docs/controle.md)

# IJking en controle met 20 cm water

**Op 20 cm gaf de gateway gemiddeld 20,0 cm aan.** Bij alle 67 gecontroleerde berichten na de ijking stond het hoogwateralarm aan. Na het uitnemen ging het uit. De droge meting komt soms onder de stroomgrens. Daarom is de ijking voorlopig.

![Peil met één ijking voor de hele proef](../../docs/peilproef.svg)

![Verloop van de spanning voor, tijdens en na de proef op 20 cm](verloop.svg)

## Instellingen op de gateway

| Referentie | Gemiddelde op GPIO3 | Onderbouwing |
| --- | ---: | --- |
| 0 cm | 152,380 mV | 100 droge metingen, pakket 7340–7439, standaardafwijking 0,89 mV |
| 20 cm | 223,204 mV | 120 metingen, pakket 7557–7676, standaardafwijking 1,49 mV |
| 100 cm | 506,500 mV | Lineair berekend uit de eerste twee punten |

De eerste 20 seconden na het onderdompelen zijn overgeslagen. De helling is (223,204 − 152,380) / 20 = 3,5412 mV per cm. Het meetpunt van de sonde bepaalt de diepte. De schaal loopt van 0 tot 100 cm. Het bereik boven 20 cm is nog niet fysiek gecontroleerd.

De S3 heeft via de instellingen-API de waarden `empty_uv=152380`, `full_uv=506500`, `span_cm=100`, `trip_cm=15` en `reset_cm=10` in NVS opgeslagen. De status-API bevestigde alle waarden. De grenzen zijn aanpasbaar via **Hoogwateralarm en kalibratie**. Bij deze proef stond de afzonderlijke waarschuwing voor snel stijgend water nog aan. In de nieuwe firmware staat deze standaard uit. Voor deze herijking hoefde geen van beide borden nieuwe firmware te krijgen. De [huidige gatewayfirmware](../../common/water_level.h) gebruikt deze ijking ook bij een eerste start zonder opgeslagen instellingen.

## Controle met de twee ESP32’s

- **20 cm.** Pakketten 7684–7772 kwamen na het opslaan van de ijking. De 67 afgelezen gatewaywaarden liepen van 18,9 tot 20,9 cm, met een gemiddelde van 19,98 cm. Deze herhaling op de ijkdiepte geeft aan hoe de meting schommelt. De absolute nauwkeurigheid op andere diepten is nog onbekend.
- **Uitnemen.** Pakket 7773 gaf 7,5 cm aan met het hoogwateralarm uit. Pakket 7774 gaf 0 cm. Daarna is er geen nieuw hoogwateralarm of waarschuwing voor stijgend water gezien.
- **Eerste twee minuten na het uitnemen.** Het gemiddelde daalde naar 148,003 mV. Van 240 C3-metingen lagen er 82 onder de foutgrens. Van 183 afgelezen gatewayberichten gaven er 127 een geldig peil van 0 cm en 56 een melding van te lage stroom.
- **Korte dip.** In de pakketten 8085–8094 zakte de spanning gedurende ongeveer vijf seconden naar gemiddeld 113,168 mV, met een minimum van 110,815 mV. Er is met de sonde geschud om water te verwijderen. De dip kan daarmee samenhangen. Het precieze tijdstip van het schudden is onbekend. Deze dip telt niet mee voor de ijking.
- **Twee minuten na de dip.** In de pakketten 8096–8335 was de gemiddelde spanning 150,115 mV. Er waren 238 geldige C3-metingen en twee losse onderschrijdingen, elk één meetcyclus van een halve seconde. Van de 182 afgelezen gatewayberichten gaven er 180 een peil tussen 0 en 0,6 cm. De overige twee meldden een te lage stroom.

## Vergelijking met de multimeter

| Droge meting | Step-up | Sensorretour M | GPIO3 | Geschatte lusstroom |
| --- | ---: | ---: | ---: | ---: |
| Voor onderdompelen | 23,83 V | 1,713 V | 158 mV | 3,80 mA |
| Na uitnemen | — | 1,713 V | 157 mV | 3,80 mA |

Bij nominale weerstanden volgt de stroom uit de som van de stromen door 470 Ω en 10 kΩ. Voor de tweede meting is dat 1713 / 470 + (1713 − 157) / 10000 ≈ 3,80 mA. Dit zijn afzonderlijke aflezingen. Ze geven geen uitsluitsel over de stroom tijdens een korte dip.

De eerste droge C3-meting lag gemiddeld 5,6 mV lager dan de multimeter. Voor de ingestelde verzwakking van 6 dB vermeldt [Espressif in tabel 5-6](https://documentation.espressif.com/esp32-c3_datasheet_en.pdf#page=57) een totale fout van ±10 mV na kalibratie. Het verschil past daarbinnen. De metingen bewijzen geen vaste afwijking over het hele bereik.

De firmware schat de stroom uit GPIO3 en de nominale weerstanden. De ondergrens van 3,6 mA komt door de afronding in de firmware overeen met 147,495 mV. De bovengrens is 21 mA. Bij een stroomfout vervalt het peil en kan de gewone hoogwaterwaarschuwing geen geldige beslissing nemen. De elektrische grenzen zijn ongewijzigd.

## Controle en volgende proef

De [eerdere proef](meetpunten.csv) leverde 192,012 mV op 20 cm en 129,226 mV na het uitnemen op. De laatste waarde is te vroeg als nulpunt gebruikt en ligt onder de foutgrens. Daarmee leek een droge sonde bij 152,380 mV nog 7,4 cm water te meten. Het nieuwe droge ijkpunt ligt dicht bij de [oorspronkelijke meting](../sensor_usb/vergelijking.csv) van 152,583 mV.

In de [nieuwe meetreeks](herijking.csv) komen bij alle 786 pakketten die zowel via USB als via de gateway zijn vastgelegd de spanningen overeen. Het ophalen van de webstatus bemonstert een deel van de berichten. Een leeg gatewayveld betekent dat het volgnummer niet apart via de API is vastgelegd. De C3-status 4 staat voor geldig en 2 voor te lage stroom. Vóór pakket 7684 gebruikte de S3 nog de vorige ijking.

De softwaretest controleerde de nieuwe ijking in stappen van één millimeter over 0–100 cm en de omschakeling bij 15 en 10 cm. De [regressietest](../test_centimeters.c) controleert ook drie gemeten waarden tijdens het uitnemen. Voer de tests uit met `./tests/test.sh` vanuit de projectmap.

Controleer bij de volgende proef het droge signaal met de sonde in haar vaste positie. Laat het water vervolgens langzaam stijgen tot voorbij 15 cm en zakken tot onder 10 cm. Vergelijk het peil op de pagina met een meetlat bij elke omschakeling. Doe dit ook op een andere bekende hoogte dan 20 cm. Zolang de stroommeldingen terugkomen en de grenshoogten nog niet fysiek zijn getest, is dit prototype ongeschikt als enige waarschuwing voor wateroverlast.


## Herhaling van de test met de nieuwe firmwarelogica

De meetreeks hierboven is opgenomen vóór de invoering van de wachttijd. De [automatische test](../test_alarm_filter.c) voert dezelfde 562 droge meetberichten van 7774 tot en met 8335 opnieuw door de [stroomcontrole](../../common/level_filter.h), met 500 ms per bericht. Van de 52 periodes onder de stroomgrens zijn er 51 korter dan drie seconden. Alleen de langere dip leidt tot een melding, bij pakket 8091. Pakket 8096 herstelt de normale toestand. Dit is een herberekening met de bestaande meetgegevens.

Zie [softwarecontrole](../../docs/controle.md) en de [actuele controlesommen](../../docs/firmware.sha256) voor de meegeleverde firmware.
