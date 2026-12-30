[WaterDetector](../README.md) / **Installatie en ijking** · [Sensor](../sensor/README.md) · [Gateway](../gateway/README.md) · [Testen](controle.md)

# Van losse printjes naar een werkend alarm

Gebruik eerst het [schema van de sensor](../sensor/schema.svg) en het [schema van de gateway](../gateway/schema.svg). Controleer de voedingen, de polariteit en de massa’s vóór je de printjes aansluit. Aan elk toestel zit één USB-C-kabel.

## 1. Kies het juiste bord

| Toestel | Chip | Project | Kant-en-klare firmware |
|---|---|---|---|
| Sensor bij de sonde | ESP32-C3 | [sensor](../sensor/) | [sensor/firmware](../sensor/firmware/) |
| Gateway in de slaapkamer | ESP32-S3 | [gateway](../gateway/) | [gateway/firmware](../gateway/firmware/) |

De meegeleverde bestanden zijn gebouwd met ESP-IDF 5.4.2 voor 4 MiB flash. Gebruik de volledige projectmap. De opdrachten hieronder zijn voor macOS of Linux en starten in de hoofdmap. Pas het pad naar ESP-IDF en de poortnamen aan. Sluit bij twijfel één bord tegelijk aan en vergelijk de lijst vóór en na het inpluggen.

```sh
source ~/esp/esp-idf/export.sh
python -m serial.tools.list_ports -v
export C3=/dev/cu.usbmodem1101
export S3=/dev/cu.usbmodem101
python -m esptool --port "$C3" chip_id
python -m esptool --port "$S3" chip_id
```

## 2. Installeer de software

Kies één van de twee methoden. Beide vervangen de toepassing en starten het bord opnieuw. Controleer eerst het chiptype. De opdrachten wissen het instellingengebied van deze projectindeling niet. Maak een back-up als er andere firmware of een andere partitietabel op het bord staat.

### Meegeleverde firmware

De controlesommen horen bij de bijgevoegde versies. Controleer of alle acht bestanden overeenkomen. Voer de schrijfopdrachten uit met esptool 4.11.0. Het bestand `flash_args` bevat de adressen voor bootloader, partitietabel en toepassing.

```sh
shasum -a 256 -c docs/firmware.sha256
(cd sensor/firmware && python -m esptool --chip esp32c3 --port "$C3" write_flash @flash_args)
(cd gateway/firmware && python -m esptool --chip esp32s3 --port "$S3" write_flash @flash_args)
```

### Zelf bouwen uit de broncode

De doelchip ligt vast per project. De eerste build haalt de benodigde componenten op. Dashboard en spraak zitten in de S3-toepassing. De app-partitie is 3 MiB groot. Bij een wijziging aan de audiobestanden moet je eerst de bundel opnieuw maken.

```sh
python3 gateway/pak_spraak.py
idf.py -C sensor build
idf.py -C gateway build
idf.py -C sensor -p "$C3" flash
idf.py -C gateway -p "$S3" flash
```

Zelfgebouwde bestanden staan in de twee `build`-mappen. De controlesommen in [firmware.sha256](firmware.sha256) horen alleen bij de meegeleverde binaries.

## 3. Verbind de gateway

1. Open op de S3 de seriële monitor met `python -m serial.tools.miniterm "$S3" 115200`. Druk op RESET. Sluit de monitor naderhand met Ctrl+].
2. Bij een nieuwe installatie start **WaterGateway-Setup**. De monitor toont bij het starten van dit netwerk de eigen instelcode van 16 tekens. Deel geen onbewerkte logs.
3. Verbind je telefoon of computer met dat netwerk. Open [192.168.4.1](http://192.168.4.1/). Ga naar **Wifi en netwerken** en voeg het 2,4GHz-thuisnetwerk toe.
4. Ga terug naar je thuisnetwerk. Open [water.local](http://water.local/) of gebruik het adres dat je router voor de gateway toont. Een al geconfigureerde gateway probeert zelf opnieuw te verbinden.
5. Zet de C3 aan. De sensor zoekt de gateway via ESP-NOW. Onder **Meetgegevens en verbinding** staan de signaalsterktes van de sensor en de thuiswifi afzonderlijk. Een sterker signaal heeft een minder negatieve waarde in dBm.

**Gebruik een vertrouwd lokaal netwerk.** De webpagina gebruikt HTTP zonder aanmelding. Zet geen poort naar internet open. De draadloze sensormetingen gaan als onversleutelde broadcast naar de gateway. Gebruik één sensor binnen bereik.

## 4. IJk de sonde

De gateway onthoudt instellingen in het permanente geheugen (NVS). Een bestaande ijking blijft bij een gewone update voorrang krijgen. Controleer dus ook bij een update de opgeslagen waarden.

1. Open **Hoogwateralarm en kalibratie → Sonde ijken voor 0 tot 100 cm**.
2. Laat de droge sonde rustig stabiliseren. Voer **0** in en kies **IJkpunt meten**. Wacht op tien geldige updates.
3. Plaats het meetpunt van de sonde op een bekende diepte onder de waterspiegel. Wacht tot het water stilstaat. Vul de werkelijke diepte in, bijvoorbeeld **20**, en kies opnieuw **IJkpunt meten**.
4. Controleer de berekende spanningen, kies **Instellingen opslaan** en herlaad de pagina. Bij een afgebroken meting controleer je eerst het signaal en de stabiliteit van het water.

| Referentie | In deze opstelling | Betekenis |
|---|---:|---|
| 0 cm | 152,380 mV | Gemeten met droge sonde |
| 20 cm | 223,204 mV | Gemeten met water |
| 100 cm | 506,500 mV | Lineair berekend, nog te controleren |

De helling is 3,5412 mV per cm. De gateway trekt het droge nulpunt af, deelt door de helling en begrenst de weergave tot 0–100 cm. Deze ijking hoort bij deze sonde, weerstanden en ADC. Controleer elke nieuwe opstelling met een meetlat. [Meetreeks en onderbouwing](../tests/ijking_cm/README.md)

## 5. Stel het alarm in

<img align="right" width="270" src="alarm.png" alt="Instellingen voor hoogwater en ijking">

Open **Hoogwateralarm en kalibratie**. Kies de boven- en ondergrens in stappen van 1 cm en druk op **Instellingen opslaan**. Standaard gaat het alarm aan vanaf 15 cm en uit bij 10 cm of lager. Kies altijd een lagere herstelgrens.

**Ook waarschuwen bij snel stijgend water** staat standaard uit. Als je dit inschakelt, kan de gateway ook onder de ingestelde alarmgrens waarschuwen.

Onder **Meldingen en e-mail** kun je desgewenst ontvangers en een SMTP-server instellen. Aanmelden vereist STARTTLS of TLS, een geldige klok en een vertrouwd servercertificaat. Sla de wijzigingen op en gebruik **Testmail versturen** om de ontvangst te controleren. Lokale meldingen werken zonder mailserver.

<br clear="right">

## 6. Controleer de installatie

Druk op de knop en controleer de gesproken status. Laat het water langzaam stijgen tot voorbij de ingeschakelde grens. Wacht minstens één minuut op de herhaling. Controleer ook het herstel onder de lagere grens en test daarna met de sensor uit en weer aan. Herhaal deze controles op de definitieve locatie.

[Alarmtijden, bekende beperkingen en reproduceerbare tests](controle.md)
