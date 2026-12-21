"""Simpan hanya rekaman lengkap dari firmware C3, satu kali per pengambilan."""
import csv
from datetime import datetime
from math import isfinite
from pathlib import Path
from platformio.device.monitor.filters.base import DeviceMonitorFilterBase

DATA = Path(__file__).resolve().parents[1] / "data"
FIELDS = {
    "AKURASI": "acuan_cm uji1_cm uji2_cm uji3_cm valid_dari_15 rata_cm mae_cm mape_persen",
    "SIKLUS": ("strategi siklus sumber valid_dari_5 jarak_cm tinggi_cm level_persen "
               "sensor_us jeda1_us jeda2_us jeda3_us jeda4_us interval_us tidur_boot_us"),
}


def simpan(line, folder=DATA):
    if not line.startswith("CSV_"):
        return
    tag, *row = line.strip().split(",")
    kind = tag[4:]
    columns = FIELDS.get(kind, "").split()
    if not columns or len(row) != len(columns):
        return "Baris CSV tidak lengkap."
    try:
        if kind == "SIKLUS":
            if row[0] not in ("tugas", "deep_saja", "tanpa_sleep") or row[2] not in (
                    "BOOT_RESET", "RTC_TIMER", "LAIN", "LANJUT"):
                raise ValueError
            if int(row[3]) < 3 and row[4:7] == ["", "", ""]:
                numbers = row[1:2] + row[3:4] + row[7:]
            else:
                numbers = row[1:2] + row[3:]
        else:
            numbers = row
        if not all(isfinite(float(x)) for x in numbers):
            raise ValueError
    except ValueError:
        return "Data serial rusak, baris diabaikan."
    file = folder / (kind.lower() + ".csv")
    try:
        folder.mkdir(parents=True, exist_ok=True)
        with file.open("a", newline="", encoding="utf-8") as out:
            writer = csv.writer(out)
            if out.tell() == 0:
                writer.writerow(["waktu_lokal", *columns])
            writer.writerow([datetime.now().astimezone().isoformat(timespec="milliseconds"), *row])
    except OSError as error:
        return f"Gagal menulis CSV: {error}"
    return f"Tersimpan di data/{file.name}"


class CsvC3(DeviceMonitorFilterBase):
    NAME = "csv_c3"

    def __init__(self, options=None):
        super().__init__(options)
        self.pending = ""

    def rx(self, text):
        # Miniterm dapat mengirim sebagian baris per pemanggilan.
        lines = (self.pending + text).split("\n")
        self.pending = lines.pop()[-1024:]
        messages = [simpan(line) for line in lines]
        return text + "".join(f"\r\n{m}\r\n" for m in messages if m)
