import csv
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest.mock import patch
import unittest

from monitor import filter_csv_c3 as logger
from scripts.rekap import rekap


class TestCSV(unittest.TestCase):
    def test_partial_and_repeat(self):
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            save = logger.simpan
            monitor = logger.CsvC3()
            with patch.object(logger, "simpan", lambda line: save(line, root)):
                for x in [5, 10, 15, 20, 30]:
                    monitor.rx("CSV_AKU")
                    monitor.rx(f"RASI,{x},{x},{x},{x},15,{x},0,0\r\n")
                    monitor.rx(f"{x},{x},{x},{x},15,{x},0,0\n")
            src = root / 'akurasi.csv'
            self.assertEqual(len(src.read_text().splitlines()), 6)
            rekap(src, root/'a.tex')
            self.assertIn("MAE keseluruhan 0,00", (root/'a.tex').read_text())

    def test_sleep(self):
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            for line in ["tugas,1,BOOT_RESET,0,,,,20000,60001,60002,60003,60004,0,0",
                         "tugas,2,RTC_TIMER,5,15,15,60,3000,60001,60002,60003,60004,122000000,120100000"]:
                logger.simpan('CSV_SIKLUS,' + line, root)
            logger.simpan('CSV_SIKLUS,tugas,3', root)
            with (root/'siklus.csv').open() as file:
                first, second = list(csv.DictReader(file))
            self.assertEqual(first["level_persen"], "")
            self.assertEqual(second["interval_us"], "122000000")
