# Data pengujian

- pengukuran.csv memuat rentang arus yang pernah diamati sesudah regulator dan durasi model.
- strategi.csv dibuat oleh scripts/strategi.py dari data tersebut. Hasil ini adalah estimasi.
- akurasi.csv dan siklus.csv baru dibuat setelah komputer menerima rekaman dari firmware baru. Untuk pengujian lama yang hanya terdokumentasi dengan foto, simpan salinan foto asli dan tulis ulang data yang benar-benar terbaca. Jangan mengisi kolom yang hilang dengan angka teoretis.

Format akurasi.csv untuk transkripsi dari foto, dengan tanda titik sebagai desimal dan koma sebagai pemisah kolom:

```
waktu_lokal,acuan_cm,uji1_cm,uji2_cm,uji3_cm,valid_dari_15,rata_cm,mae_cm,mape_persen
```

Untuk rekap, kolom wajib adalah acuan_cm, uji1_cm, uji2_cm, uji3_cm, dan valid_dari_15. Rerata serta galat dihitung ulang. Simpan data hasil transkripsi terpisah dari tangkapan serial otomatis.
