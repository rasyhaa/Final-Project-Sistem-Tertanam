import unittest
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
from unittest.mock import patch

from scripts import monitor_c3 as m


class TestMonitor(unittest.TestCase):
    def jalankan(self, *events):
        out = StringIO()
        usb = SimpleNamespace(vid=0x303A, device="/dev/ttyACM0")
        save = m.simpan
        with TemporaryDirectory() as tmp, redirect_stdout(out), \
                patch.object(m, "simpan", lambda line: save(line, Path(tmp))), \
                patch.object(m.list_ports, "comports", return_value=[usb]), \
                patch.object(m.serial, "Serial") as port, patch.object(m.time, "sleep"):
            port.return_value.read_until.side_effect = [*events, KeyboardInterrupt()]
            with self.assertRaises(KeyboardInterrupt):
                m.monitor()
            self.writes = port.return_value.write.call_args_list
        return out.getvalue()

    def test_sleep_reconnect(self):
        text = self.jalankan(
            b"CSV_SIKLUS,tugas,2,RTC_TIMER,5,15,15,60,5000,60000,60000,60000,60000,0,0\n",
            b"DEEP_SLEEP_STA", b"RT,120\r\n", OSError(), b"Siklus 3\n")
        self.assertLess(text.index("Tersimpan di data/siklus.csv"),
                        text.index("dalam kondisi Deep Sleep (120 detik)"))
        self.assertEqual([c.args for c in self.writes], [(b"\x06",)])
        self.assertIn("Terhubung kembali", text)
        self.assertNotIn("USB terputus", text)

    def test_usb_hilang_setelah_csv(self):
        for mode in ("tugas", "deep_saja", "tanpa_sleep"):
            text = self.jalankan(
                b"Delay siklus    : 120 detik\n" if mode == "tanpa_sleep" else b"Deep Sleep      : 120 detik\n",
                f"CSV_SIKLUS,{mode},2,RTC_TIMER,5,15,15,60,5000,60000,60000,60000,60000,0,0\n".encode(),
                b"DEEP_SLEEP_STA", OSError(), b"Siklus 3\n")
            self.assertEqual(text.count("dalam kondisi Deep Sleep (120 detik)"), int(mode != "tanpa_sleep"))
            self.assertEqual("USB terputus" in text, mode == "tanpa_sleep")

    def test_panel_tanpa_csv(self):
        text = self.jalankan(b"Deep Sleep      : 120 detik\n", b"========================================\n", OSError())
        self.assertIn("Deep Sleep dijadwalkan 120 detik. CSV siklus belum tersimpan", text)
        self.assertNotIn("USB terputus", text)
        self.assertFalse(self.writes)

    def test_csv_rusak(self):
        text = self.jalankan(b"CSV_SIKLUS,tugas,2\n", OSError())
        self.assertIn("USB terputus", text)

    def test_unexpected_disconnect(self):
        text = self.jalankan(b"Delay siklus    : 120 detik\n", OSError())
        self.assertIn("USB terputus", text)
        self.assertNotIn("dalam kondisi Deep Sleep", text)
