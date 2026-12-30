/*
 * Video YouTube (Short): https://youtube.com/shorts/YjZEd6ca_Uw
 * Video tutorial lengkap: https://www.youtube.com/watch?v=5wLLo8RJlis
 * Channel: Sagalana - https://www.youtube.com/@sagalana8347
 */
// Pengusir Burung Otomatis — ESP32 + Sensor Radar RCWL-0516 + Buzzer + Servo SG90
//
// Masalah: burung memakan padi di sawah menjelang panen, petani harus
// berjaga berjam-jam di sawah. Alat ini menjaga sawah otomatis: sensor
// radar RCWL-0516 mendeteksi gerakan burung dari jauh, lalu ESP32
// menyalakan buzzer dan mengayunkan servo (lengan pengusir / orang-orangan)
// sampai burung kabur. LED menyala selama alat sedang mengusir.
//
// Cara kerja:
//   1. ESP32 membaca pin OUT radar tiap 100 milidetik (polling, tanpa delay
//      yang memblokir — semua pewaktuan pakai millis()).
//   2. Radar HIGH (ada gerakan) dan masa jeda sudah lewat -> mode USIR
//      selama 3 detik: buzzer bunyi, LED menyala, servo mengayun 3 kali
//      (0 -> 120 -> 0 derajat, ayunan penuh sekitar 1 detik).
//   3. Setelah mode USIR selesai, buzzer mati, servo kembali ke posisi
//      diam, lalu masa jeda 10 detik sebelum radar boleh memicu lagi
//      (supaya burung yang sama tidak memicu alat terus-menerus).
//   4. Kalau radar tidak mendeteksi apa-apa, alat diam dan hemat daya.
//
// Wiring (lihat schematic.png):
//   RCWL-0516 OUT -> GPIO34 | VCC -> VIN 5V | GND -> GND
//   Buzzer aktif + -> GPIO25 | - -> GND (aktif HIGH)
//   Servo SG90 SIG -> GPIO26 | VCC -> VIN 5V | GND -> GND
//   LED + resistor 220 ohm -> GPIO27 -> GND
//
// Catatan hardware:
//   - RCWL-0516 adalah sensor radar microwave (bukan PIR): tembus plastik
//     tipis dan tidak butuh garis pandang, jangkauan sekitar 5-7 meter.
//     Keluaran OUT-nya digital 3,3 V, cocok langsung ke pin ESP32.
//   - GPIO34 hanya bisa jadi INPUT (pin input-only ESP32) — pas untuk
//     membaca OUT radar, jangan dipakai untuk buzzer/servo/LED.
//   - Servo SG90 butuh arus sampai ~500 mA saat bergerak: beri catu 5V
//     sendiri (adaptor/baterai) bila dipakai di lapangan, jangan andalkan
//     pin 5V dari USB laptop saja.
//   - Buzzer di sini buzzer AKTIF (bunyi sendiri begitu diberi HIGH).
//     Kalau pakai buzzer pasif, ganti digitalWrite dengan tone().
//
// Library: ESP32Servo 3.2.1 (Wajib v3.2.x — v3.0.1 gagal compile di ESP32 core 4.x)
// Board: ESP32 DevKit, ESP32 core 4.0.0
// Repo: https://github.com/oerban70-cloud/pengusir-burung-otomatis-radar

#include <ESP32Servo.h>

// ---------------- Konfigurasi pin ----------------
const int PIN_RADAR_OUT = 34;   // OUT RCWL-0516 (digital HIGH = ada gerakan)
const int PIN_BUZZER    = 25;   // Buzzer aktif, HIGH = bunyi
const int PIN_SERVO     = 26;   // Sinyal PWM servo SG90
const int PIN_LED       = 27;   // LED indikator (seri resistor 220 ohm ke GND)

// ---------------- Konstanta pewaktuan (milidetik) ----------------
const unsigned long INTERVAL_BACA_RADAR = 100;    // cek radar tiap 100 ms
const unsigned long DURASI_USIR         = 3000;   // buzzer + servo jalan 3 detik
const unsigned long JEDA_ANTAR_USIR     = 10000;  // jeda 10 detik sebelum picu lagi
const unsigned long WAKTU_AYUNAN_SERVO  = 1000;   // satu ayunan penuh ~1 detik

// ---------------- Sudut servo (derajat) ----------------
const int SUDUT_DIAM   = 90;    // posisi diam (lengan tegak)
const int SUDUT_KIRI   = 0;     // ujung ayunan kiri
const int SUDUT_KANAN  = 120;   // ujung ayunan kanan

// ---------------- State ----------------
Servo servoPengusir;
bool sedangMengusir = false;
unsigned long waktuMulaiUsir = 0;      // millis() saat mode USIR mulai
unsigned long waktuUsirTerakhir = 0;   // millis() saat mode USIR terakhir selesai
unsigned long waktuBacaTerakhir = 0;   // millis() saat radar terakhir dibaca

void setup() {
  Serial.begin(115200);
  Serial.println("Pengusir Burung Otomatis - ESP32 + RCWL-0516");

  pinMode(PIN_RADAR_OUT, INPUT);        // OUT radar = sinyal digital
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);        // buzzer mati di awal
  digitalWrite(PIN_LED, LOW);

  servoPengusir.attach(PIN_SERVO);      // ESP32Servo: PWM 50 Hz otomatis
  servoPengusir.write(SUDUT_DIAM);      // lengan tegak di posisi diam

  Serial.println("Siap menjaga sawah. Menunggu gerakan burung...");
}

void loop() {
  unsigned long sekarang = millis();

  // 1) Baca radar tiap INTERVAL_BACA_RADAR (tanpa delay yang memblokir)
  if (sekarang - waktuBacaTerakhir >= INTERVAL_BACA_RADAR) {
    waktuBacaTerakhir = sekarang;
    if (!sedangMengusir) {
      cekRadarDanMulaiUsir(sekarang);
    }
  }

  // 2) Kalau sedang mengusir, jalankan buzzer + ayunan servo
  if (sedangMengusir) {
    jalankanUsir(sekarang);
  }
}

// Baca radar; kalau ada gerakan dan masa jeda sudah lewat, mulai mode USIR.
void cekRadarDanMulaiUsir(unsigned long sekarang) {
  bool adaGerakan = digitalRead(PIN_RADAR_OUT) == HIGH;
  bool jedaSudahLewat = (sekarang - waktuUsirTerakhir) >= JEDA_ANTAR_USIR
                        || waktuUsirTerakhir == 0;
  if (adaGerakan && jedaSudahLewat) {
    sedangMengusir = true;
    waktuMulaiUsir = sekarang;
    digitalWrite(PIN_BUZZER, HIGH);     // buzzer bunyi
    digitalWrite(PIN_LED, HIGH);        // LED menyala
    Serial.println("Gerakan terdeteksi! Mengusir burung...");
  }
}

// Selama mode USIR: servo mengayun kiri-kanan; setelah DURASI_USIR,
// matikan buzzer + LED, kembalikan servo ke posisi diam.
void jalankanUsir(unsigned long sekarang) {
  unsigned long sudahBerjalan = sekarang - waktuMulaiUsir;

  if (sudahBerjalan >= DURASI_USIR) {
    sedangMengusir = false;
    waktuUsirTerakhir = sekarang;
    digitalWrite(PIN_BUZZER, LOW);
    digitalWrite(PIN_LED, LOW);
    servoPengusir.write(SUDUT_DIAM);
    Serial.println("Selesai mengusir. Kembali berjaga.");
    return;
  }

  // Ayunan: tiap WAKTU_AYUNAN_SERVO ganti arah (kiri -> kanan -> kiri ...)
  unsigned long nomorAyunan = sudahBerjalan / WAKTU_AYUNAN_SERVO;
  int sudutTarget = (nomorAyunan % 2 == 0) ? SUDUT_KIRI : SUDUT_KANAN;
  servoPengusir.write(sudutTarget);
}
