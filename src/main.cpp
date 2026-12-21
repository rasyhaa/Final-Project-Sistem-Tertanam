
#include <Arduino.h>
#include <esp_timer.h>
#include "esp_sleep.h"

constexpr int TRIG = 5, ECHO = 4;
constexpr float D0 = 30.0f, D100 = 5.0f; // cm, sesuaikan
static_assert(D0 > D100, "Jarak kosong harus lebih besar dari jarak penuh");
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
      Serial.println("Mode akurasi siap. Ketik jarak (5, 10, 15, 20, 30) atau r.");
      terakhir = millis();
    }
    delay(5);
    return;
  }
