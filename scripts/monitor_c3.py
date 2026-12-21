"""Monitor USB native ESP32-C3 saat perangkat tidur dan bangun kembali."""
import re
import time
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "monitor"))
from filter_csv_c3 import simpan
import serial
from serial.tools import list_ports


def log(message):
    print(time.strftime("[%H:%M:%S]"), message, flush=True)


def tunggu_bangun(detik):
    durasi = f" ({detik} detik)" if detik else ""
    log(f"ESP32-C3 dalam kondisi Deep Sleep{durasi}. Menunggu bangun otomatis...")
    return time.monotonic() + (detik or 120) + 5


def monitor():
    log("Monitor C3 v3 | Menunggu ESP32-C3 di USB. Tekan Ctrl+C untuk berhenti.")
    batas_bangun = None
    while True:
        if batas_bangun is not None and time.monotonic() > batas_bangun:
            log("ESP32-C3 belum terdeteksi kembali. Periksa USB dan daya.")
            batas_bangun = None
        ports = [p.device for p in list_ports.comports()
                 if p.vid == 0x303A and p.device.startswith("/dev/ttyACM")]
        if len(ports) > 1:
            raise SystemExit("Ada beberapa papan Espressif. Sisakan satu papan C3.")
        if not ports:
            time.sleep(0.1)
            continue
        port = serial.Serial(port=None, baudrate=115200, timeout=0.2, write_timeout=0.2, exclusive=True)
        port.port = ports[0]
        port.rts = False
        port.dtr = True
        durasi = None
        siklus_tidur = False
        try:
            with port:
                if batas_bangun is None:
                    log(f"Terhubung ke {port.port}")
                pending = b""
                while True:
                    pending += port.read_until(size=512)
                    if len(pending) > 1024:
                        pending = b""
                    if pending.endswith(b"\n"):
                        line = pending.decode(errors="replace").rstrip("\r\n")
                        pending = b""
                        if batas_bangun is not None:
                            log(f"Terhubung kembali ke {port.port}")
                            batas_bangun = None
                        jadwal = re.fullmatch(r"Deep Sleep\s*:\s*([1-9][0-9]{0,7}) detik", line)
                        if jadwal:
                            durasi = int(jadwal[1])
                        marker = re.fullmatch(r"DEEP_SLEEP_START,([1-9][0-9]{0,7})", line)
                        if marker:
                            if not siklus_tidur:
                                log("CSV siklus belum tersimpan. Periksa siklus berikutnya.")
                            batas_bangun = tunggu_bangun(int(marker[1]))
                            continue
                        pesan = simpan(line)
                        # USB bisa hilang sebelum baris terakhir firmware sampai.
                        siklus_tidur = (
                            line.startswith(("CSV_SIKLUS,tugas,", "CSV_SIKLUS,deep_saja,"))
                            and pesan == "Tersimpan di data/siklus.csv"
                        )
                        if pesan:
                            log(pesan)
                            if siklus_tidur:
                                port.write(b"\x06")  # ACK hanya setelah file berhasil ditulis
                        else:
                            print(line, flush=True)
        except OSError as exc:
            if exc.errno in (13, 16, 11):
                raise SystemExit(f"Periksa izin port dan tutup monitor lain. {exc}")
            if batas_bangun is None:
                if durasi and not siklus_tidur:
                    log(f"Deep Sleep dijadwalkan {durasi} detik. CSV siklus belum tersimpan.")
                    batas_bangun = time.monotonic() + durasi + 5
                elif siklus_tidur:
                    batas_bangun = tunggu_bangun(durasi)
                else:
                    log("USB terputus atau belum siap. Menunggu kembali...")
            time.sleep(0.2)


if __name__ == "__main__":
    try:
        monitor()
    except KeyboardInterrupt:
        pass
