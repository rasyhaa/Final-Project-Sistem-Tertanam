"""Pilih USB native Espressif saat upload di Linux, termasuk setelah deep sleep."""
import sys
import time

from serial.tools import list_ports

Import("env")


def pilih_c3(target, source, env):
    if env.subst("$UPLOAD_PORT"):  # hormati --upload-port
        return
    print("Menunggu USB C3 (30 detik). Tahan BOOT, tekan dan lepas RST, lalu lepas BOOT.")
    akhir = time.monotonic() + 30
    while time.monotonic() < akhir:
        ports = [p.device for p in list_ports.comports()
                 if p.vid == 0x303A and p.device.startswith("/dev/ttyACM")]
        if len(ports) > 1:
            print("Beberapa papan Espressif terdeteksi. Pilih dengan --upload-port.")
            return 1
        if ports:
            env.Replace(UPLOAD_PORT=ports[0])
            print("USB Espressif:", ports[0])
            return
        time.sleep(0.25)
    print("USB C3 belum muncul. Periksa kabel data dan ulangi dalam mode BOOT.")
    return 1


if sys.platform.startswith("linux"):
    env.AddPreAction("upload", pilih_c3)
