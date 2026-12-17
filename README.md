# Monitoring Level Air Tandon Menggunakan Sensor Ultrasonik HC-SR04 Berbasis Pengukuran Pulsa ECHO dan Timer

## 👥 Anggota Kelompok

| No. | Nama Lengkap | NRP |
|:---:|---|:---:|
| 1 | M. Rasyha Syauqi Islam | 5024241066 |
| 2 | Rozaq Nafi'ul Hafidz | 5024241072 |


## Deskripsi Proyek

Proyek ini bertujuan untuk merancang dan mengimplementasikan sistem monitoring level air pada tandon menggunakan sensor ultrasonik **HC-SR04**. Sistem bekerja dengan memanfaatkan gelombang ultrasonik untuk mengukur jarak antara sensor dan permukaan air. Pengukuran dilakukan berdasarkan durasi pulsa **ECHO** yang dihasilkan oleh sensor, kemudian diproses menggunakan fitur **Timer** pada mikrokontroler untuk memperoleh nilai jarak.

Data jarak yang diperoleh selanjutnya digunakan untuk menentukan ketinggian dan level air di dalam tandon. Dengan sistem ini, pengguna dapat memantau kondisi ketinggian air secara lebih mudah tanpa harus melakukan pemeriksaan secara manual.

Proyek ini menerapkan beberapa konsep sistem tertanam, meliputi konfigurasi input-output (GPIO), pembangkitan pulsa Trigger, pengukuran durasi pulsa ECHO, serta pemanfaatan Timer pada mikrokontroler.


## Alat dan Bahan

| No. | Komponen | Jumlah | Keterangan |
|:---:|---|:---:|---|
| 1 | ESP32-C3 | 1 buah | Mikrokontroler sebagai pusat pengolahan data |
| 2 | Sensor Ultrasonik HC-SR04 | 1 buah | Mengukur jarak permukaan air dengan sensor |
| 3 | Baterai | 2 buah | Sumber tegangan untuk sistem |
| 4 | Step-Down Converter | 1 buah | Menurunkan tegangan agar sesuai dengan kebutuhan rangkaian |
| 5 | Kabel Jumper | Secukupnya | Menghubungkan antar-komponen elektronik |
