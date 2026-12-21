"""Ubah lima titik terbaru dalam CSV menjadi lampiran LaTeX."""
import csv
from pathlib import Path
from statistics import mean
from math import isfinite

ROOT = Path(__file__).resolve().parents[1]
ACUAN = (5, 10, 15, 20, 30)


def rekap(src, target):
    rows = {}
    with src.open(newline="") as f:
        for item in csv.DictReader(f):
            d = int(item["acuan_cm"])
            if d not in ACUAN:
                raise ValueError(f"Acuan tak dikenal: {d}")
            samples = [float(item[f"uji{i}_cm"]) for i in range(1, 4)]
            valid = int(item["valid_dari_15"])
            if not all(isfinite(x) and 2 <= x <= 400 for x in samples) or not 9 <= valid <= 15:
                raise ValueError(f"Periksa data jarak {d} cm")
            mae = mean(abs(x-d) for x in samples)
            rows[d] = [*samples, valid, mean(samples), mae, 100*mae/d]
    missing = [d for d in ACUAN if d not in rows]
    if missing:
        raise ValueError(f"Acuan yang masih kosong (cm): {missing}")
    def fmt(x):
        return f"{x:.2f}".replace(".", ",")
    lines = [r"\Sub{Hasil uji penggaris}",
             r"\Tab{Xrrrrrrr}{",
             r"cm & Uji 1 & Uji 2 & Uji 3 & Valid & Rerata & MAE & MAPE (\%) \\"]
    for d in ACUAN:
        values = [str(d)] + [str(x) if i == 3 else fmt(x) for i,x in enumerate(rows[d])]
        lines.append(" & ".join(values) + r" \\")
    lines += ["}", "Rekap menggunakan pengamatan terakhir tiap jarak. Kolom valid menyatakan jumlah ping yang diterima dari 15. Jarak dan MAE dalam cm.",
              "MAE keseluruhan " + fmt(mean(r[-2] for r in rows.values())) +
              " cm dan MAPE keseluruhan " + fmt(mean(r[-1] for r in rows.values())) + r"\%."]
    target.write_text("\n".join(lines)+"\n")


if __name__ == "__main__":
    folder = ROOT.parent / "Laporan-Tandon-C3" if ROOT.name != "lampiran" else ROOT.parent
    try:
        rekap(ROOT / "data/akurasi.csv", folder / "akurasi.tex")
        print("Berhasil membuat", folder / "akurasi.tex")
    except (OSError, ValueError, KeyError) as err:
        raise SystemExit(str(err))
