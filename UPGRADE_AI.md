# Upgrade ke Decision Tree AI

## Perubahan yang Dilakukan

### 1. File Baru
- `model_siram.h` - Model Decision Tree AI (sudah disalin)

### 2. Library Tambahan
Tambahkan di Arduino IDE:
```
- Adafruit_AHTX0
- Adafruit_BMP280_Library  
- BH1750
```

Cara install: Arduino IDE -> Sketch -> Include Library -> Manage Libraries -> Cari dan install

### 3. Sensor Tambahan (I2C)
Semua sensor I2C menggunakan pin yang sama:
- **SDA** -> A4 (Arduino Uno/Nano)
- **SCL** -> A5 (Arduino Uno/Nano)
- **VCC** -> 5V
- **GND** -> GND

Sensor yang ditambahkan:
1. **AHT20** - Suhu & Kelembapan Udara
2. **BMP280** - Tekanan Udara  
3. **BH1750** - Intensitas Cahaya

### 4. Pin Mapping (TIDAK BERUBAH)
- Soil Moisture VCC: D7
- Soil Moisture AOUT: A0
- Relay: D8
- LED: D13
- Bluetooth RX: D2
- Bluetooth TX: D3

### 5. Fitur Baru
- **AI Decision Tree** - Menentukan durasi penyiraman (0/5/12 detik) berdasarkan:
  - Kelembapan tanah
  - Suhu udara
  - Kelembapan udara (RH)
  - Intensitas cahaya (lux)

- **Periode Penyerapan** - Setelah menyiram, sistem menunggu 10 menit

- **Fault Detection** - Jika 3x penyiraman tidak efektif, sistem masuk mode gangguan

- **Perintah Baru** - `R` untuk reset status gangguan

### 6. Cara Kerja
1. Sistem membaca semua sensor setiap 2 detik
2. AI menghitung durasi penyiraman optimal
3. Jika perlu siram (durasi >= 2 detik), pompa menyala
4. Setelah selesai, masuk periode resap 10 menit
5. Setelah resap, sistem cek apakah kelembapan naik
6. Jika 3x tidak efektif, masuk mode gangguan

### 7. Perintah Bluetooth
- `S` - Status lengkap semua sensor
- `N` - Nyalakan pompa manual (30 detik)
- `F` - Paksa pompa mati
- `A` - Kembali ke mode AI otomatis
- `R` - Reset status gangguan
- `K<nilai>` - Ubah ambang kering (tidak dipakai AI, hanya referensi)
- `B<nilai>` - Ubah ambang basah (tidak dipakai AI, hanya referensi)
- `?` - Bantuan

### 8. Fallback / Toleransi Kesalahan
Sistem tetap bisa bekerja walau ada sensor I2C yang gagal:
- Jika AHT20 gagal: pakai default suhu=28°C, RH=60%
- Jika BMP280 gagal: pakai default tekanan=1013 hPa
- Jika BH1750 gagal: pakai default lux=10000

Sistem akan memberikan warning tapi tetap operasional.

### 9. Kalibrasi
Sama seperti sebelumnya:
1. Set `MODE_KALIBRASI = true`
2. Upload dan buka Serial Monitor
3. Catat nilai ADC:
   - Tanah kering
   - Tanah basah
4. Isi `ADC_KERING` dan `ADC_BASAH`
5. Set `MODE_KALIBRASI = false`
6. Upload kembali

### 10. Testing
1. Upload code ke Arduino
2. Buka Serial Monitor (9600 baud)
3. Periksa:
   - Sensor I2C terdeteksi?
   - Nilai ADC tanah masuk akal?
   - AI memberikan rekomendasi durasi?
4. Test manual dengan perintah `N`
5. Test auto dengan membiarkan sistem berjalan

## File Code Lengkap
Lihat file `Project_Penyiraman.ino` yang sudah diupdate.

## Backup
File original disimpan di `Project_Penyiraman_backup.ino`
