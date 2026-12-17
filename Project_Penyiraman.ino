/*
 * ============================================================
 *  SISTEM PENYIRAMAN OTOMATIS
 *  dengan kontrol Bluetooth BLE dari HP + BH1750 + AHT20/BMP280
 * ============================================================
 *  Board    : Arduino Uno R3
 *  Sensor   : Soil Moisture (analog), BH1750 (I2C), AHT20+BMP280 (I2C)
 *  Aktuator : Relay 1 channel -> Pompa air DC
 *  Bluetooth: HC-08 (BLE 4.0, chip CC2541)
 * ============================================================
 */

// ------------------- SAKELAR FITUR --------------------------
#define PAKAI_BLUETOOTH    1
#define PAKAI_BH1750       1
#define PAKAI_AHT20_BMP280 1

#if PAKAI_BLUETOOTH
  #include <SoftwareSerial.h>
#endif

#if PAKAI_BH1750 || PAKAI_AHT20_BMP280
  #include <Wire.h>
#endif

#if PAKAI_BH1750
  #include <BH1750.h>
#endif

#if PAKAI_AHT20_BMP280
  #include <Adafruit_AHTX0.h>
  #include <Adafruit_BMP280.h>
#endif

// ------------------- KONFIGURASI PIN ------------------------
const uint8_t PIN_SENSOR      = A0;  // output analog sensor kelembapan tanah
const uint8_t PIN_SENSOR_VCC  = 7;   // suplai daya sensor (anti korosi)
const uint8_t PIN_RELAY       = 8;   // input modul relay
const uint8_t PIN_LED         = 13;  // LED indikator pompa aktif

// Semua sensor I2C (BH1750, AHT20, BMP280) paralel di: SDA = A4, SCL = A5

#if PAKAI_BLUETOOTH
  const uint8_t PIN_BT_RX = 2;       // ke TXD HC-08
  const uint8_t PIN_BT_TX = 3;       // ke RXD HC-08 (via pembagi tegangan)
  SoftwareSerial bluetooth(PIN_BT_RX, PIN_BT_TX);
#endif

#if PAKAI_BH1750
  BH1750 lightMeter;
#endif

#if PAKAI_AHT20_BMP280
  Adafruit_AHTX0  aht;
  Adafruit_BMP280 bmp;
  bool ahtAktif = false;
  bool bmpAktif = false;
#endif

const long BAUD_SERIAL    = 9600;
const long BAUD_BLUETOOTH = 9600;

const bool RELAY_ACTIVE_LOW = true;
const bool MODE_KALIBRASI   = false;

// ------------------- AMBANG BATAS ---------------------------
int batasKering = 750;  // >= nilai ini -> tanah dianggap kering
int batasBasah  = 450;  // <= nilai ini -> tanah dianggap basah

const bool PAKAI_HYSTERESIS      = false;
const bool PAKAI_PROTEKSI_DURASI = false;

// ------------------- PENGATURAN WAKTU -----------------------
const unsigned long INTERVAL_BACA  = 1000UL;
const unsigned long INTERVAL_KIRIM = 3000UL;
const unsigned long DURASI_MAKS    = 30UL * 1000UL;
const unsigned long JEDA_ISTIRAHAT = 60UL * 1000UL;
const unsigned long DURASI_MANUAL  = 60UL * 1000UL;
const unsigned long JEDA_PERINTAH  = 120UL;
const uint8_t       JUMLAH_SAMPEL  = 10;
const unsigned long WAKTU_STABIL   = 50UL;

// ------------------- STATUS SISTEM --------------------------
enum StatusSistem { SIAGA, MENYIRAM, ISTIRAHAT };
enum ModeKerja    { OTOMATIS, MANUAL_ON, MANUAL_OFF };

StatusSistem  status = SIAGA;
ModeKerja     mode   = OTOMATIS;

int           nilaiSensor          = 0;
float         nilaiCahaya          = -1.0;    // lux (BH1750)
float         nilaiSuhu            = -999.0;  // °C  (AHT20 / BMP280)
float         nilaiKelembapanUdara = -1.0;    // %RH (AHT20)
float         nilaiTekanan         = -1.0;    // hPa (BMP280)

unsigned long waktuBacaAkhir   = 0;
unsigned long waktuKirimAkhir  = 0;
unsigned long waktuMulaiPompa  = 0;
unsigned long waktuMulaiJeda   = 0;
unsigned long waktuMulaiManual = 0;

char          bufUSB[12];
uint8_t       panjangUSB   = 0;
unsigned long charAkhirUSB = 0;

#if PAKAI_BLUETOOTH
  char          bufBT[12];
  uint8_t       panjangBT   = 0;
  unsigned long charAkhirBT = 0;
#endif

// ============================================================
//  KELUARAN GANDA
// ============================================================
void tulis(const __FlashStringHelper* t) {
  Serial.print(t);
#if PAKAI_BLUETOOTH
  bluetooth.print(t);
#endif
}

void tulisln(const __FlashStringHelper* t) {
  Serial.println(t);
#if PAKAI_BLUETOOTH
  bluetooth.println(t);
#endif
}

void tulis(int v) {
  Serial.print(v);
#if PAKAI_BLUETOOTH
  bluetooth.print(v);
#endif
}

void tulisln(int v) {
  Serial.println(v);
#if PAKAI_BLUETOOTH
  bluetooth.println(v);
#endif
}

void tulis(unsigned long v) {
  Serial.print(v);
#if PAKAI_BLUETOOTH
  bluetooth.print(v);
#endif
}

void tulisln(unsigned long v) {
  Serial.println(v);
#if PAKAI_BLUETOOTH
  bluetooth.println(v);
#endif
}

void tulisFloat(float v, uint8_t desimal = 1) {
  Serial.print(v, desimal);
#if PAKAI_BLUETOOTH
  bluetooth.print(v, desimal);
#endif
}

// ============================================================
//  SETUP
// ============================================================
void setup() {
  Serial.begin(BAUD_SERIAL);
#if PAKAI_BLUETOOTH
  bluetooth.begin(BAUD_BLUETOOTH);
#endif

  pinMode(PIN_RELAY, OUTPUT);
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_SENSOR_VCC, OUTPUT);

  matikanPompa();
  digitalWrite(PIN_SENSOR_VCC, LOW);

#if PAKAI_BH1750 || PAKAI_AHT20_BMP280
  Wire.begin();
#endif

#if PAKAI_BH1750
  if (lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE)) {
    tulisln(F("BH1750 siap (SDA=A4, SCL=A5)."));
  } else {
    tulisln(F("[PERINGATAN] BH1750 tidak terdeteksi."));
  }
#endif

#if PAKAI_AHT20_BMP280
  if (aht.begin()) {
    ahtAktif = true;
    tulisln(F("AHT20 siap (0x38)."));
  } else {
    tulisln(F("[PERINGATAN] AHT20 tidak terdeteksi."));
  }

  // Modul combo umumnya pakai alamat 0x77, fallback ke 0x76
  if (bmp.begin(0x77) || bmp.begin(0x76)) {
    bmpAktif = true;
    bmp.setSampling(
      Adafruit_BMP280::MODE_NORMAL,
      Adafruit_BMP280::SAMPLING_X2,
      Adafruit_BMP280::SAMPLING_X16,
      Adafruit_BMP280::FILTER_X16,
      Adafruit_BMP280::STANDBY_MS_500
    );
    tulisln(F("BMP280 siap."));
  } else {
    tulisln(F("[PERINGATAN] BMP280 tidak terdeteksi."));
  }
#endif

  tulisln(F("============================================"));
  tulisln(F(" SISTEM PENYIRAMAN OTOMATIS - SIAP"));
  tulisln(F("============================================"));

  if (PAKAI_HYSTERESIS) {
    tulisln(F("Cara kerja      : hysteresis (dua ambang)"));
  } else {
    tulisln(F("Cara kerja      : ambang tunggal"));
  }
  tampilkanPengaturan();

  tulis(F("Pembatas durasi : "));
  if (PAKAI_PROTEKSI_DURASI) {
    tulis(F("dipakai, maksimal "));
    tulis(DURASI_MAKS / 1000UL);
    tulisln(F(" detik per sesi"));
  } else {
    tulisln(F("tidak dipakai di mode otomatis"));
  }

#if PAKAI_BLUETOOTH
  tulis(F("Batas manual HP : "));
  tulis(DURASI_MANUAL / 1000UL);
  tulisln(F(" detik, lalu kembali otomatis"));
  tulisln(F("Kirim ? untuk daftar perintah."));
#endif

  if (MODE_KALIBRASI) {
    tulisln(F("--------------------------------------------"));
    tulisln(F("*** MODE KALIBRASI AKTIF ***"));
    tulisln(F("Relay dikunci MATI. Pompa tidak akan menyala."));
  }

  tulisln(F("--------------------------------------------"));
  delay(2000);
}

// ============================================================
//  LOOP UTAMA
// ============================================================
void loop() {
  unsigned long sekarang = millis();

  bacaPerintah(Serial, bufUSB, panjangUSB, charAkhirUSB, sekarang);

#if PAKAI_BLUETOOTH
  bacaPerintah(bluetooth, bufBT, panjangBT, charAkhirBT, sekarang);
#endif

  if (sekarang - waktuBacaAkhir >= INTERVAL_BACA) {
    waktuBacaAkhir = sekarang;
    nilaiSensor = bacaKelembapan();

#if PAKAI_BH1750
    nilaiCahaya = bacaCahaya();
#endif

#if PAKAI_AHT20_BMP280
    bacaAHT20BMP280();
#endif

    jalankanLogika(sekarang);
    tampilkanStatus();
  }

#if PAKAI_BLUETOOTH
  if (sekarang - waktuKirimAkhir >= INTERVAL_KIRIM) {
    waktuKirimAkhir = sekarang;
    kirimRingkasanKeHP();
  }
#endif

  periksaBatasDurasi(sekarang);
}

// ============================================================
//  PERINTAH
// ============================================================
void bacaPerintah(Stream &io, char *buf, uint8_t &panjang,
                  unsigned long &charAkhir, unsigned long sekarang) {
  while (io.available()) {
    char c = io.read();
    charAkhir = sekarang;

    if (c == '\n' || c == '\r') {
      if (panjang > 0) {
        buf[panjang] = '\0';
        prosesPerintah(buf, sekarang);
        panjang = 0;
      }
      continue;
    }

    if (c == ' ') continue;

    if (panjang < 11) {
      buf[panjang++] = c;
    } else {
      panjang = 0;
      tulisln(F("[ERR] Perintah terlalu panjang."));
    }
  }

  if (panjang > 0 && (sekarang - charAkhir >= JEDA_PERINTAH)) {
    buf[panjang] = '\0';
    prosesPerintah(buf, sekarang);
    panjang = 0;
  }
}

void prosesPerintah(const char* teks, unsigned long sekarang) {
  char kode = toupper(teks[0]);

  switch (kode) {
    case 'S':
      kirimStatusLengkap();
      break;

    case 'N':
      if (MODE_KALIBRASI) {
        tulisln(F("[ERR] Mode kalibrasi aktif, relay dikunci."));
        break;
      }
      mode = MANUAL_ON;
      waktuMulaiManual = sekarang;
      waktuMulaiPompa  = sekarang;
      status = MENYIRAM;
      nyalakanPompa();
      tulisln(F("[OK] Mode MANUAL - pompa dinyalakan."));
      tulis(F("     Mati sendiri setelah "));
      tulis(DURASI_MANUAL / 1000UL);
      tulisln(F(" detik."));
      break;

    case 'F':
      mode = MANUAL_OFF;
      status = SIAGA;
      matikanPompa();
      tulisln(F("[OK] Pompa dipaksa MATI."));
      tulisln(F("     Kirim A untuk kembali otomatis."));
      break;

    case 'A':
      mode = OTOMATIS;
      status = SIAGA;
      matikanPompa();
      tulisln(F("[OK] Mode OTOMATIS aktif kembali."));
      break;

    case 'K': {
      int nilai = atoi(teks + 1);
      if (nilai <= 0 || nilai > 1023) {
        tulisln(F("[ERR] Ambang kering harus 1-1023."));
      } else if (nilai <= batasBasah) {
        tulisln(F("[ERR] Ambang kering harus di atas ambang basah."));
      } else {
        batasKering = nilai;
        tulisln(F("[OK] Ambang kering diperbarui."));
        tampilkanPengaturan();
      }
      break;
    }

    case 'B': {
      int nilai = atoi(teks + 1);
      if (nilai <= 0 || nilai > 1023) {
        tulisln(F("[ERR] Ambang basah harus 1-1023."));
      } else if (nilai >= batasKering) {
        tulisln(F("[ERR] Ambang basah harus di bawah ambang kering."));
      } else {
        batasBasah = nilai;
        tulisln(F("[OK] Ambang basah diperbarui."));
        tampilkanPengaturan();
      }
      break;
    }

    case '?':
      tampilkanBantuan();
      break;

    default:
      tulisln(F("[ERR] Tidak dikenal. Kirim ? untuk bantuan."));
      break;
  }
}

#if PAKAI_BLUETOOTH
void kirimRingkasanKeHP() {
  // Format: [MODE] ADC (%) 28.5C 65% 919hPa 178lx KONDISI | Pompa: STATUS
  bluetooth.print(F("["));
  bluetooth.print(namaMode());
  bluetooth.print(F("] "));
  bluetooth.print(nilaiSensor);
  bluetooth.print(F(" ("));
  bluetooth.print(hitungPersen(nilaiSensor));
  bluetooth.print(F("%)"));

#if PAKAI_AHT20_BMP280
  // ✅ PERBAIKAN: Tambahkan spasi dan format yang benar
  if (nilaiSuhu > -900.0) {
    bluetooth.print(F(" "));
    bluetooth.print(nilaiSuhu, 1);
    bluetooth.print(F("C"));  // Tanpa spasi setelah C
  }
  if (nilaiKelembapanUdara >= 0) {
    bluetooth.print(F(" "));
    bluetooth.print((int)nilaiKelembapanUdara);
    bluetooth.print(F("%"));  // ✅ Hanya "%" bukan "%RH"
  }
  if (nilaiTekanan >= 0) {
    bluetooth.print(F(" "));
    bluetooth.print((int)nilaiTekanan);
    bluetooth.print(F("hPa"));
  }
#endif

#if PAKAI_BH1750
  if (nilaiCahaya >= 0) {
    bluetooth.print(F(" "));
    bluetooth.print((int)nilaiCahaya);
    bluetooth.print(F("lx"));
  }
#endif

  bluetooth.print(F(" "));
  bluetooth.print(namaKondisi());
  bluetooth.print(F(" | Pompa: "));
  bluetooth.println(namaPompa());
}
#endif

void kirimStatusLengkap() {
  tulisln(F("--------------------------------------------"));
  tulis(F("Nilai sensor : "));  tulisln(nilaiSensor);
  tulis(F("Kelembapan   : "));  tulis(hitungPersen(nilaiSensor));
  tulisln(F("%"));

#if PAKAI_BH1750
  tulis(F("Cahaya       : "));
  if (nilaiCahaya >= 0) {
    tulisFloat(nilaiCahaya, 1);
    tulisln(F(" lux"));
  } else {
    tulisln(F("N/A"));
  }
#endif

#if PAKAI_AHT20_BMP280
  tulis(F("Suhu udara   : "));
  if (nilaiSuhu > -900.0) {
    tulisFloat(nilaiSuhu, 1);
    tulisln(F(" C"));
  } else {
    tulisln(F("N/A"));
  }

  tulis(F("Kelembapan U : "));
  if (nilaiKelembapanUdara >= 0) {
    tulisFloat(nilaiKelembapanUdara, 1);
    tulisln(F(" %RH"));
  } else {
    tulisln(F("N/A"));
  }

  tulis(F("Tekanan      : "));
  if (nilaiTekanan >= 0) {
    tulisFloat(nilaiTekanan, 1);
    tulisln(F(" hPa"));
  } else {
    tulisln(F("N/A"));
  }
#endif

  tulis(F("Kondisi      : "));  tulisln(namaKondisi());
  tulis(F("Mode         : "));  tulisln(namaMode());
  tulis(F("Pompa        : "));  tulisln(namaPompa());
  tampilkanPengaturan();
  tulisln(F("--------------------------------------------"));
}

void tampilkanBantuan() {
  tulisln(F("--------- DAFTAR PERINTAH ---------"));
  tulisln(F("S        status terkini"));
  tulisln(F("N        nyalakan pompa manual"));
  tulisln(F("F        paksa pompa mati"));
  tulisln(F("A        kembali ke otomatis"));
  tulisln(F("K<nilai> ambang kering, mis. K750"));
  tulisln(F("B<nilai> ambang basah,  mis. B450"));
  tulisln(F("?        bantuan ini"));
  tulisln(F("----------------------------------"));
}

// ============================================================
//  LOGIKA KEPUTUSAN PENYIRAMAN
// ============================================================
void jalankanLogika(unsigned long sekarang) {
  if (MODE_KALIBRASI) return;
  if (mode != OTOMATIS) return;

  if (!PAKAI_HYSTERESIS) {
    bool kering = (nilaiSensor >= batasKering);

    if (kering && status != MENYIRAM) {
      nyalakanPompa();
      status = MENYIRAM;
      waktuMulaiPompa = sekarang;
      tulisln(F(">>> TANAH KERING - POMPA MENYALA"));
    }
    else if (!kering && status == MENYIRAM) {
      matikanPompa();
      status = SIAGA;
      tulis(F("<<< TIDAK KERING LAGI - BERHENTI ("));
      tulis((sekarang - waktuMulaiPompa) / 1000UL);
      tulisln(F(" detik)"));
    }
    return;
  }

  switch (status) {
    case SIAGA:
      if (nilaiSensor >= batasKering) {
        nyalakanPompa();
        status = MENYIRAM;
        waktuMulaiPompa = sekarang;
        tulisln(F(">>> TANAH KERING - POMPA MENYALA"));
      }
      break;

    case MENYIRAM:
      if (nilaiSensor <= batasBasah) {
        matikanPompa();
        status = SIAGA;
        tulis(F("<<< TANAH BASAH - BERHENTI ("));
        tulis((sekarang - waktuMulaiPompa) / 1000UL);
        tulisln(F(" detik)"));
      }
      break;

    case ISTIRAHAT:
      if (sekarang - waktuMulaiJeda >= JEDA_ISTIRAHAT) {
        status = SIAGA;
        tulisln(F("[PROTEKSI] Istirahat selesai - memantau lagi."));
      }
      break;
  }
}

// ============================================================
//  PENGAMAN DURASI
// ============================================================
void periksaBatasDurasi(unsigned long sekarang) {
#if PAKAI_BLUETOOTH
  if (mode == MANUAL_ON && (sekarang - waktuMulaiManual >= DURASI_MANUAL)) {
    matikanPompa();
    status = SIAGA;
    mode   = OTOMATIS;
    tulisln(F("[PROTEKSI] Batas manual tercapai."));
    tulisln(F("[PROTEKSI] Pompa dimatikan, kembali ke OTOMATIS."));
    return;
  }
#endif

  if (!PAKAI_PROTEKSI_DURASI) return;
  if (mode != OTOMATIS) return;

  if (status == MENYIRAM && (sekarang - waktuMulaiPompa >= DURASI_MAKS)) {
    matikanPompa();
    status = ISTIRAHAT;
    waktuMulaiJeda = sekarang;
    tulisln(F("[PROTEKSI] Durasi maksimal tercapai."));
    tulisln(F("[PROTEKSI] Pompa dimatikan, masuk mode istirahat."));
  }
}

// ============================================================
//  PEMBACAAN SENSOR
// ============================================================
int bacaKelembapan() {
  digitalWrite(PIN_SENSOR_VCC, HIGH);
  delay(WAKTU_STABIL);
  analogRead(PIN_SENSOR);

  long total = 0;
  for (uint8_t i = 0; i < JUMLAH_SAMPEL; i++) {
    total += analogRead(PIN_SENSOR);
    delay(5);
  }

  digitalWrite(PIN_SENSOR_VCC, LOW);
  return (int)(total / JUMLAH_SAMPEL);
}

#if PAKAI_BH1750
float bacaCahaya() {
  float lux = lightMeter.readLightLevel();
  return (lux < 0) ? -1.0 : lux;
}
#endif

#if PAKAI_AHT20_BMP280
void bacaAHT20BMP280() {
  if (ahtAktif) {
    sensors_event_t humidity, temp;
    aht.getEvent(&humidity, &temp);
    nilaiSuhu            = temp.temperature;
    nilaiKelembapanUdara = humidity.relative_humidity;
  } else {
    nilaiSuhu            = -999.0;
    nilaiKelembapanUdara = -1.0;
  }

  if (bmpAktif) {
    // BMP280 mengembalikan Pascal, dibagi 100 untuk hPa
    nilaiTekanan = bmp.readPressure() / 100.0;
    // Jika AHT20 gagal, pakai suhu dari BMP280 sebagai cadangan
    if (!ahtAktif) {
      nilaiSuhu = bmp.readTemperature();
    }
  } else {
    nilaiTekanan = -1.0;
  }
}
#endif

// ============================================================
//  KONTROL RELAY
// ============================================================
void nyalakanPompa() {
  if (MODE_KALIBRASI) {
    matikanPompa();
    return;
  }
  digitalWrite(PIN_RELAY, RELAY_ACTIVE_LOW ? LOW : HIGH);
  digitalWrite(PIN_LED, HIGH);
}

void matikanPompa() {
  digitalWrite(PIN_RELAY, RELAY_ACTIVE_LOW ? HIGH : LOW);
  digitalWrite(PIN_LED, LOW);
}

// ============================================================
//  TAMPILAN
// ============================================================
void tampilkanStatus() {
  Serial.print(F("Sensor: "));
  Serial.print(nilaiSensor);
  Serial.print(F(" ("));
  Serial.print(hitungPersen(nilaiSensor));
  Serial.print(F("%)"));

#if PAKAI_BH1750
  Serial.print(F(" | Lux: "));
  if (nilaiCahaya >= 0) Serial.print(nilaiCahaya, 1);
  else Serial.print(F("N/A"));
#endif

#if PAKAI_AHT20_BMP280
  Serial.print(F(" | Suhu: "));
  if (nilaiSuhu > -900.0) { Serial.print(nilaiSuhu, 1); Serial.print(F("C")); }
  else Serial.print(F("N/A"));

  Serial.print(F(" | RH: "));
  if (nilaiKelembapanUdara >= 0) { Serial.print(nilaiKelembapanUdara, 1); Serial.print(F("%")); }
  else Serial.print(F("N/A"));

  Serial.print(F(" | Tek: "));
  if (nilaiTekanan >= 0) { Serial.print(nilaiTekanan, 1); Serial.print(F("hPa")); }
  else Serial.print(F("N/A"));
#endif

  Serial.print(F(" | "));
  Serial.print(namaKondisi());
  Serial.print(F(" | "));
  Serial.print(namaMode());
  Serial.print(F(" | Pompa: "));
  Serial.println(namaPompa());
}

void tampilkanPengaturan() {
  tulis(F("Ambang kering   : >= "));  tulisln(batasKering);
  if (PAKAI_HYSTERESIS) {
    tulis(F("Ambang basah    : <= "));  tulisln(batasBasah);
  } else {
    tulis(F("Pompa berhenti  : <  "));  tulisln(batasKering);
  }
}

const __FlashStringHelper* namaMode() {
  if (MODE_KALIBRASI) return F("KALIBRASI");
  switch (mode) {
    case MANUAL_ON:  return F("MANUAL");
    case MANUAL_OFF: return F("DIMATIKAN");
    default:         return F("OTOMATIS");
  }
}

const __FlashStringHelper* namaKondisi() {
  if (nilaiSensor >= batasKering) return F("KERING");
  if (!PAKAI_HYSTERESIS)          return F("CUKUP");
  if (nilaiSensor <= batasBasah)  return F("BASAH");
  return F("SEDANG");
}

const __FlashStringHelper* namaPompa() {
  if (MODE_KALIBRASI)      return F("DIKUNCI (kalibrasi)");
  if (status == MENYIRAM)  return F("MENYALA");
  if (status == ISTIRAHAT) return F("MATI (istirahat)");
  if (mode == MANUAL_OFF)  return F("MATI (dipaksa)");
  return F("MATI");
}

int hitungPersen(int nilai) {
  const int NILAI_KERING_TOTAL = 1015;
  const int NILAI_BASAH_TOTAL  = 340;
  long persen = map(nilai, NILAI_KERING_TOTAL, NILAI_BASAH_TOTAL, 0, 100);
  return (int)constrain(persen, 0, 100);
}
