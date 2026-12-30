"""Run from an ESP-IDF 5.4.2 environment. Never write the board's flash."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import wave
from types import SimpleNamespace
import esptool
from serial.tools import list_ports

HERE = Path(__file__).resolve().parent


def build(project, out):
    shutil.copytree(HERE / "main", project / "main")
    for filename in ("CMakeLists.txt", "sdkconfig.defaults"):
        shutil.copyfile(HERE / filename, project / filename)
    wav = HERE.parents[1] / "bedroom_node" / "spraak" / "00_normaal.wav"
    with wave.open(str(wav), "rb") as sound:
        if (sound.getframerate(), sound.getnchannels(), sound.getsampwidth()) != (16000, 1, 2):
            raise SystemExit("Gebruik een mono WAV van 16 kHz, 16 bit.")
        pcm = sound.readframes(sound.getnframes())
        if not 0 < len(pcm) < 140000:
            raise SystemExit("Ongeldige lengte voor de RAM-test.")
        (project / "main" / "stem.pcm").write_bytes(pcm)
    subprocess.run(["idf.py", "-C", str(project), "-B", str(out), "-DIDF_TARGET=esp32s3",
                    "build"], check=True, stdout=subprocess.DEVNULL)
    return out / "gateway_test.bin"


def run(port, image):
    devices = [d for d in list_ports.comports() if d.device == port]
    if len(devices) != 1 or (devices[0].vid, devices[0].pid) != (0x303A, 0x1001):
        raise SystemExit("Gebruik de USB Serial/JTAG-poort van de ESP32-S3.")
    chip = esptool.detect_chip(port=port, baud=115200)
    # Keep one open connection: reopening the USB port may reset the S3.
    connection = chip._port
    try:
        if chip.CHIP_NAME != "ESP32-S3":
            raise SystemExit("Verkeerd bord. De test werkt alleen op de ESP32-S3.")
        print(chip.get_chip_description())
        esptool.cmds.load_ram(chip, SimpleNamespace(filename=str(image)))
        connection.timeout = 0.4
        started = False
        print("Wacht op de testtonen en de leds. Ctrl+C sluit de monitor.")
        while True:
            msg = connection.readline().decode(errors="replace").strip()
            if msg.startswith("DIAG "):
                print(msg, flush=True)
                if " CYCLE_DONE" in msg:
                    print("Druk de knop in en laat hem los om de spraak te testen.")
            if not started and " READY GPIO7=" in msg:
                connection.write(b"t")
                started = True
    except KeyboardInterrupt:
        print("Monitor afgesloten.")
    finally:
        connection.close()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Tijdelijke gatewaytest voor de ESP32-S3.")
    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument("--port", help="USB Serial/JTAG-poort")
    group.add_argument("--build-only", action="store_true", help="Alleen op de computer bouwen")
    args = parser.parse_args()
    if not os.getenv("IDF_PATH") or not esptool.__version__.startswith("4."):
        raise SystemExit("Activeer ESP-IDF 5.4.2 met esptool 4.x.")
    with tempfile.TemporaryDirectory(prefix="gateway-test-") as tmp:
        app = build(Path(tmp) / "src", Path(tmp) / "build")
        print("RAM-test gebouwd:", app.stat().st_size, "bytes")
        if args.port:
            run(args.port, app)
