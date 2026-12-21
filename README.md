# ESP32-C3 SuperMini dan HC-SR04

## Anggota Kelompok

| No. | Nama Lengkap | NRP |
|:---:|---|:---:|
| 1 | M. Rasyha Syauqi Islam | 5024241066 |
| 2 | Rozaq Nafi'ul Hafidz | 5024241072 |

## Deskripsi Proyek

Proyek ini merancang sistem monitoring level air tandon menggunakan sensor ultrasonik HC-SR04. Sistem mengukur jarak permukaan air dari durasi pulsa ECHO yang diukur oleh ESP32-C3, lalu mengolahnya untuk memperkirakan ketinggian dan level air. Project ini juga menerapkan konfigurasi GPIO, pembangkitan pulsa Trigger, pengukuran pulsa ECHO, dan pemanfaatan timer.

## Struktur Proyek

```text
Final-Project-Sistem-Tertanam/
├── src/
│   └── main.cpp              # Pembacaan HC-SR04, perhitungan level, timer, dan mode tidur
├── platformio.ini            # Konfigurasi papan, USB, dan mode pengujian
├── monitor/
│   └── filter_csv_c3.py      # Memilah keluaran serial dan menyimpan data ke CSV
├── scripts/
│   ├── monitor_c3.py         # Menyambungkan kembali monitor USB setelah deep sleep
│   ├── rekap.py              # Membuat tabel LaTeX dari hasil uji akurasi
│   ├── strategi.py           # Menghitung konsumsi daya tiga strategi
│   ├── upload_c3.py          # Memilih port USB ESP32-C3 saat upload di Linux
│   └── esptool_click.py      # Menangani kompatibilitas esptool dengan Click
├── data/
│   ├── README.md             # Panduan pencatatan data pengujian
│   ├── pengukuran.csv        # Arus dan durasi tiap fase untuk perhitungan
│   ├── siklus.csv            # Hasil pengukuran dan waktu tiap siklus
│   └── strategi.csv          # Hasil perbandingan tiga strategi
├── tests/
│   ├── test_csv.py           # Pengujian pencatatan CSV
│   └── test_monitor.py       # Pengujian monitor serial
├── .vscode/
│   └── extensions.json       # Rekomendasi ekstensi VS Code
├── TandonC3.code-workspace   # Ruang kerja VS Code
├── .gitignore                # Daftar berkas yang diabaikan Git
└── README.md                 # Panduan proyek
```

Untuk menjalankan program final, pilih mode `tugas` di [platformio.ini](platformio.ini). Mode bawaan `uji` digunakan untuk pemeriksaan awal sensor. Pengaturan pin dan batas jarak ada di [src/main.cpp](src/main.cpp).

Saat pengujian akurasi, monitor membuat `data/akurasi.csv` ketika hasil pertama berhasil disimpan. Lihat [panduan data pengujian](data/README.md) untuk penjelasan berkas CSV.

## Alat dan Bahan

| No. | Komponen | Jumlah | Keterangan |
|:---:|---|:---:|---|
| 1 | ESP32-C3 | 1 buah | Mikrokontroler sebagai pusat pengolahan data |
| 2 | Sensor ultrasonik HC-SR04 | 1 buah | Mengukur jarak permukaan air |
| 3 | Baterai | 2 buah | Sumber tegangan untuk sistem |
| 4 | Step-down converter | 1 buah | Menurunkan tegangan sesuai kebutuhan rangkaian |
| 5 | Kabel jumper | Secukupnya | Menghubungkan komponen elektronik |

Buka folder ini di VS Code dengan ekstensi PlatformIO IDE. Profil esp32-c3-devkitm-1 dipakai untuk C3 generik dengan flash 4 MB dan USB CDC.

Periksa sambungan sebelum menyalakan alat. TRIG ke GPIO 5. ECHO melewati dua resistor 330 ohm seri menuju GPIO 4. Pasang 1 kiloohm dari GPIO 4 ke GND. Gunakan 5 V untuk sensor dan satukan GND. Lihat [peta breadboard](../Peta-Breadboard-C3.pdf).

## Uji awal
Di PlatformIO > Project Tasks > uji pilih Upload, lalu Monitor (115200 baud). Mode bawaan memakai core 2.0.14 yang tersedia lokal. Jarak diperbarui setiap 500 ms. Kalibrasi D0 dan D100 di src/main.cpp. Dengan nilai awal, jarak 30 cm berarti 0%, 17,5 cm berarti 50%, dan 5 cm berarti 100%.

## Tugas akhir
Pilih Project Tasks > tugas > Upload. Build pertama perlu internet untuk mengunduh pioarduino 54.03.21 dengan Arduino-ESP32 3.2.1. Lima ping dipisahkan empat light sleep 60 ms. Setelah pengukuran, program menunggu 1,5 detik untuk USB, mencetak median jika minimal tiga ping valid, lalu deep sleep 120 detik. USB bisa terputus saat tidur. Sertakan waktu tunggu USB pada pengukuran fase aktif.

Jika port hilang saat upload, tahan BOOT, tekan dan lepas RESET, lalu lepas BOOT dan ulangi Upload.

## Pengujian akurasi jarak

Gunakan USB laptop. Biarkan baterai dan multimeter terlepas. Posisikan penggaris sejajar arah pancaran, dengan angka nol sejajar bibir depan kedua tabung sensor. Gunakan buku lebar yang berdiri tegak dan sejajar muka sensor. Usahakan tidak ada penghalang sepanjang jalur pantulan.

1. Tutup monitor lama. Pilih PlatformIO > Project Tasks > akurasi > Upload lalu Monitor pada 115200 baud.
2. Atur muka buku pada tanda 5 cm. Ketik 5 tanpa perlu Enter dan tahan posisi sampai rekap muncul. Ulangi di 10, 15, 20 dan 30 cm. Angka yang diketik adalah jarak penggaris.
3. Ketik r untuk menampilkan rekap. Salin hasil sebelum reset atau mencabut USB. Pengukuran ulang yang berhasil mengganti data pada titik yang sama.
4. Tiap titik memakai tiga median dari masing-masing lima ping. Tiap median memerlukan minimal tiga ping valid. Rekap memuat jumlah ping valid dari 15. MAE adalah rata-rata selisih absolut tiap median terhadap acuan. MAPE adalah rata-rata selisih absolut dibagi acuan dalam persen. Rekap akhir merangkum 15 median pada lima jarak.

Mode akurasi memakai jeda biasa agar USB tetap aktif. Gunakan mode tugas untuk pengujian sleep.

## Monitor USB yang menyambung kembali di Linux

Tutup monitor lain dengan Ctrl+C. Setelah upload mode tugas berhasil, jalankan dari folder proyek.

```bash
~/.platformio/penv/bin/python scripts/monitor_c3.py
```

Tekan RST sekali tanpa menahan BOOT untuk memulai siklus segera. Biarkan monitor terbuka selama dua siklus. Monitor C3 v3 mengirim konfirmasi setelah berhasil menyimpan CSV. Firmware menunggu konfirmasi hingga 500 ms saat serial terhubung, lalu mengirim penanda dan memberi waktu 50 ms sebelum tidur. Jika hanya panel yang diterima, monitor memperingatkan bahwa CSV belum tersimpan. Setelah menyimpan data siklus, monitor menampilkan status Deep Sleep saat menerima penanda dari firmware. Jika USB hilang tepat setelah CSV mode tugas atau deep_saja tersimpan, monitor memperkirakan status tidur dari siklus tersebut meski penanda terakhir tidak diterima. Periksa apakah nomor siklus bertambah dan sumber bangun berikutnya adalah RTC TIMER tanpa menekan RST lagi. Tekan Ctrl+C sebelum upload berikutnya.

Lebar pulsa ECHO dihitung dengan `esp_timer_get_time()` dari tepi naik hingga tepi turun. Batas waktu satu ping adalah 30 ms. Waktu antarsiklus tetap memakai jam RTC.

## Uji arus dengan DT-830B

Untuk upload lewat USB, lepaskan baterai dan alat ukur. Jalankan `pio run -e arus -t upload`. Mode ini otomatis mengulang tiga fase. Mulai stopwatch saat menekan dan melepas RST. Tidak perlu membuka monitor.

| Fase | Waktu perkiraan | Catat pada detik | Bacaan 1 | Bacaan 2 | Bacaan 3 |
|---|---|---|---|---|---|
| Aktif, ping berulang | 0–20 s | 5, 10, 15 | | | |
| Light sleep | 20–40 s | 25, 30, 35 | | | |
| Deep sleep | 40–160 s | 50, 70, 90 | | | |

Catat satuan, tegangan catu dan lokasi pengukuran. Fase aktif berulang dan light sleep panjang hanya memperkirakan arus stabil. Gunakan durasi asli mode tugas dalam perhitungan. Arus sisi 5 V perlu dikonversi ke sisi baterai dengan memperhitungkan tegangan dan efisiensi regulator.

Untuk arus total gunakan adaptor USB dengan titik ukur arus seri pada VBUS sebelum papan, tanpa jalur suplai paralel. Ikuti petunjuk adaptor. Putuskan daya sebelum mengubah rangkaian, soket atau rentang. Jangan memasang amperemeter melintang di antara positif dan negatif. Pengukuran seri hanya pada VCC sensor mengecualikan konsumsi ESP32.

Setelah pengujian, pulihkan rangkaian dan upload kembali dengan `pio run -e tugas -t upload`.

## Upload setelah deep sleep

Tutup monitor dengan Ctrl+C. Dengan kabel data tetap terhubung, tahan BOOT, tekan dan lepas RST, lalu lepas BOOT. Jalankan `pio run -e arus -t upload`. Di Linux, proyek menunggu hingga 30 detik untuk port ttyACM Espressif. Untuk memilih port tertentu, tambahkan `--upload-port /dev/ttyACM0` sesuai hasil `pio device list`. Setelah SUCCESS, tekan dan lepas RST tanpa BOOT untuk memulai pengujian.

## Hasil ukur arus setelah LM2596S

Tegangan keluaran terukur 5,06 V. Angka perhitungan memakai nilai tengah rentang pengamatan pada mode `arus`. Durasi di bawah mengikuti mode `tugas`. Waktu aktif diperkirakan dari interval antarhasil 122 detik dikurangi 120 detik deep sleep dan empat jeda 60 ms.

| Fase | Terukur (mA) | Nilai tengah (mA) | Durasi (s) | Penurunan arus dari aktif |
|---|---:|---:|---:|---:|
| Aktif | 21,5–21,8 | 21,65 | 1,76 | — |
| Light sleep | 3,9–4,0 | 3,95 | 0,24 | 81,76% |
| Deep sleep | 3,7–3,8 | 3,75 | 120 | 82,68% |

Arus rata-rata estimasi = (21,65 × 1,76 + 3,95 × 0,24 + 3,75 × 120) / 122 ≈ 4,009 mA. Daya keluaran rata-rata ≈ 20,28 mW.

Jika kapasitas paket 2S diasumsikan 2.000 mAh pada 7,4 V nominal dan efisiensi total regulator 85%, umur pakai teoretis ≈ (7,4 × 2 × 0,85) / 0,020284 ≈ 620 jam atau 25,8 hari. Efisiensi total pada beban ini dan kapasitas aktual belum diukur.

## Demonstrasi dan pengambilan data

Gunakan satu monitor pada satu waktu. Serial Monitor generik tidak menjalankan filter CSV PlatformIO. File di data/ bertambah setiap kali pengukuran berhasil. Salin file lama ke arsip sebelum memulai sesi baru bila perlu.

### Uji akurasi
```bash
pio run -e akurasi -t upload
pio device monitor -e akurasi
```
Kirim 5, 10, 15, 20, 30 saat target berada di jarak masing-masing. Tunggu pesan Tersimpan sebelum mengganti posisi. Perintah r tidak menggandakan hasil. Setelah selesai, Ctrl+C lalu jalankan `python3 scripts/rekap.py`. Skrip menggunakan hasil terakhir yang valid per jarak dari data/akurasi.csv dan membuat akurasi.tex di folder laporan. Arsipkan CSV lama agar sesi tidak tercampur. Jika hanya ada foto lama, transkripsikan tiga median dan jumlah ping valid pada tiap titik sebelum membuat rekap.

### Tiga strategi

```bash
pio run -e tugas -t upload
~/.platformio/penv/bin/python scripts/monitor_c3.py
```

Ganti nama tugas dengan deep_saja atau tanpa_sleep untuk pengujian pembanding. Jangan buka monitor PlatformIO bersamaan. Mode tugas adalah mode final. Biarkan monitor terbuka sampai tiga keluaran muncul tanpa reset. Awal rekaman boleh dimulai di tengah siklus. Simpan minimal dua interval berturut-turut.

| Environment | Jeda antarping | Jeda akhir |
|---|---|---|
| tanpa_sleep | delay 60 ms | delay 120 s |
| deep_saja | delay 60 ms | deep sleep 120 s |
| tugas | light sleep 60 ms | deep sleep 120 s |

Penghitung RTC kembali ke awal setelah reset biasa. BOOT_RESET menunjukkan awal tanpa sumber bangun, RTC_TIMER berarti bangun dari deep sleep karena timer, LANJUT berarti loop berlanjut tanpa reboot. CSV siklus memakai waktu lokal komputer saat menerima keluaran. Durasi dalam mikrodetik berasal dari papan. sensor_us mencakup akuisisi dan median di luar empat jeda. jeda1_us sampai jeda4_us mencakup overhead pemanggilan. interval_us mengukur awal loop ke awal loop berikutnya dengan jam sistem RTC. tidur_boot_us dari persiapan deep sleep hingga awal loop baru mencakup boot. Nol berarti belum tersedia atau tidak berlaku. Data level kosong jika sampel valid kurang dari tiga. Serial USB dapat melewatkan siklus jika terlambat tersambung.

Jalankan `python3 scripts/strategi.py` untuk menghitung ulang data/strategi.csv dari data/pengukuran.csv. Ini model waktu 122 detik dengan arus delay dianggap sama dengan arus aktif. Data perangkat tidak mengukur arus secara otomatis. Simpan hasil DT-830B terpisah dari model. Mode arus tetap memakai jadwal lama.
