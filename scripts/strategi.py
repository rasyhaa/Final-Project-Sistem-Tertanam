"""Bandingkan tiga skenario pada durasi siklus dan tegangan keluaran yang sama."""
import csv
from pathlib import Path

DATA = Path(__file__).resolve().parents[1] / "data"


def hitung(folder=DATA):
    with (folder / "pengukuran.csv").open() as src:
        data = {r["fase"]: r for r in csv.DictReader(src)}
    aktif, ringan, dalam = (data[n] for n in ["Aktif", "Light sleep", "Deep sleep"])
    volt = float(aktif["tegangan_V"])
    arus = [float(r["titik_tengah_mA"]) for r in (aktif, ringan, dalam)]
    a, l, d = (float(r["durasi_model_s"]) for r in (aktif, ringan, dalam))
    total = a + l + d
    with (folder / "strategi.csv").open("w", newline="") as out:
        writer = csv.writer(out)
        writer.writerow("model,aktif_s,light_s,deep_s,arus_mA,daya_mW,hemat_persen".split(","))
        for nama, durasi in [("tanpa_sleep", (total, 0, 0)), ("deep_saja", (a+l, 0, d)),
                             ("tugas", (a, l, d))]:
            avg = sum(i*t for i,t in zip(arus,durasi)) / total
            hemat = (1 - avg/arus[0])*100
            writer.writerow([nama, *[f"{x:.2f}" for x in durasi], f"{avg:.6f}",
                             f"{avg*volt:.4f}", f"{hemat:.3f}"])
            print(f"{nama:14} {avg:7.3f} mA  {avg*volt:7.2f} mW  {hemat:6.2f}%")


if __name__ == "__main__":
    hitung()
