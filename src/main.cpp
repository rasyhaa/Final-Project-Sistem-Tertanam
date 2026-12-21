
#include <Arduino.h>
#include <esp_timer.h>
#include "esp_sleep.h"

constexpr int TRIG = 5, ECHO = 4;
constexpr float D0 = 30.0f, D100 = 5.0f; // cm, sesuaikan
static_assert(D0 > D100, "Jarak saat kosong harus lebih besar dari saat jarak penuh");
#if defined(MODE_TUGAS) || defined(MODE_ARUS)
#include <esp_arduino_version.h>
static_assert(ESP_ARDUINO_VERSION_MAJOR == 3, "Gunakan Arduino-ESP32 Core 3.x");
constexpr uint64_t JEDA_US = 60000ULL;
constexpr uint64_t TIDUR_US = 120000000ULL;
#endif

#ifdef MODE_TUGAS
#include <inttypes.h>
#include <sys/time.h>

#if defined(TANPA_DEEP)
constexpr char strategi[] = "tanpa_sleep";
#elif defined(TANPA_LIGHT)
constexpr char strategi[] = "deep_saja";
#else
constexpr char strategi[] = "tugas";
#endif

RTC_DATA_ATTR uint32_t siklus = 0;
RTC_DATA_ATTR int64_t awalLalu = 0;
RTC_DATA_ATTR int64_t sebelumTidur = 0;
int64_t jedaUs[4];
unsigned long echoUs[5];
int64_t waktuRTC()
{
  timeval tv{};
  gettimeofday(&tv, nullptr);
  return int64_t(tv.tv_sec) * 1000000 + tv.tv_usec;
}
#endif

// Satu batas waktu untuk menunggu pulsa lama selesai dan kedua tepi pulsa baru.
unsigned long ukurEchoUs()
{
  const int64_t batas = esp_timer_get_time() + 30000;
  while (digitalRead(ECHO) == HIGH)
  {
    if (esp_timer_get_time() >= batas)
      return 0;
  }
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);
  while (digitalRead(ECHO) == LOW)
  {
    if (esp_timer_get_time() >= batas)
      return 0;
  }
  const int64_t naik = esp_timer_get_time();
  while (digitalRead(ECHO) == HIGH)
  {
    if (esp_timer_get_time() >= batas)
      return 0;
  }
  const int64_t turun = esp_timer_get_time();
  return turun < batas ? static_cast<unsigned long>(turun - naik) : 0;
}

float bacaJarak(unsigned long *echo = nullptr)
{
  const unsigned long us = ukurEchoUs();
  if (echo)
    *echo = us;
  return us / 58.0f; // timeout menghasilkan 0
}

void setup()
{
  Serial.begin(115200);
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  digitalWrite(TRIG, LOW);
  delay(100); // stabilisasi awal
}

#if defined(MODE_TUGAS) || defined(MODE_AKURASI)
float medianJarak(int &n)
{
  float data[5];
  n = 0;
  for (int i = 0; i < 5; ++i)
  {
#ifdef MODE_TUGAS
    float d = bacaJarak(&echoUs[i]);
#else
    float d = bacaJarak();
#endif
    if (d >= 2 && d <= 400)
    {
      int j = n++;
      while (j > 0 && data[j - 1] > d)
      {
        data[j] = data[j - 1];
        --j;
      }
      data[j] = d;
    }
    if (i < 4)
    {
#ifdef MODE_TUGAS
      int64_t awalJeda = esp_timer_get_time();
#ifdef TANPA_LIGHT
      delay(JEDA_US / 1000);
#else
      ESP_ERROR_CHECK(esp_sleep_enable_timer_wakeup(JEDA_US));
      ESP_ERROR_CHECK(esp_light_sleep_start());
#endif
      jedaUs[i] = esp_timer_get_time() - awalJeda;
#else
      delay(60);
#endif
    }
  }
  return n >= 3 ? (data[(n - 1) / 2] + data[n / 2]) / 2 : NAN;
}
#endif

#ifdef MODE_AKURASI
constexpr int acuan[] = {5, 10, 15, 20, 30};
constexpr size_t jumlah = sizeof(acuan) / sizeof(acuan[0]);

struct Hasil
{
  float d[3];
  int valid;
  float rata, mae, mape;
};
Hasil hasil[jumlah] = {};

void ringkasan()
{
  float total = 0, persen = 0;
  size_t ada = 0;
  Serial.println("acuan_cm,uji1_cm,uji2_cm,uji3_cm,valid_dari_15,rata_cm,MAE_cm,MAPE_persen");
  for (size_t i = 0; i < jumlah; ++i)
  {
    const Hasil &h = hasil[i];
    if (!h.valid)
      continue;
    Serial.printf("%d,%.2f,%.2f,%.2f,%d,%.2f,%.2f,%.2f\n", acuan[i],
                  h.d[0], h.d[1], h.d[2], h.valid, h.rata, h.mae, h.mape);
    total += h.mae;
    persen += h.mape;
    ++ada;
  }
  if (ada == jumlah)
  {
    Serial.printf("Semua titik | MAE %.2f cm | MAPE %.2f%%\n", total / ada, persen / ada);
  }
  Serial.println("Ketik 5, 10, 15, 20 atau 30. Enter opsional. Ketik r untuk rekap.");
}

void ukur(size_t i)
{
  Hasil h = {};
  Serial.printf("Acuan %d cm. Tahan target tetap diam.\n", acuan[i]);
  delay(500);
  for (int j = 0; j < 3; ++j)
  {
    int n;
    float d = medianJarak(n);
    Serial.printf("Uji %d | %d/5 valid", j + 1, n);
    if (n < 3)
    {
      Serial.println(" | Gagal. Ulangi titik ini. Rekap sebelumnya tetap tersimpan.");
      return;
    }
    Serial.printf(" | %.2f cm\n", d);
    h.d[j] = d;
    h.valid += n;
    h.rata += d / 3;
    h.mae += fabsf(d - acuan[i]) / 3;
    delay(100);
  }
  h.mape = 100 * h.mae / acuan[i];
  hasil[i] = h;
  Serial.printf("CSV_AKURASI,%d,%.4f,%.4f,%.4f,%d,%.4f,%.4f,%.4f\n",
                acuan[i], h.d[0], h.d[1], h.d[2], h.valid, h.rata, h.mae, h.mape);
  ringkasan();
}

void loop()
{
  // Tidak menunggu operator bool USB CDC sebelum membaca data masuk.
  static int puluhan = 0;
  static bool mulai = false;
  static uint32_t terakhir = 0;
  if (!Serial.available())
  {
    if (!mulai && millis() - terakhir >= 3000)
    {
      Serial.println("Mode akurasi siap. Masukkan jarak (5, 10, 15, 20, 30) atau r.");
      terakhir = millis();
    }
    delay(5);
    return;
  }

  int c = Serial.read();
  if (c < 0)
    return;
  if (c == 'r' || c == 'R')
  {
    puluhan = 0;
    ringkasan();
    return;
  }
  if (c == '\r' || c == '\n')
  {
    if (puluhan)
      Serial.println("Jarak belum lengkap. Masukkan ulang angka.");
    puluhan = 0;
    return;
  }
  if (c == ' ' || c == '\t')
    return;
  if (!puluhan && c >= '1' && c <= '3')
  {
    puluhan = (c - '0') * 10;
    return;
  }
  int jarak = puluhan + (c - '0');
  puluhan = 0;
  if (c >= '0' && c <= '9')
  {
    for (size_t i = 0; i < jumlah; ++i)
    {
      if (jarak == acuan[i])
      {
        mulai = true;
        Serial.println();
        ukur(i);
        return;
      }
    }
  }
  Serial.println("Input salah. Pilih 5, 10, 15, 20, 30 atau r.");
}
#elif defined(MODE_ARUS)
// Fase panjang untuk pembacaan manual. Mulai stopwatch saat menekan RST.
void loop()
{
  constexpr uint32_t faseMs = 20000;
  const uint32_t mulai = millis();
  while (millis() - mulai < faseMs)
  {
    float d = bacaJarak();
    if (Serial)
      Serial.printf("Aktif | %.1f cm\n", d);
    delay(65);
  }
  digitalWrite(TRIG, LOW);
  ESP_ERROR_CHECK(esp_sleep_enable_timer_wakeup(faseMs * 1000ULL));
  ESP_ERROR_CHECK(esp_light_sleep_start());
  ESP_ERROR_CHECK(esp_sleep_enable_timer_wakeup(TIDUR_US));
  esp_deep_sleep_start();
}
#elif defined(MODE_TUGAS)
void loop()
{
  // Simpan sebab bangun sebelum light sleep mengubah status terakhir.
  const int64_t awal = waktuRTC();
  const int64_t mulai = esp_timer_get_time();
  const auto sebab = esp_sleep_get_wakeup_cause();
  const char *asal = sebab == ESP_SLEEP_WAKEUP_TIMER ? "RTC_TIMER" : sebab == ESP_SLEEP_WAKEUP_UNDEFINED ? "BOOT_RESET"
                                                                                                         : "LAIN";
#ifdef TANPA_DEEP
  if (siklus)
    asal = "LANJUT";
#endif
  ++siklus;
  const int64_t interval = awalLalu && awal > awalLalu ? awal - awalLalu : 0;
  const int64_t tidurBoot = sebelumTidur && awal > sebelumTidur ? awal - sebelumTidur : 0;
  awalLalu = awal;
  int n;
  float d = medianJarak(n);
  int64_t jeda = 0;
  for (auto us : jedaUs)
    jeda += us;
  const int64_t sensor = esp_timer_get_time() - mulai - jeda;
  delay(1500); // beri waktu USB tersambung lagi saat demo
  // Semua keluaran terminal dicetak setelah lima ping agar tidak menambah jeda.
  const char *bingkai = "========================================";
  const char *garis = "----------------------------------------";
  Serial.println(bingkai);
  Serial.println("      SMART WATER LEVEL MONITORING");
  Serial.println(bingkai);
  Serial.printf("Siklus          : %lu\n", (unsigned long)siklus);
  Serial.printf("Wake-up source  : %s\n", sebab == ESP_SLEEP_WAKEUP_TIMER ? "RTC TIMER" : (strcmp(asal, "BOOT_RESET") == 0 ? "BOOT / RESET" : asal));
  Serial.printf("Sensor          : HC-SR04 (%d/5 valid)\n", n);
  Serial.println(garis);
#ifdef TANPA_LIGHT
  const char *labelJeda = "Delay";
#else
  const char *labelJeda = "Light Sleep";
#endif
  for (int i = 0; i < 5; ++i)
  {
    Serial.printf("Ping %d          : ", i + 1);
    const float cm = echoUs[i] / 58.0f;
    if (!echoUs[i])
      Serial.println("Timeout");
    else if (cm < 2 || cm > 400)
      Serial.println("Di luar rentang");
    else
      Serial.printf("%.1f cm\n", cm);
    if (i < 4)
      Serial.printf("%-16s: %.2f ms\n", labelJeda, jedaUs[i] / 1000.);
  }
  Serial.println(garis);
  char level[64] = ",,";
  if (n >= 3)
  {
    float h = constrain(D0 - d, 0.0f, D0 - D100);
    float persen = 100 * h / (D0 - D100);
    Serial.printf("Median          : %.1f cm\nTinggi          : %.1f cm\nLevel           : %.1f%%\n", d, h, persen);
    char bar[21];
    int isi = lroundf(persen / 5);
    for (int i = 0; i < 20; ++i)
      bar[i] = i < isi ? '#' : '-';
    bar[20] = 0;
    Serial.printf("\n[%s] %.0f%%\n\n", bar, persen);
    snprintf(level, sizeof(level), "%.3f,%.3f,%.2f", d, h, persen);
  }
  else
  {
    Serial.println("Kurang dari 3 ping valid. Cek sensor.");
  }
#ifdef TANPA_DEEP
  Serial.printf("Delay siklus    : %lu detik\n", (unsigned long)(TIDUR_US / 1000000));
#else
  Serial.printf("Deep Sleep      : %lu detik\n", (unsigned long)(TIDUR_US / 1000000));
#endif
  Serial.println(bingkai);
  Serial.printf("CSV_SIKLUS,%s,%lu,%s,%d,%s,%" PRId64 ",%" PRId64 ",%" PRId64 ",%" PRId64 ",%" PRId64 ",%" PRId64 ",%" PRId64 "\n",
                strategi, (unsigned long)siklus, asal, n, level, sensor,
                jedaUs[0], jedaUs[1], jedaUs[2], jedaUs[3], interval, tidurBoot);
#ifndef TANPA_DEEP
  ESP_ERROR_CHECK(esp_sleep_enable_timer_wakeup(TIDUR_US));
  // Tunggu konfirmasi penyimpanan dari monitor, tetap tidur bila tanpa laptop.
  Serial.flush();
  if (Serial)
  {
    const int64_t batasAck = esp_timer_get_time() + 500000;
    while (esp_timer_get_time() < batasAck)
    {
      if (Serial.available() && Serial.read() == 0x06)
        break;
      delay(2);
    }
  }
  Serial.printf("DEEP_SLEEP_START,%lu\n", (unsigned long)(TIDUR_US / 1000000));
#endif
  Serial.flush();
#ifdef TANPA_DEEP
  delay(TIDUR_US / 1000);
#else
  delay(50); // beri USB waktu untuk mengirim penanda terakhir
  sebelumTidur = waktuRTC();
  esp_deep_sleep_start();
#endif
}

#else
void loop()
{
  float d = bacaJarak();
  if (d == 0)
  {
    Serial.println("Tidak ada ECHO. Cek VCC, GND, TRIG, ECHO dan target.");
  }
  else if (d < 2 || d > 400)
  {
    Serial.println("Jarak di luar rentang sensor.");
  }
  else
  {
    float h = constrain(D0 - d, 0.0f, D0 - D100);
    Serial.printf("Jarak %.1f cm | Level %.1f%%\n", d, 100 * h / (D0 - D100));
  }
  delay(500); // Uji saja, tanpa sleep agar USB tetap aktif
}
#endif
