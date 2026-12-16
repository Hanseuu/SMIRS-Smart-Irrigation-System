# ✅ UPGRADE SELESAI! 

## Sistem Penyiraman Otomatis dengan Decision Tree AI

File **Project_Penyiraman.ino** sudah berhasil diupgrade dengan Decision Tree AI!

---

## 📁 File Yang Dibuat/Diupdate

✅ `Project_Penyiraman.ino` - **File utama baru** (14KB, dengan AI)
✅ `model_siram.h` - **Model Decision Tree** (disalin dari smart_penyiraman_dt)
✅ `Project_Penyiraman_backup.ino` - Backup file original
✅ `Project_Penyiraman_old.ino` - File original kedua
✅ `UPGRADE_AI.md` - Dokumentasi upgrade
✅ `README_AI.md` - File ini

---

## 🎯 Fitur Baru

### 1. **Decision Tree AI**
- Prediksi durasi penyiraman: **0 detik** (tidak perlu), **5 detik** (sebentar), **12 detik** (lama)
- Berdasarkan 4 parameter:
  - Kelembapan tanah (%)
  - Suhu udara (°C)
  - Kelembapan udara / RH (%)
  - Intensitas cahaya (lux)

### 2. **Sensor Tambahan (I2C)**
- **AHT20** - Suhu & kelembapan udara
- **BMP280** - Tekanan udara
- **BH1750** - Intensitas cahaya

**Wiring I2C:**
- SDA → A4 (Arduino Uno/Nano)
- SCL → A5 (Arduino Uno/Nano)
- VCC → 5V
- GND → GND

### 3. **Periode Penyerapan**
- Setelah menyiram, sistem menunggu **10 menit**
- Memantau apakah kelembapan naik

### 4. **Fault Detection**
- Jika 3x penyiraman tidak efektif (kelembapan tidak naik >= 3%)
- Sistem masuk **mode gangguan**
- Pompa otomatis dinonaktifkan
- Peringatan: cek air/pompa/selang/sensor

### 5. **Perintah Baru**
- `R` - Reset status gangguan (setelah perbaikan)

---

## 📌 PIN Mapping (TIDAK BERUBAH)

| Komponen | Pin |
|----------|-----|
| Soil Moisture VCC | D7 |
| Soil Moisture AOUT | A0 |
| Relay | D8 |
| LED | D13 |
| Bluetooth RX | D2 |
| Bluetooth TX | D3 |
| I2C SDA | A4 |
| I2C SCL | A5 |

---

## 📚 Library Yang Diperlukan

Install via Arduino IDE → Sketch → Include Library → Manage Libraries:

1. **Adafruit AHTX0**
2. **Adafruit BMP280 Library**
3. **BH1750** (by Christopher Laws)

Library yang sudah ada:
- Wire (built-in)
- SoftwareSerial (built-in)

---

## 🚀 Cara Upload ke Arduino

### Langkah 1: Install Library
```
Arduino IDE → Tools → Manage Libraries
Cari dan install:
- Adafruit AHTX0
- Adafruit BMP280 Library
- BH1750
```

### Langkah 2: Buka Project
```
File → Open → Project_Penyiraman.ino
```

### Langkah 3: Verifikasi
```
Sketch → Verify/Compile
Pastikan tidak ada error
```

### Langkah 4: Upload
```
Tools → Board → Arduino Uno (atau Nano)
Tools → Port → (pilih port Arduino Anda)
Sketch → Upload
```

### Langkah 5: Monitor
```
Tools → Serial Monitor
Baud rate: 9600
```

---

## 📱 Perintah Bluetooth

| Perintah | Fungsi |
|----------|--------|
| `S` | Status lengkap semua sensor |
| `N` | Nyalakan pompa manual (30 detik) |
| `F` | Paksa pompa mati |
| `A` | Kembali ke mode AI otomatis |
| `R` | Reset status gangguan |
| `K<nilai>` | Ubah ambang kering (tidak dipakai AI) |
| `B<nilai>` | Ubah ambang basah (tidak dipakai AI) |
| `?` | Bantuan |

---

## ⚙️ Konfigurasi

### Kalibrasi Sensor Tanah
Edit di file .ino:
```cpp
const int ADC_KERING = 750;  // ADC saat tanah kering
const int ADC_BASAH  = 350;  // ADC saat tanah basah
```

### Mode Kalibrasi
```cpp
const bool MODE_KALIBRASI = false;  // ubah ke true untuk kalibrasi
```

Saat MODE_KALIBRASI = true:
- Relay dikunci (pompa tidak akan menyala)
- Sensor tetap dibaca dan ditampilkan
- Gunakan untuk mencari nilai ADC_KERING dan ADC_BASAH

---

## 🛡️ Fault Detection

Sistem otomatis mendeteksi masalah:

1. Setelah menyiram, tunggu 10 menit
2. Cek apakah kelembapan naik >= 3%
3. Jika tidak naik, counter gagal +1
4. Jika gagal 3x, masuk mode gangguan

**Penyebab umum:**
- Air dalam tangki habis
- Pompa rusak atau mati
- Selang tersumbat atau tercabut
- Sensor tanah lepas atau rusak

**Solusi:**
1. Perbaiki masalah
2. Kirim perintah `R` untuk reset
3. Sistem akan aktif kembali

---

## 🔧 Toleransi Kesalahan

Sistem tetap bekerja walau ada sensor I2C yang gagal:

| Sensor | Jika Gagal | Nilai Default |
|--------|------------|---------------|
| AHT20 | Pakai default | Suhu: 28°C, RH: 60% |
| BMP280 | Pakai default | Tekanan: 1013 hPa |
| BH1750 | Pakai default | Cahaya: 10000 lux |

Sistem akan memberikan warning tapi tetap operasional.

---

## 📊 Cara Kerja AI

1. Sistem membaca semua sensor setiap **2 detik**
2. Data dikirim ke **Decision Tree AI**
3. AI menentukan durasi penyiraman:
   - **0 detik** = Tanah masih cukup basah
   - **5 detik** = Perlu sedikit air
   - **12 detik** = Perlu banyak air
4. Jika durasi >= 2 detik, pompa menyala
5. Setelah selesai, masuk periode resap **10 menit**
6. Setelah resap, cek efektivitas

---

## 🧪 Testing

### Test 1: Sensor I2C
```
Upload → Buka Serial Monitor
Lihat output:
  [OK] AHT20
  [OK] BMP280
  [OK] BH1750
```

### Test 2: Sensor Tanah
```
Lihat output:
  ADC: (nilai) Tanah: (%)
Pastikan nilai ADC masuk akal (50-1000)
```

### Test 3: AI
```
Lihat output:
  AI: (durasi) detik
Pastikan AI memberikan rekomendasi
```

### Test 4: Manual
```
Kirim perintah: N
Pompa harus menyala 30 detik
```

### Test 5: Status
```
Kirim perintah: S
Lihat status lengkap semua sensor
```

---

## 🐛 Troubleshooting

### Sensor I2C tidak terdeteksi
- Cek koneksi SDA/SCL (A4/A5)
- Cek VCC dan GND
- Gunakan I2C scanner untuk cek alamat
- Sistem tetap jalan dengan nilai default

### Pompa tidak menyala
- Cek MODE_KALIBRASI = false
- Cek relay (D8)
- Cek RELAY_ACTIVE_LOW sesuai modul relay Anda
- Test manual dengan perintah `N`

### Bluetooth tidak connect
- Cek baud rate: 9600
- Cek pembagi tegangan di RXD (1k/2k)
- Cek koneksi TXD → D2, RXD → D3

### Mode gangguan terus menerus
- Cek air dalam tangki
- Cek pompa berfungsi
- Cek selang tidak tersumbat
- Cek sensor tanah terpasang dengan baik
- Kirim `R` setelah perbaikan

---

## 📈 Perbandingan dengan Versi Lama

| Fitur | Versi Lama | Versi AI |
|-------|------------|----------|
| Sensor | Soil Moisture saja | + AHT20, BMP280, BH1750 |
| Logika | Threshold sederhana | Decision Tree AI |
| Durasi | Fixed/unlimited | Dinamis (0/5/12s) |
| Periode resap | Tidak ada | 10 menit |
| Fault detection | Tidak ada | 3-strike system |
| Pin | D7, A0, D8, D2, D3 | Sama + I2C (A4/A5) |

---

## 💾 Backup

File original tersimpan di:
- `Project_Penyiraman_backup.ino` (backup pertama)
- `Project_Penyiraman_old.ino` (backup kedua)

Jika ingin kembali ke versi lama:
```bash
mv Project_Penyiraman.ino Project_Penyiraman_AI.ino
mv Project_Penyiraman_old.ino Project_Penyiraman.ino
```

---

## 📞 Support

Jika ada masalah:
1. Cek Serial Monitor untuk error message
2. Lihat troubleshooting di atas
3. Test sensor satu per satu
4. Gunakan MODE_KALIBRASI untuk debugging

---

**Upgrade selesai! Sistem siap digunakan!** 🎉

