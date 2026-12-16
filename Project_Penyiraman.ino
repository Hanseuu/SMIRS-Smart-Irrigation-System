/*
 * ============================================================
 *  SISTEM PENYIRAMAN OTOMATIS
 *  dengan kontrol Bluetooth BLE dari HP
 * ============================================================
 *  Board    : Arduino Uno R3
 *  Sensor   : Soil Moisture Sensor (analog output)
 *  Aktuator : Relay 1 channel -> Pompa air DC
 *  Bluetooth: HC-08 (BLE 4.0, chip CC2541)
 *  HP       : iOS maupun Android
 *
 *  CARA KERJA
 *  - Sensor dibaca tiap 1 detik (rata-rata beberapa sampel).
 *  - Tanah KERING  -> relay ON  -> pompa menyiram.
 *  - Tanah BASAH   -> relay OFF -> pompa berhenti.
 *  - Logika penyiraman berjalan di dalam Arduino. HP hanya untuk
 *    memantau dan override, sehingga tanaman tetap tersiram meski
 *    HP mati, jauh, atau aplikasinya ditutup.
 *
 *  WIRING
 *  ------------------------------------------------------------
 *  Soil Moisture Sensor
 *    VCC  -> D7      (sensor hanya diberi daya saat dibaca)
 *    GND  -> GND
 *    AOUT -> A0
 *
 *  Modul Relay
 *    VCC  -> 5V
 *    GND  -> GND
 *    IN   -> D8
 *    COM  -> kutub + baterai pompa
 *    NO   -> kabel + pompa
 *    (kutub - baterai pompa -> kabel - pompa)
 *
 *  Modul Bluetooth HC-08
 *    VCC  -> 5V
 *    GND  -> GND
 *    TXD  -> D2                 (keluaran modul, aman langsung)
 *    RXD  -> D3 lewat PEMBAGI TEGANGAN
 *
 *    PENTING: pin RXD HC-08 bekerja di logika 3,3V, sedangkan D3
 *    mengeluarkan 5V. Pasang pembagi tegangan:
 *
 *        D3 ---[ 1k ]---+--- RXD HC-08
 *                       |
 *                    [ 2k ]
 *                       |
 *                      GND
 *
 *    Sebagian papan breakout sudah punya penyesuai tegangan;
 *    periksa papanmu sebelum melewatkan langkah ini.
 *
 *  LED indikator -> D13 (LED bawaan board)
 *
 *  APLIKASI DI IPHONE
 *  ------------------------------------------------------------
 *  HC-08 memakai service UUID FFE0 dan characteristic FFE1, sama
 *  seperti HM-10, sehingga aplikasi berikut bisa dipakai:
 *    BLE Serial HM-10, Bluetooth Serial Connect, BLE Scanner,
 *    LightBlue.
 *
 *  CATATAN iOS: perangkat BLE TIDAK muncul di Settings > Bluetooth
 *  dan tidak perlu dipasangkan di sana. Koneksi dilakukan dari
 *  dalam aplikasi. Kalau dicari di Settings lalu tidak ketemu,
 *  itu normal.
 *
 *  DAFTAR PERINTAH DARI HP
 *  ------------------------------------------------------------
 *    S        minta status terkini
 *    N        nyalakan pompa secara manual
 *    F        paksa pompa mati
 *    A        kembali ke mode otomatis
 *    K<nilai> ubah ambang kering, contoh: K750
 *    B<nilai> ubah ambang basah,  contoh: B450
 *    ?        tampilkan bantuan
 *
 *  Huruf kecil juga diterima. Akhiri dengan Enter / newline.
 * ============================================================
 */

// ------------------- SAKELAR BLUETOOTH ----------------------
// Memakai #define, bukan const bool, karena nilainya dipakai oleh
// praprosesor. Dengan begitu pustaka SoftwareSerial benar-benar
// tidak ikut dikompilasi saat Bluetooth dimatikan.
//   1 = Bluetooth aktif
//   0 = Bluetooth dimatikan, perilaku kembali seperti versi awal
#define PAKAI_BLUETOOTH 1

#if PAKAI_BLUETOOTH
  #include <SoftwareSerial.h>
#endif

// ------------------- SAKELAR SENSOR CAHAYA ------------------
// 1 = BH1750 aktif
// 0 = sensor cahaya dimatikan
//
// CATATAN: BH1750 memakai I2C. Pada Arduino Uno, pin I2C terkunci
// di A4 (SDA) dan A5 (SCL). Tidak bisa diubah ke pin lain tanpa
// pustaka Software I2C tambahan.
#define PAKAI_BH1750 1

#if PAKAI_BH1750
  #include <Wire.h>
  #include <BH1750.h>
#endif

// ------------------- KONFIGURASI PIN ------------------------
const uint8_t PIN_SENSOR      = A0;  // output analog sensor kelembapan
const uint8_t PIN_SENSOR_VCC  = 7;   // suplai daya sensor (anti korosi)
const uint8_t PIN_RELAY       = 8;   // input modul relay
const uint8_t PIN_LED         = 13;  // LED indikator pompa aktif

// BH1750 memakai I2C hardware: SDA = A4, SCL = A5 (tidak bisa diubah)

#if PAKAI_BLUETOOTH
  const uint8_t PIN_BT_RX = 2;       // ke TXD HC-08
  const uint8_t PIN_BT_TX = 3;       // ke RXD HC-08 (via pembagi tegangan)
  SoftwareSerial bluetooth(PIN_BT_RX, PIN_BT_TX);
#endif

#if PAKAI_BH1750
  BH1750 lightMeter;
#endif

// HC-08 keluar pabrik dengan baud 9600.
const long BAUD_SERIAL    = 9600;
const long BAUD_BLUETOOTH = 9600;

// Sebagian besar modul relay bersifat ACTIVE LOW:
// LOW = relay ON, HIGH = relay OFF.
// Kalau relay kamu kebalik (nyala terus saat boot), ubah ke false.
const bool RELAY_ACTIVE_LOW = true;

// ------------------- MODE KALIBRASI -------------------------
// true  = relay DIKUNCI MATI. Sensor tetap dibaca dan dicetak,
//         tapi pompa tidak akan pernah menyala. Dipakai untuk
//         mencari nilai ambang dengan aman, dan untuk menguji
//         sensor tanpa risiko brownout.
// false = mode operasi normal, pompa bekerja otomatis.
const bool MODE_KALIBRASI = false;

// ------------------- AMBANG BATAS ---------------------------
// Sensor analog: nilai BESAR = tanah kering, nilai KECIL = basah.
//
// Hasil pengukuran nyata pada sensor ini:
//   - probe di udara / tanah tanpa kelembapan : 1010 - 1016
//   - probe pada kondisi basah                :  337 -  440
//
// Sengaja variabel, bukan const, supaya bisa diubah dari HP lewat
// perintah K dan B. Perubahan itu hanya tersimpan di RAM dan
// kembali ke nilai awal setiap board dinyalakan ulang.
int batasKering = 750;  // >= nilai ini -> tanah dianggap kering
int batasBasah  = 450;  // <= nilai ini -> tanah dianggap basah

// ------------------- CARA MENENTUKAN BERHENTI ---------------
// false = AMBANG TUNGGAL. Relay ikut kondisi kering apa adanya:
//         nilai >= batasKering  -> pompa ON
//         nilai <  batasKering  -> pompa OFF
//         batasBasah tidak dipakai sama sekali.
//
// true  = HYSTERESIS (dua ambang). Pompa menyala di batasKering
//         dan baru berhenti setelah turun sampai batasBasah.
//
// Ambang tunggal lebih mudah dipahami, tapi kalau nilai sensor
// bergetar di sekitar batasKering, relay bisa klik-klik cepat.
// Kalau itu terjadi, kembalikan ke true.
const bool PAKAI_HYSTERESIS = false;

// ------------------- PENGATURAN WAKTU -----------------------
const unsigned long INTERVAL_BACA  = 1000UL;        // baca sensor tiap 1 detik
const unsigned long INTERVAL_KIRIM = 3000UL;        // kirim status ke HP tiap 3 detik
const unsigned long DURASI_MAKS    = 30UL * 1000UL; // batas pompa per sesi otomatis
const unsigned long JEDA_ISTIRAHAT = 60UL * 1000UL; // jeda setelah batas durasi
const unsigned long DURASI_MANUAL  = 60UL * 1000UL; // batas pompa saat manual dari HP
const unsigned long JEDA_PERINTAH  = 120UL;         // ambang "perintah selesai" tanpa Enter
const uint8_t       JUMLAH_SAMPEL  = 10;            // sampel per pembacaan
const unsigned long WAKTU_STABIL   = 50UL;          // tunggu sensor stabil (ms)

// ------------------- PROTEKSI DURASI ------------------------
// Berlaku untuk MODE OTOMATIS saja.
// true  = pompa dibatasi DURASI_MAKS, lalu istirahat JEDA_ISTIRAHAT.
// false = pompa menyala terus selama tanah masih kering.
//
// PERINGATAN untuk mode false: kalau sensor tidak pernah mencapai
// kondisi basah -- probe tercabut, air habis, selang tersumbat --
// pompa menyala tanpa batas waktu. Risikonya pompa terbakar karena
// berputar kering, tanaman kebanjiran, dan baterai terkuras.
//
// Perintah manual dari HP TIDAK bergantung sakelar ini. Mode manual
// selalu dibatasi DURASI_MANUAL, apa pun nilainya di sini.
const bool PAKAI_PROTEKSI_DURASI = false;

// ------------------- STATUS SISTEM --------------------------
enum StatusSistem {
  SIAGA,       // memantau, pompa mati
  MENYIRAM,    // pompa menyala
  ISTIRAHAT    // pompa dipaksa mati karena batas durasi
};

enum ModeKerja {
  OTOMATIS,    // sensor yang memutuskan
  MANUAL_ON,   // dipaksa menyala dari HP
  MANUAL_OFF   // dipaksa mati dari HP
};

StatusSistem  status = SIAGA;
ModeKerja     mode   = OTOMATIS;

int           nilaiSensor      = 0;
float         nilaiCahaya      = 0.0;  // dalam lux
unsigned long waktuBacaAkhir   = 0;
unsigned long waktuKirimAkhir  = 0;
unsigned long waktuMulaiPompa  = 0;
unsigned long waktuMulaiJeda   = 0;
unsigned long waktuMulaiManual = 0;

// Penampung perintah. Sengaja kecil agar hemat RAM.
// Perintah bisa datang dari dua sumber, dan masing-masing butuh
// penampung sendiri supaya tidak saling menimpa kalau keduanya
// mengirim pada saat yang sama.
char          bufUSB[12];
uint8_t       panjangUSB = 0;
unsigned long charAkhirUSB = 0;

#if PAKAI_BLUETOOTH
  char          bufBT[12];
  uint8_t       panjangBT = 0;
  unsigned long charAkhirBT = 0;
#endif

// ============================================================
//  KELUARAN GANDA
// ============================================================
// Semua pesan dikirim ke Serial Monitor sekaligus ke HP, supaya
// keduanya menampilkan hal yang sama tanpa penulisan dua kali.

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

void tulisln(unsigned long v) {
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

  // Pastikan pompa MATI sejak awal, sebelum apa pun berjalan.
  matikanPompa();
  digitalWrite(PIN_SENSOR_VCC, LOW);

#if PAKAI_BH1750
  // Inisialisasi I2C hardware (SDA = A4, SCL = A5)
  Wire.begin();
  
  if (lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE)) {
    tulisln(F("BH1750 terdeteksi dan siap (SDA=A4, SCL=A5)."));
  } else {
    tulisln(F("[PERINGATAN] BH1750 tidak terdeteksi."));
    tulisln(F("Periksa koneksi SDA=A4, SCL=A5, VCC=5V, GND=GND."));
    tulisln(F("Sistem tetap berjalan tanpa data cahaya."));
  }
#endif

  tulisln(F("============================================"));
  tulisln(F(" SISTEM PENYIRAMAN OTOMATIS - SIAP"));
  tulisln(F("============================================"));

  if (PAKAI_HYSTERESIS) {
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

  // Beri jeda agar sensor dan modul relay stabil setelah power on.
  delay(2000);
}

// ============================================================
//  LOOP UTAMA
// ============================================================
void loop() {
  unsigned long sekarang = millis();

  // Layani perintah lebih dulu agar terasa responsif.
  // Perintah dari Serial Monitor selalu dilayani, sehingga seluruh
  // fitur bisa diuji lewat kabel USB tanpa modul Bluetooth apa pun.
  bacaPerintah(Serial, bufUSB, panjangUSB, charAkhirUSB, sekarang);

#if PAKAI_BLUETOOTH
  bacaPerintah(bluetooth, bufBT, panjangBT, charAkhirBT, sekarang);
#endif

  // Baca sensor secara berkala tanpa memblokir program.
  if (sekarang - waktuBacaAkhir >= INTERVAL_BACA) {
    waktuBacaAkhir = sekarang;
    nilaiSensor = bacaKelembapan();
    
#if PAKAI_BH1750
    nilaiCahaya = bacaCahaya();
#endif
    
    jalankanLogika(sekarang);
    tampilkanStatus();
  }

#if PAKAI_BLUETOOTH
  // Kirim ringkasan berkala ke HP supaya tampilan app ikut hidup.
  if (sekarang - waktuKirimAkhir >= INTERVAL_KIRIM) {
    waktuKirimAkhir = sekarang;
    kirimRingkasanKeHP();
  }
#endif

  // Pengaman durasi diperiksa setiap iterasi, bukan hanya saat
  // baca sensor, supaya pompa berhenti tepat waktu.
  periksaBatasDurasi(sekarang);
}

// ============================================================
//  PERINTAH
// ============================================================
// Perintah diterima dari dua sumber dengan penanganan identik:
//   1. Serial USB  -> lewat Serial Monitor di komputer
//   2. Bluetooth   -> lewat HP, bila PAKAI_BLUETOOTH aktif
//
// Memakai Stream& agar satu fungsi melayani keduanya. Stream adalah
// kelas induk dari HardwareSerial maupun SoftwareSerial.
void bacaPerintah(Stream &io, char *buf, uint8_t &panjang,
                  unsigned long &charAkhir, unsigned long sekarang) {
  while (io.available()) {
    char c = io.read();
    charAkhir = sekarang;

    // Enter / newline mengakhiri perintah secara eksplisit.
    if (c == '\n' || c == '\r') {
      if (panjang > 0) {
        buf[panjang] = '\0';
        prosesPerintah(buf, sekarang);
        panjang = 0;
      }
      continue;
    }

    if (c == ' ') continue;  // agar "K 750" tetap terbaca

    if (panjang < 11) {
      buf[panjang++] = c;
    } else {
      panjang = 0;
      tulisln(F("[ERR] Perintah terlalu panjang."));
    }
  }

  // Banyak aplikasi BLE terminal tidak mengirim karakter baris baru.
  // Kalau tidak ada karakter susulan selama JEDA_PERINTAH, anggap
  // perintah sudah lengkap dan jalankan. Tanpa ini, perintah dari
  // aplikasi semacam itu akan terlihat tidak direspons sama sekali.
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
// Baris padat, enak dibaca di layar HP. Hanya ke Bluetooth, supaya
// Serial Monitor tidak kebanjiran baris ganda.
void kirimRingkasanKeHP() {
  bluetooth.print(F("["));
  bluetooth.print(namaMode());
  bluetooth.print(F("] "));
  bluetooth.print(nilaiSensor);
  bluetooth.print(F(" ("));
  bluetooth.print(hitungPersen(nilaiSensor));
  bluetooth.print(F("%)"));
  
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
#endif  // PAKAI_BLUETOOTH

void kirimStatusLengkap() {
  tulisln(F("--------------------------------------------"));
  tulis(F("Nilai sensor : "));  tulisln(nilaiSensor);
  tulis(F("Kelembapan   : "));  tulis(hitungPersen(nilaiSensor));
  tulisln(F("%"));
  
#if PAKAI_BH1750
  tulis(F("Cahaya       : "));
  if (nilaiCahaya >= 0) {
    Serial.print(nilaiCahaya, 1);
#if PAKAI_BLUETOOTH
    bluetooth.print(nilaiCahaya, 1);
#endif
    tulisln(F(" lux"));
  } else {
    tulisln(F("N/A (sensor tidak merespons)"));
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
  // Mode kalibrasi mengunci relay, apa pun cara penentuannya.
  if (MODE_KALIBRASI) return;

  // Perintah manual dari HP tidak boleh diganggu keputusan sensor.
  if (mode != OTOMATIS) return;

  // ---- MODE AMBANG TUNGGAL ----
  // Selama sensor masih membaca kering, relay tetap ON.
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

  // ---- MODE HYSTERESIS (dua ambang) ----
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
  // Batas untuk perintah manual dari HP. Selalu aktif, tidak
  // bergantung PAKAI_PROTEKSI_DURASI, karena inilah pengaman
  // kalau perintah manual terlupakan atau HP keluar jangkauan.
  if (mode == MANUAL_ON && (sekarang - waktuMulaiManual >= DURASI_MANUAL)) {
    matikanPompa();
    status = SIAGA;
    mode   = OTOMATIS;
    tulisln(F("[PROTEKSI] Batas manual tercapai."));
    tulisln(F("[PROTEKSI] Pompa dimatikan, kembali ke OTOMATIS."));
    return;
  }
#endif

  // Batas untuk mode otomatis.
  if (!PAKAI_PROTEKSI_DURASI) return;
  if (mode != OTOMATIS) return;

  if (status == MENYIRAM && (sekarang - waktuMulaiPompa >= DURASI_MAKS)) {
    matikanPompa();
    status = ISTIRAHAT;
    waktuMulaiJeda = sekarang;
    tulisln(F("[PROTEKSI] Durasi maksimal tercapai."));
    tulisln(F("[PROTEKSI] Pompa dimatikan, masuk mode istirahat."));
    tulisln(F("[PROTEKSI] Cek: air habis? sensor lepas? selang tersumbat?"));
  }
}

// ============================================================
//  PEMBACAAN SENSOR
// ============================================================
// Sensor diberi daya hanya saat dibaca. Pada sensor resistif, ini
// sangat mengurangi korosi elektroda dan juga menghemat baterai.
int bacaKelembapan() {
  digitalWrite(PIN_SENSOR_VCC, HIGH);
  delay(WAKTU_STABIL);

  analogRead(PIN_SENSOR);  // buang pembacaan pertama (ADC belum stabil)

  long total = 0;
  for (uint8_t i = 0; i < JUMLAH_SAMPEL; i++) {
    total += analogRead(PIN_SENSOR);
    delay(5);
  }

  digitalWrite(PIN_SENSOR_VCC, LOW);

  return (int)(total / JUMLAH_SAMPEL);
}

#if PAKAI_BH1750
// Membaca intensitas cahaya dari BH1750 dalam satuan lux.
// Mengembalikan -1 bila sensor tidak merespons.
float bacaCahaya() {
  float lux = lightMeter.readLightLevel();
  
  // BH1750 mengembalikan -1 atau -2 bila gagal membaca
  if (lux < 0) {
    return -1.0;
  }
  
  return lux;
}
#endif

// ============================================================
//  KONTROL RELAY
// ============================================================
void nyalakanPompa() {
  // Pengaman lapis kedua: apa pun yang terjadi di logika di atas,
  // relay tidak boleh aktif selama mode kalibrasi.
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
// Baris status untuk Serial Monitor, tercetak tiap kali sensor
// dibaca. HP menerima versi ringkasnya lewat kirimRingkasanKeHP().
void tampilkanStatus() {
  Serial.print(F("Sensor: "));
  Serial.print(nilaiSensor);
  Serial.print(F("  |  Kelembapan: "));
  Serial.print(hitungPersen(nilaiSensor));
  Serial.print(F("%"));
  
#if PAKAI_BH1750
  Serial.print(F("  |  Cahaya: "));
  if (nilaiCahaya >= 0) {
    Serial.print(nilaiCahaya, 1);
    Serial.print(F(" lux"));
  } else {
    Serial.print(F("N/A"));
  }
#endif
  
  Serial.print(F("  |  Kondisi: "));
  Serial.print(namaKondisi());
  Serial.print(F("  |  Mode: "));
  Serial.print(namaMode());
  Serial.print(F("  |  Pompa: "));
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

// Konversi nilai ADC mentah menjadi persentase kelembapan.
// Nilai sensor besar = kering, jadi skalanya dibalik.
// Hanya alat bantu baca; keputusan penyiraman tetap memakai
// nilai ADC mentah.
int hitungPersen(int nilai) {
  // Dua nilai acuan ini berasal dari pengukuran nyata sensor,
  // bukan perkiraan, sehingga persentasenya masuk akal.
  const int NILAI_KERING_TOTAL = 1015;  // terukur saat probe di udara
  const int NILAI_BASAH_TOTAL  = 340;   // terukur saat probe basah

  long persen = map(nilai, NILAI_KERING_TOTAL, NILAI_BASAH_TOTAL, 0, 100);
  return (int)constrain(persen, 0, 100);
}

/*
 * ============================================================
 *  PANDUAN KALIBRASI
 * ============================================================
 *  1. Set MODE_KALIBRASI = true, lalu upload. Relay terkunci
 *     sehingga aman, dan sensor tetap dibaca.
 *  2. Buka Serial Monitor (baud 9600) atau aplikasi BLE di HP.
 *  3. Catat nilai "Sensor:" pada tiga kondisi:
 *       a. probe di udara / tanah sangat kering
 *       b. probe tertancap di tanah dengan kelembapan ideal
 *       c. probe dicelup air
 *  4. Isi batasKering dan batasBasah. Beri selisih minimal
 *     200-300 agar hysteresis bekerja.
 *  5. Sesuaikan NILAI_KERING_TOTAL dan NILAI_BASAH_TOTAL pada
 *     hitungPersen() dengan hasil 3a dan 3c.
 *  6. Kembalikan MODE_KALIBRASI = false.
 *
 *  Saat Bluetooth aktif, ambang juga bisa dicoba-coba langsung
 *  dari HP lewat perintah K dan B tanpa upload ulang. Nilainya
 *  tidak permanen -- untuk itu perlu disimpan ke EEPROM.
 *
 *  CATATAN PENTING SOAL DAYA
 *  - Pompa air JANGAN disuplai dari pin 5V atau VIN Arduino.
 *    Arus start pompa bisa melebihi 1 A, sedangkan jalur 5V Uno
 *    hanya sanggup sekitar 0,5 A. Tegangan kolaps dan board
 *    mengalami brownout. Gejalanya khas: keluaran serial
 *    terpotong di tengah baris tepat setelah relay diaktifkan.
 *  - Gunakan baterai terpisah untuk pompa, diputus-sambung oleh
 *    kontak relay lewat terminal COM dan NO.
 *  - Samakan GND Arduino dengan GND modul relay. GND baterai
 *    pompa tidak perlu disatukan, karena kontak relay sudah
 *    mengisolasi kedua rangkaian.
 *  - Pasang dioda flyback (1N4007) paralel dengan pompa DC bila
 *    pompa tidak punya proteksi internal.
 *
 *  TROUBLESHOOTING UMUM
 *  - Pompa nyala terus sejak board dinyalakan:
 *      ubah RELAY_ACTIVE_LOW menjadi false. Pembeda cepat: bila
 *      LED D13 mati sementara relay menyala, polaritasnya salah.
 *  - Nilai sensor mentok di 1014-1023:
 *      probe belum tertancap, kabel A0 lepas, atau dua kabel
 *      antara probe dan modul sensor longgar.
 *  - Pompa klik-klik cepat:
 *      set PAKAI_HYSTERESIS = true.
 *  - Serial Monitor menampilkan karakter acak:
 *      baud rate bukan 9600.
 *
 *  TROUBLESHOOTING BLUETOOTH
 *  - HC-08 tidak terlihat di Settings > Bluetooth iPhone:
 *      normal. Perangkat BLE dihubungkan dari dalam aplikasi.
 *  - Aplikasi tersambung tapi tidak ada data:
 *      pastikan aplikasi memakai characteristic FFE1, dan
 *      aktifkan Notify agar data dari Arduino terkirim.
 *  - Data dari HP berupa karakter acak:
 *      baud HC-08 bukan 9600. Periksa dengan perintah AT+BAUD.
 *  - Perintah dari HP tidak direspons:
 *      cek silang kabel. TXD modul ke D2, RXD modul ke D3.
 *  - Modul panas atau mati:
 *      pembagi tegangan di jalur D3 ke RXD belum dipasang.
 * ============================================================
 */
