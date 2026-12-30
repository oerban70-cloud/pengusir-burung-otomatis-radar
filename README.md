# Pengusir Burung Otomatis — ESP32 + Sensor Radar RCWL-0516 + Buzzer + Servo

Padi habis dimakan burung, padahal panen tinggal seminggu? Alat kecil ini
menjaga sawahmu siang dan malam — tanpa kamu harus berdiri di sawah
berjam-jam. Sensor radar RCWL-0516 mendeteksi gerakan burung dari jauh,
lalu ESP32 menyalakan buzzer dan mengayunkan servo (lengan pengusir /
orang-orangan bergerak) sampai burung kabur sebelum sempat mematuk padi.

Video YouTube (Short): https://youtube.com/shorts/YjZEd6ca_Uw

Video tutorial lengkap: https://www.youtube.com/watch?v=5wLLo8RJlis

## Komponen

| Bagian | Keterangan |
|---|---|
| ESP32 DevKit | Otak alat |
| RCWL-0516 | Sensor radar microwave, output digital HIGH saat ada gerakan |
| Buzzer aktif | Bunyi saat diberi HIGH (GPIO25) |
| Servo SG90 | Lengan pengusir, PWM 50 Hz (GPIO26) |
| LED hijau | Menyala selama alat sedang mengusir (GPIO27, seri 220 ohm) |
| Adaptor 5V 2A | Catu daya alat (servo butuh arus sampai 500 mA saat bergerak) |

## Wiring

| Dari | Ke |
|---|---|
| RCWL-0516 OUT | ESP32 GPIO34 |
| RCWL-0516 VCC | VIN 5V (dari adaptor) |
| RCWL-0516 GND | GND |
| Buzzer + | ESP32 GPIO25 |
| Buzzer - | GND |
| Servo SIG | ESP32 GPIO26 |
| Servo VCC | VIN 5V (dari adaptor) |
| Servo GND | GND |
| LED (anoda) | ESP32 GPIO27 (seri resistor 220 ohm) |
| LED (katoda) | GND |
| Semua GND | Digabung di rel GND |

Skema lengkap: [schematic.png](schematic.png)

## Cara kerja

1. ESP32 membaca pin OUT radar tiap 100 milidetik (polling pakai
   `millis()`, tanpa `delay()` yang memblokir).
2. Radar HIGH (ada gerakan) dan masa jeda 10 detik sudah lewat → mode
   USIR selama 3 detik: buzzer bunyi, LED menyala, servo mengayun
   0 → 120 → 0 derajat (satu ayunan penuh sekitar 1 detik, jadi 3 ayunan).
3. Setelah 3 detik, buzzer mati, LED mati, servo kembali ke posisi diam
   90 derajat, lalu masa jeda 10 detik sebelum radar boleh memicu lagi
   (supaya burung yang sama tidak memicu alat terus-menerus).
4. Kalau radar tidak mendeteksi apa-apa, alat diam dan berjaga.

Kenapa radar, bukan PIR? RCWL-0516 adalah radar microwave: tidak butuh
garis pandang, tembus plastik tipis (jadi bisa dimasukkan ke kotak
kedap hujan), dan jangkauannya sekitar 5–7 meter — cocok untuk sawah
terbuka. Keluaran OUT-nya digital 3,3 V, langsung cocok ke pin ESP32.

## Konfigurasi (di awal sketch)

- `PIN_RADAR_OUT` (34) — OUT radar. GPIO34 hanya bisa jadi INPUT
  (pin input-only ESP32), pas untuk membaca sinyal radar.
- `PIN_BUZZER` (25) — buzzer aktif, HIGH = bunyi.
- `PIN_SERVO` (26) — sinyal PWM servo SG90.
- `PIN_LED` (27) — LED indikator.
- `INTERVAL_BACA_RADAR` (100 ms) — seberapa sering radar dibaca.
- `DURASI_USIR` (3000 ms) — lamanya buzzer + servo jalan tiap picu.
- `JEDA_ANTAR_USIR` (10000 ms) — jeda sebelum radar boleh memicu lagi.
- `SUDUT_DIAM` (90), `SUDUT_KIRI` (0), `SUDUT_KANAN` (120) — sudut servo.

## Library yang dibutuhkan

| Library | Versi | Keterangan |
|---|---|---|
| ESP32Servo | 3.2.1 | Servo SG90 (WAJIB v3.2.x — v3.0.1 gagal compile di ESP32 core 4.x) |

Library di atas juga tersedia sebagai ZIP di folder [`libraries/`](libraries/)
— install lewat Arduino IDE: Sketch → Include Library → Add .ZIP Library.

## Compile

```sh
arduino-cli compile --fqbn esp32:esp32:esp32 PengusirBurungRadar
```

Terverifikasi 10 Des 2026: sketch 302.543 byte (23% flash),
RAM 23.580 byte (7%), ESP32 core 4.0.0.

## Lisensi

MIT — lihat [LICENSE](LICENSE).
