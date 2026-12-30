"""Herhaal een meting met de C3 via USB. Gebruikt alleen RAM."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import time
from types import SimpleNamespace
import esptool
from serial.tools import list_ports

HERE = Path(__file__).resolve().parent
PROJECT = HERE.parents[2]


def build(kind, folder):
    main = folder / 'main'
    main.mkdir()
    for name in ['CMakeLists.txt', 'sdkconfig.defaults']:
        shutil.copyfile(HERE / name, folder / name)
    for name in ['level_adc.h', 'level_adc.c']:
        shutil.copyfile(PROJECT / 'sensor_node' / 'main' / name, main / name)
    shutil.copyfile(PROJECT / 'common' / 'water_level.h', main / 'water_level.h')
    shutil.copyfile(HERE / (kind + '.c'), main / 'sensor_test.c')
    (main / 'CMakeLists.txt').write_text(
        'idf_component_register(SRCS "sensor_test.c" "level_adc.c" INCLUDE_DIRS "." '
        'REQUIRES esp_adc esp_driver_usb_serial_jtag esp_timer)\n')
    subprocess.run(['idf.py', '-C', str(folder), '-DIDF_TARGET=esp32c3', 'build'],
                   check=True, stdout=subprocess.DEVNULL)
    return folder / 'build' / 'sensor_test.bin'


def measure(port, image, mode):
    if not any(d.device == port and (d.vid,d.pid) == (0x303a,0x1001) for d in list_ports.comports()):
        raise SystemExit('Kies de USB Serial/JTAG-poort van de C3.')
    chip = esptool.detect_chip(port=port, baud=115200)
    connection = chip._port
    try:
        if chip.CHIP_NAME != 'ESP32-C3':
            raise SystemExit('Alleen voor de ESP32-C3.')
        esptool.cmds.load_ram(chip, SimpleNamespace(filename=str(image)))
        connection.timeout = 0.4
        stop = time.monotonic() + 75
        count = 0
        while time.monotonic() < stop:
            line = connection.readline().decode(errors='replace').strip()
            if 'DRY ' not in line:
                continue
            line = line[line.index('DRY '):]
            print(line, flush=True)
            if line.split()[1].isdigit():
                count += 1
            if line == 'DRY done':
                expected = {'original':120,'compare':120,'attenuation':60,'fast':500}
                if count != expected[mode]:
                    raise SystemExit('Onvolledige meetreeks.')
                return
        raise SystemExit('De C3 gaf geen volledige meetreeks binnen 75 seconden.')
    finally:
        connection.close()


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('mode', choices=['original','compare','attenuation','fast'])
    target = parser.add_mutually_exclusive_group(required=True)
    target.add_argument('--port')
    target.add_argument('--build-only', action='store_true')
    args = parser.parse_args()
    if not os.getenv('IDF_PATH') or not esptool.__version__.startswith('4.'):
        raise SystemExit('Activeer de ESP-IDF 5.4.2-omgeving met esptool 4.x.')
    with tempfile.TemporaryDirectory(prefix='c3-ram-') as tmp:
        image = build(args.mode, Path(tmp))
        print('RAM-image', image.stat().st_size, 'bytes')
        if args.port:
            measure(args.port, image, args.mode)
