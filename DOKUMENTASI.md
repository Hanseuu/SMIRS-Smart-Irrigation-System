# Sistem Penyiraman Otomatis Berbasis Arduino Uno R3

Dokumentasi teknis sistem penyiraman tanaman otomatis dengan sensor kelembapan
tanah, relay, pompa air DC, dan kontrol jarak jauh lewat Bluetooth.

---

## 1. Ringkasan

Sistem membaca kelembapan tanah secara berkala. Ketika tanah terdeteksi kering,
relay mengaktifkan pompa air. Ketika tanah sudah cukup basah, relay memutus
aliran dan pompa berhenti.

Seluruh pengambilan keputusan berjalan di dalam mikrokontroler. HP atau komputer
hanya berfungsi memantau dan melakukan override, sehingga tanaman tetap tersiram
meski HP mati, berada jauh, atau aplikasinya ditutup.

| Item | Keterangan |
|---|---|
| Board | Arduino Uno R3 (ATmega328P) |
| Bahasa | C++ (Arduino framework) |
| Berkas utama | `Project_Penyiraman.ino` (776 baris) |
| Baud rate serial | 9600 |
| Sumber perintah | Serial USB dan Bluetooth |

### Struktur berkas

| Berkas | Isi |
|---|---|
| `Project_Penyiraman.ino` | Program utama |
| `DOKUMENTASI.md` | Dokumentasi teknis (berkas ini) |
| `PANDUAN_BLUETOOTH.md` | Panduan langkah demi langkah kontrol dari HP |
| `wiring.svg` | Diagram pengkabelan, gaya skematik |
| `wiring_ilustrasi.svg` | Diagram pengkabelan, gaya ilustrasi komponen |

Berkas ini bersifat **rujukan** — disusun menurut topik. Untuk urutan kerja dari
nol sampai bisa mengirim perintah dari HP, gunakan `PANDUAN_BLUETOOTH.md` yang
disusun menurut langkah. Untuk hal-hal khusus antarmuka web, termasuk syarat
Android dan cara membaca log, lihat `web/README.md`.

### Antarmuka web daring

Antarmuka web sudah ter-deploy di GitHub Pages dan dapat dibuka dari perangkat
mana pun yang memakai Chrome atau Edge:

```
https://marsianuswilliamchristantio.github.io/Penyiraman-Otomatis-Iot/
```

### Penggunaan memori

Dukungan Bluetooth dikendalikan satu sakelar praprosesor di baris 87:

```cpp
#define PAKAI_BLUETOOTH 1   // 1 = aktif, 0 = dimatikan
```

Sakelar ini memakai `#define`, bukan `const bool`, karena nilainya dibaca oleh
praprosesor. Dengan begitu pustaka `SoftwareSerial` benar-benar tidak ikut
dikompilasi saat Bluetooth dimatikan, bukan sekadar tidak dipakai.

| Konfigurasi | Flash | RAM |
|---|---|---|
| `PAKAI_BLUETOOTH 0` | 5730 byte (17%) | 223 byte (10%) |
| `PAKAI_BLUETOOTH 1` | 7872 byte (24%) | 365 byte (17%) |

Batas Uno R3 adalah 32256 byte flash dan 2048 byte RAM.

---

## 2. Kebutuhan Perangkat

### Perangkat keras

| Komponen | Jumlah | Catatan |
|---|---|---|
| Arduino Uno R3 | 1 | Varian klon dengan chip USB CH340 juga bisa |
| Soil moisture sensor | 1 | Modul dengan keluaran analog |
| Modul relay 1 channel | 1 | Tipe 5V, umumnya *active low* |
| Pompa air DC | 1 | Sesuaikan voltase dengan baterainya |
| Baterai untuk pompa | 1 | **Wajib terpisah** dari daya Arduino |
| Baterai 9V / powerbank | 1 | Sumber daya Arduino |
| Modul Bluetooth serial | 1 | Opsional. Lihat bab 12 soal pemilihan tipe |
| Resistor 1 kΩ dan 2 kΩ | 1 set | Pembagi tegangan jalur RXD modul |
| Dioda 1N4007 | 1 | Opsional, flyback untuk pompa DC |
| Kabel jumper | — | Secukupnya |

Modul Bluetooth bersifat opsional. Tanpa modul itu, seluruh fitur tetap dapat
dikendalikan lewat kabel USB.

### Perangkat lunak

- Arduino IDE 2.x, atau `arduino-cli`
- Core `arduino:avr` (versi 1.8.8 saat dokumentasi ini dibuat)
- Driver USB CH340 sudah tersedia bawaan di macOS 11 ke atas. **Jangan**
  memasang driver CH34x pihak ketiga, karena menimbulkan konflik.

---

## 3. Skema Pengkabelan

### Diagram

Tersedia dua versi dengan tujuan berbeda. Keduanya menggambarkan rangkaian yang
sama.

**Versi skematik** — kotak berlabel, menekankan hubungan antar pin. Berguna saat
menelusuri jalur dan memeriksa sambungan satu per satu.

![Skema wiring sistem penyiraman otomatis](wiring.svg)

**Versi ilustrasi** — komponen digambar menyerupai bentuk aslinya. Berguna saat
merakit, karena bentuk pada gambar dapat dicocokkan langsung dengan barang di
tangan.

![Ilustrasi rangkaian sistem penyiraman otomatis](wiring_ilustrasi.svg)

Pada versi ilustrasi, komponen dikelompokkan menurut perannya:

| Peran | Komponen |
|---|---|
| Sensor | Modul kelembapan tanah dan probenya |
| Mikrokontroler | Arduino Uno R3 |
| Aktuator | Modul relay dan pompa air DC |
| Komunikasi | Modul Bluetooth serial |
| Sumber daya | Baterai 9V untuk Arduino, baterai terpisah untuk pompa |

Format SVG dipilih agar tetap tajam saat diperbesar maupun dicetak, dan isinya
dapat disunting sebagai teks biasa.

Untuk melihatnya, buka berkas `.svg` lalu gunakan pratinjau, atau buka berkas
dokumentasi ini dalam mode preview markdown (`Cmd+Shift+V`).

### Ringkasan jalur

```mermaid
flowchart LR
    PROBE[Probe<br/>di dalam tanah]
    SENSOR[Modul Sensor<br/>Kelembapan]
    UNO[Arduino Uno R3]
    BT[Modul Bluetooth<br/>Serial]
    HP[HP / Laptop]
    RELAY[Modul Relay<br/>1 Channel 5V]
    POMPA[Pompa Air DC]
    BAT9[Baterai 9V<br/>daya Arduino]
    BATP[Baterai Pompa<br/>terpisah]
    USB[Komputer<br/>Serial Monitor]

    PROBE --- SENSOR
    SENSOR -- "VCC ke D7" --> UNO
    SENSOR -- "GND ke GND" --> UNO
    SENSOR -- "AOUT ke A0" --> UNO
    BAT9 -- "DC jack" --> UNO

    UNO -- "D2 dan D3" --> BT
    BT -. "gelombang radio" .-> HP
    UNO -. "kabel USB" .-> USB

    UNO -- "D8 ke IN" --> RELAY
    UNO -- "5V ke VCC" --> RELAY
    UNO -- "GND ke GND" --> RELAY

    BATP -- "kutub + ke COM" --> RELAY
    RELAY -- "NO ke kabel +" --> POMPA
    POMPA -- "kabel - ke kutub -" --> BATP

    subgraph KONTROL["Sisi kontrol — 5V, arus kecil"]
        PROBE
        SENSOR
        UNO
        BT
        BAT9
    end

    subgraph BEBAN["Sisi beban — arus besar, diisolasi kontak relay"]
        POMPA
        BATP
    end
```

Kedua subgraf di atas tidak terhubung secara listrik. Relay berfungsi sebagai
saklar mekanis, dan kontaknya memisahkan rangkaian kontrol dari rangkaian beban.
Itulah sebabnya pompa boleh memakai 12V sementara Arduino tetap di 5V.

Terminal `NO` berarti *normally open*: saat relay tidak aktif, jalur pompa
terputus. Bila kabel pompa dipasang di `NC`, perilakunya terbalik — pompa
menyala ketika sistem sedang diam.

### Sensor kelembapan tanah

| Pin sensor | Tujuan | Alasan |
|---|---|---|
| `VCC` | Arduino **D7** | Bukan ke 5V. Sensor hanya diberi daya saat dibaca. |
| `GND` | Arduino **GND** | Ground bersama |
| `AOUT` | Arduino **A0** | Keluaran analog |

Suplai sensor diambil dari pin digital, bukan dari 5V permanen. Pada sensor
resistif, arus DC yang terus mengalir menyebabkan elektrolisis sehingga
elektroda terkorosi dan pembacaan menyimpang dalam hitungan minggu. Dengan pola
ini sensor hanya aktif sekitar 100 ms per siklus baca, sehingga jauh lebih awet
dan lebih hemat baterai.

### Modul relay

| Pin relay | Tujuan |
|---|---|
| `VCC` | Arduino **5V** |
| `GND` | Arduino **GND** |
| `IN` | Arduino **D8** |
| `COM` | Kutub **+** baterai pompa |
| `NO` | Kabel **+** pompa |
| `NC` | Tidak dipakai |

Kutub **−** baterai pompa tersambung langsung ke kabel **−** pompa.

### Modul Bluetooth serial

Hanya diperlukan bila `PAKAI_BLUETOOTH` bernilai `1`. Pengkabelannya **identik**
untuk HC-06, HC-08, HM-10, maupun AT-09, karena semuanya berperan sebagai
jembatan serial transparan.

| Pin modul | Tujuan | Catatan |
|---|---|---|
| `VCC` | Arduino **5V** | Papan breakout umumnya aman di 5V |
| `GND` | Arduino **GND** | |
| `TXD` | Arduino **D2** | Aman tersambung langsung |
| `RXD` | Arduino **D3** | **Wajib** lewat pembagi tegangan |

Pin `RXD` modul bekerja di logika 3,3V sedangkan D3 mengeluarkan 5V, sehingga
perlu pembagi tegangan:

```
D3 ---[ 1k ]---+--- RXD modul
               |
            [ 2k ]
               |
              GND
```

Rumusnya `Vout = 5V x R2 / (R1 + R2)`, target sekitar 3,3V. Kombinasi lain yang
juga sesuai: 1 kΩ dengan 1,8 kΩ, 2,2 kΩ dengan 4,7 kΩ, atau 10 kΩ dengan 20 kΩ.

Arah sebaliknya, dari `TXD` modul ke D2, aman tanpa tambahan karena 3,3V sudah
cukup tinggi untuk dibaca sebagai logika HIGH oleh Uno.

**Jangan tertukar.** `TXD` modul harus ke D2 dan `RXD` modul ke D3 — menyilang,
bukan sejajar. Bila tertukar, gejalanya senyap total di kedua arah, bukan
setengah jalan.

Pin serial perangkat keras Uno (D0 dan D1) sengaja tidak dipakai karena sudah
digunakan USB dan Serial Monitor. Komunikasi Bluetooth memakai `SoftwareSerial`
di D2 dan D3, sehingga Serial Monitor tetap berfungsi bersamaan. Pin D13 untuk
LED indikator juga tidak terganggu, karena Bluetooth tidak memakai SPI.

### Pemisahan jalur daya

Rangkaian terbagi dua dan tidak saling tersambung secara listrik:

- **Sisi kontrol** — Arduino, sensor, modul Bluetooth, dan coil relay. Bekerja
  di 5V dengan arus kecil.
- **Sisi beban** — baterai dan pompa. Arus besar, diisolasi oleh kontak relay.

GND baterai pompa **tidak perlu** disatukan dengan GND Arduino. Yang disatukan
hanya GND sisi kontrol relay.

> **Peringatan**
> Pompa tidak boleh mengambil daya dari pin 5V atau VIN Arduino. Arus start
> pompa DC dapat melebihi 1 A, sedangkan jalur 5V Uno dari USB hanya sanggup
> sekitar 0,5 A. Akibatnya tegangan kolaps dan ATmega328P mengalami *brownout*.
>
> Gejalanya khas dan mudah dikenali: keluaran serial terpotong di tengah baris
> tepat setelah relay diaktifkan, lalu board diam atau restart berulang.

---

## 4. Peta Pin

| Konstanta | Pin | Arah | Fungsi |
|---|---|---|---|
| `PIN_SENSOR` | A0 | input analog | Pembacaan kelembapan |
| `PIN_SENSOR_VCC` | D7 | output | Suplai sensor yang dapat dimatikan |
| `PIN_RELAY` | D8 | output | Kontrol relay |
| `PIN_LED` | D13 | output | Indikator, memakai LED bawaan board |
| `PIN_BT_RX` | D2 | input | Menerima dari `TXD` modul Bluetooth |
| `PIN_BT_TX` | D3 | output | Mengirim ke `RXD` modul Bluetooth |

LED D13 mencerminkan niat program, bukan kondisi fisik relay. Perbandingan
keduanya berguna untuk diagnosis: bila LED mati tetapi relay menyala, berarti
polaritas `RELAY_ACTIVE_LOW` salah.

---

## 5. Konfigurasi

Semua perilaku diatur melalui konstanta di bagian atas berkas.

### Sakelar mode

| Konstanta | Baris | Nilai | Arti |
|---|---|---|---|
| `PAKAI_BLUETOOTH` | 87 | `1` | `0` mematikan Bluetooth sepenuhnya, termasuk kompilasi pustakanya |
| `RELAY_ACTIVE_LOW` | 112 | `true` | `LOW` mengaktifkan relay. Ubah ke `false` bila relay menyala terus sejak board dinyalakan |
| `MODE_KALIBRASI` | 120 | `false` | `true` mengunci relay agar tidak pernah aktif, sementara sensor tetap dibaca |
| `PAKAI_HYSTERESIS` | 147 | `false` | `false` memakai satu ambang, `true` memakai dua ambang |
| `PAKAI_PROTEKSI_DURASI` | 171 | `false` | `true` membatasi durasi pompa per sesi otomatis |

### Ambang batas

| Variabel | Baris | Nilai | Keterangan |
|---|---|---|---|
| `batasKering` | 132 | 750 | Pompa menyala bila pembacaan ≥ nilai ini |
| `batasBasah` | 133 | 450 | Hanya dipakai bila `PAKAI_HYSTERESIS = true` |

Keduanya sengaja berupa variabel, bukan konstanta, agar dapat diubah dari HP
atau Serial Monitor lewat perintah `K` dan `B`. Perubahan itu hanya tersimpan di
RAM dan kembali ke nilai awal setiap board dinyalakan ulang.

### Pewaktuan

| Konstanta | Baris | Nilai | Keterangan |
|---|---|---|---|
| `INTERVAL_BACA` | 150 | 1000 ms | Jarak antar pembacaan sensor |
| `INTERVAL_KIRIM` | 151 | 3000 ms | Jarak pengiriman ringkasan ke HP |
| `DURASI_MAKS` | 152 | 30000 ms | Batas nyala pompa per sesi otomatis |
| `JEDA_ISTIRAHAT` | 153 | 60000 ms | Jeda setelah batas durasi tercapai |
| `DURASI_MANUAL` | 154 | 60000 ms | Batas nyala pompa pada mode manual |
| `JEDA_PERINTAH` | 155 | 120 ms | Ambang "perintah selesai" tanpa Enter |
| `JUMLAH_SAMPEL` | 156 | 10 | Sampel yang dirata-rata per pembacaan |
| `WAKTU_STABIL` | 157 | 50 ms | Tunggu sensor stabil setelah diberi daya |

---

## 6. Alur Kerja Program

### Dua dimensi status

Program memisahkan **mode kerja** dari **status pompa**.

`ModeKerja` menentukan siapa yang memegang kendali:

| Mode | Arti |
|---|---|
| `OTOMATIS` | Sensor yang memutuskan |
| `MANUAL_ON` | Dipaksa menyala dari HP atau Serial Monitor |
| `MANUAL_OFF` | Dipaksa mati dari HP atau Serial Monitor |

`StatusSistem` menentukan kondisi pompa saat ini:

| Status | Kondisi pompa | Keterangan |
|---|---|---|
| `SIAGA` | mati | Memantau, menunggu tanah kering |
| `MENYIRAM` | menyala | Sedang menyiram |
| `ISTIRAHAT` | mati | Dipaksa berhenti karena batas durasi |

Saat mode bukan `OTOMATIS`, fungsi `jalankanLogika()` langsung keluar tanpa
melakukan apa pun, sehingga keputusan sensor tidak mengganggu perintah manual.

### Mode ambang tunggal (konfigurasi aktif)

```
nilai >= batasKering  ->  relay ON
nilai <  batasKering  ->  relay OFF
```

Mudah dipahami, namun bila pembacaan bergetar di sekitar ambang, relay dapat
hidup-mati dengan cepat.

### Mode hysteresis

```
nilai >= batasKering  ->  relay ON
nilai <= batasBasah   ->  relay OFF
```

Dua ambang yang berbeda menciptakan zona mati di antara 450 dan 750. Di dalam
zona itu status tidak berubah, sehingga relay tidak berkedip akibat derau
sensor.

### Siklus `loop()`

1. Layani perintah dari Serial USB, lalu dari Bluetooth bila aktif.
2. Setiap `INTERVAL_BACA`, jalankan `bacaKelembapan()`, lalu `jalankanLogika()`,
   lalu `tampilkanStatus()`.
3. Setiap `INTERVAL_KIRIM`, kirim ringkasan padat ke Bluetooth.
4. Periksa batas durasi setiap iterasi, bukan hanya saat membaca sensor, agar
   pompa berhenti tepat waktu.

Seluruh pewaktuan memakai `millis()` tanpa `delay()` yang memblokir, kecuali
jeda singkat di dalam pembacaan sensor.

### Prosedur pembacaan sensor

Fungsi `bacaKelembapan()` melakukan:

1. Menyalakan `PIN_SENSOR_VCC`, menunggu `WAKTU_STABIL`.
2. Membuang satu pembacaan pertama, karena ADC belum stabil setelah berganti
   kanal.
3. Mengambil `JUMLAH_SAMPEL` pembacaan dan merata-ratakannya.
4. Mematikan kembali `PIN_SENSOR_VCC`.

### Lapisan pengaman

| Pengaman | Berlaku di | Dapat dimatikan? |
|---|---|---|
| `matikanPompa()` paling awal di `setup()` | saat board menyala | tidak |
| Kuncian `MODE_KALIBRASI` di `nyalakanPompa()` | mode kalibrasi | tidak, selama mode aktif |
| `DURASI_MANUAL` | mode manual | **tidak** |
| `DURASI_MAKS` dan `JEDA_ISTIRAHAT` | mode otomatis | ya, lewat `PAKAI_PROTEKSI_DURASI` |

Batas durasi manual sengaja selalu aktif dan tidak bergantung
`PAKAI_PROTEKSI_DURASI`. Inilah pengaman bila perintah manual terlupakan atau
pengguna keluar dari jangkauan Bluetooth.

---

## 7. Daftar Perintah

Perintah diterima dari dua sumber dengan penanganan identik: **Serial USB**
lewat Serial Monitor, dan **Bluetooth** lewat HP. Fungsi `bacaPerintah()`
menerima parameter `Stream&` sehingga satu fungsi melayani keduanya — `Stream`
adalah kelas induk dari `HardwareSerial` maupun `SoftwareSerial`.

| Perintah | Fungsi |
|---|---|
| `S` | Status lengkap |
| `N` | Nyalakan pompa manual, berakhir sendiri setelah `DURASI_MANUAL` |
| `F` | Paksa pompa mati, sistem masuk `MANUAL_OFF` |
| `A` | Kembali ke mode otomatis |
| `K<nilai>` | Ubah ambang kering, contoh `K750` |
| `B<nilai>` | Ubah ambang basah, contoh `B450` |
| `?` | Tampilkan daftar perintah |

Huruf kecil juga diterima. Spasi diabaikan, sehingga `K 750` tetap terbaca.

### Validasi

Perintah `K` dan `B` menolak masukan yang tidak masuk akal:

- Nilai di luar rentang 1 sampai 1023
- `batasKering` yang tidak lebih besar dari `batasBasah`
- `batasBasah` yang tidak lebih kecil dari `batasKering`

Perintah `N` juga ditolak selama `MODE_KALIBRASI` aktif.

### Akhir perintah

Perintah dianggap selesai bila menerima Enter, **atau** bila tidak ada karakter
susulan selama `JEDA_PERINTAH` (120 ms).

Toleransi ini penting karena banyak aplikasi terminal Bluetooth tidak mengirim
karakter baris baru. Tanpa itu, perintah dari aplikasi semacam itu akan terlihat
tidak direspons sama sekali.

---

## 8. Data Kalibrasi

Hasil pengukuran nyata pada perangkat proyek ini:

| Kondisi probe | Rentang nilai ADC |
|---|---|
| Udara terbuka / tanah tanpa kelembapan | 1010 – 1016 |
| Kondisi basah | 337 – 440 |

Nilai acuan pada fungsi `hitungPersen()` diturunkan dari data di atas:
`NILAI_KERING_TOTAL = 1015` dan `NILAI_BASAH_TOTAL = 340`.

### Prosedur kalibrasi ulang

1. Set `MODE_KALIBRASI = true`, lalu upload. Relay terkunci sehingga aman.
2. Buka Serial Monitor pada baud 9600, atau aplikasi Bluetooth di HP.
3. Catat nilai pada tiga kondisi: probe di udara, probe tertancap di tanah
   dengan kelembapan ideal, dan probe tercelup air.
4. Tentukan `batasKering` dan `batasBasah` dengan jarak minimal 200–300 agar
   hysteresis bekerja.
5. Sesuaikan `NILAI_KERING_TOTAL` dan `NILAI_BASAH_TOTAL`.
6. Kembalikan `MODE_KALIBRASI = false`.

Selama Bluetooth atau Serial Monitor aktif, ambang juga bisa dicoba-coba
langsung lewat perintah `K` dan `B` tanpa upload ulang. Nilainya tidak permanen
— untuk itu perlu disimpan ke EEPROM.

> Nilai ambang lama 650 dan 400 pernah menimbulkan masalah karena 400 jatuh
> tepat di tengah rentang basah hasil pengukuran, sehingga status bolak-balik
> antara `BASAH` dan `SEDANG`.

---

## 9. Format Keluaran

### Header saat board dinyalakan

```
============================================
 SISTEM PENYIRAMAN OTOMATIS - SIAP
============================================
Cara kerja      : ambang tunggal
Ambang kering   : >= 750
Pompa berhenti  : <  750
Pembatas durasi : tidak dipakai di mode otomatis
Batas manual HP : 60 detik, lalu kembali otomatis
Kirim ? untuk daftar perintah.
--------------------------------------------
```

### Baris status di Serial Monitor

Tercetak satu kali per detik:

```
Sensor: 1014  |  Kelembapan: 0%  |  Kondisi: KERING  |  Mode: OTOMATIS  |  Pompa: MENYALA
```

| Kolom | Arti |
|---|---|
| `Sensor` | Nilai ADC mentah, 0 – 1023 |
| `Kelembapan` | Hasil konversi ke persen, hanya alat bantu baca |
| `Kondisi` | `KERING` / `CUKUP` pada mode ambang tunggal |
| `Mode` | `OTOMATIS` / `MANUAL` / `DIMATIKAN` / `KALIBRASI` |
| `Pompa` | `MENYALA` / `MATI` / `MATI (istirahat)` / `DIKUNCI (kalibrasi)` |

Kehadiran kolom `Mode` adalah penanda cepat bahwa board menjalankan versi
dengan dukungan perintah. Versi lama tidak memilikinya.

### Ringkasan padat ke Bluetooth

Dikirim setiap `INTERVAL_KIRIM`, dirancang agar nyaman dibaca di layar HP:

```
[OTOMATIS] 1014 (0%) KERING | Pompa: MATI
```

### Pesan peristiwa

```
>>> TANAH KERING - POMPA MENYALA
<<< TIDAK KERING LAGI - BERHENTI (12 detik)
[OK] Mode MANUAL - pompa dinyalakan.
[ERR] Ambang kering harus di atas ambang basah.
[PROTEKSI] Batas manual tercapai.
[PROTEKSI] Pompa dimatikan, kembali ke OTOMATIS.
```

Keputusan penyiraman selalu memakai nilai ADC mentah. Kolom persentase murni
untuk kemudahan membaca dan tidak memengaruhi logika.

---

## 10. Kompilasi dan Upload

### Melalui Arduino IDE

1. Tools → Board → **Arduino Uno**
2. Tools → Port → pilih port yang sesuai
3. Tekan **Upload**
4. Tools → Serial Monitor, atur baud ke **9600**

Panel *Output* hanya menampilkan log kompilasi dan upload. Data sensor muncul di
*Serial Monitor*, panel yang berbeda. Kolom input perintah ada di bagian atas
Serial Monitor, bertuliskan `Message`.

> Jangan memilih target **Arduino UNO WiFi** di dropdown board. Entri itu
> merujuk pada Arduino UNO WiFi Rev1, board lama yang sudah tidak diproduksi,
> dan memakai jalur upload berbeda. Memilihnya tidak menambahkan WiFi ke Uno R3.

### Melalui arduino-cli

CLI yang disertakan Arduino IDE pada macOS:

```
/Applications/Arduino IDE.app/Contents/Resources/app/lib/backend/resources/arduino-cli
```

```bash
CLI="/Applications/Arduino IDE.app/Contents/Resources/app/lib/backend/resources/arduino-cli"

# daftar board terdeteksi
"$CLI" board list

# kompilasi
"$CLI" compile --fqbn arduino:avr:uno .

# upload
"$CLI" upload -p /dev/cu.usbserial-XXXX --fqbn arduino:avr:uno .
```

Memantau serial tanpa Arduino IDE:

```bash
stty -f /dev/cu.usbserial-XXXX 9600 cs8 -cstopb -parenb
screen /dev/cu.usbserial-XXXX 9600
```

Keluar dari `screen` dengan `Ctrl-A` lalu `K` lalu `y`. Sesi `screen` yang
ditinggalkan tanpa ditutup akan terus menahan port.

Port hanya dapat dipegang satu aplikasi. **Tutup Serial Monitor sebelum
melakukan upload atau pemantauan dari terminal**, atau gunakan tombol Upload di
IDE yang melepas port secara otomatis.

---

## 11. Struktur Kode

| Fungsi | Baris | Tanggung jawab |
|---|---|---|
| `tulis()` / `tulisln()` | 216–251 | Keluaran ganda ke Serial dan Bluetooth sekaligus |
| `setup()` | 261 | Inisialisasi pin, memastikan pompa mati, mencetak header |
| `loop()` | 317 | Penjadwalan baca sensor, layanan perintah, pengawasan durasi |
| `bacaPerintah()` | 359 | Pembacaan perintah dari `Stream` apa pun |
| `prosesPerintah()` | 396 | Penafsiran dan validasi perintah |
| `kirimRingkasanKeHP()` | 477 | Baris padat khusus Bluetooth |
| `kirimStatusLengkap()` | 491 | Jawaban atas perintah `S` |
| `tampilkanBantuan()` | 503 | Jawaban atas perintah `?` |
| `jalankanLogika()` | 518 | Mesin status dan keputusan menyiram |
| `periksaBatasDurasi()` | 580 | Pengaman durasi manual dan otomatis |
| `bacaKelembapan()` | 615 | Pembacaan ADC dengan rata-rata sampel |
| `nyalakanPompa()` | 635 | Mengaktifkan relay, menghormati mode kalibrasi |
| `matikanPompa()` | 646 | Mematikan relay |
| `tampilkanStatus()` | 656 | Baris status ke Serial Monitor |
| `tampilkanPengaturan()` | 669 | Menampilkan ambang yang sedang berlaku |
| `namaMode()` / `namaKondisi()` / `namaPompa()` | 678–694 | Penerjemah status ke teks |
| `hitungPersen()` | 706 | Konversi nilai ADC ke persentase |

Beberapa keputusan rancangan yang perlu diketahui:

Pada `setup()`, `matikanPompa()` dipanggil sebelum operasi lain agar pompa tidak
sempat menyemprot saat board baru dinyalakan.

`nyalakanPompa()` memeriksa `MODE_KALIBRASI` sebagai pengaman lapis kedua,
terpisah dari pemeriksaan di `jalankanLogika()`.

Seluruh teks dibungkus makro `F()` agar tersimpan di flash, bukan RAM. Tanpa
itu, RAM 2 KB Uno akan cepat habis.

Dua sumber perintah memakai penampung terpisah (`bufUSB` dan `bufBT`) supaya
tidak saling menimpa bila keduanya mengirim pada saat yang sama.

---

## 12. Memilih Modul Bluetooth

Pengkabelan dan kode identik untuk semua modul jembatan serial. Yang berbeda
hanya **perangkat mana yang bisa menyambung**.

| Modul | Jenis | Android | Windows | iPhone |
|---|---|---|---|---|
| HC-06 | Bluetooth 2.0 Classic (SPP) | ya | ya | **tidak** |
| HC-05 | Bluetooth 2.0 Classic (SPP) | ya | ya | **tidak** |
| HC-08 | Bluetooth 4.0 BLE | ya | ya | ya |
| HM-10 / AT-09 / JDY-08 | Bluetooth 4.0 BLE | ya | ya | ya |

### Sablon pada papan tidak dapat dipercaya

Banyak modul dijual dengan sablon **"HC-06"** padahal di dalamnya chip CC2541,
yaitu modul **BLE** sekelas HM-10. Penjual memakai nama lama karena lebih
dikenal. Akibatnya tabel di atas tidak bisa dipakai hanya dengan membaca tulisan
di papan.

Cara memastikan jenis modul yang sebenarnya, memakai aplikasi pemindai BLE
seperti LightBlue:

| Temuan | Kesimpulan |
|---|---|
| Modul tampil di pemindai BLE, dan punya service `FFE0` | Modul **BLE**. iPhone bisa |
| Modul tidak tampil sama sekali di pemindai BLE | Kemungkinan Bluetooth Classic sungguhan |

Perangkat Bluetooth Classic secara teknis tidak dapat muncul di aplikasi
pemindai BLE. Jadi bila modulmu terlihat di sana dengan service `FFE0`, modul itu
BLE — apa pun yang tertulis di papannya.

Pada proyek ini, modul bersablon "HC-06" ternyata memunculkan service `FFE0` di
LightBlue, sehingga terbukti merupakan modul BLE dan dapat dipakai dengan
iPhone.

### Mengapa Bluetooth Classic tidak bisa dengan iPhone

Berlaku untuk HC-06 dan HC-05 yang benar-benar Classic.

Keduanya memakai profil SPP pada Bluetooth Classic. Apple membatasi akses SPP
hanya untuk aksesori bersertifikat MFi, dan modul semacam itu tidak
bersertifikat. Pembatasan ini bersifat kebijakan, bukan teknis, sehingga tidak
ada aplikasi yang bisa menembusnya.

Perangkat BLE dikecualikan karena diakses lewat framework CoreBluetooth yang
tidak memerlukan MFi.

### Modul BLE tidak dapat diakses lewat port serial di macOS

Ini jebakan yang memakan waktu lama pada pengujian proyek ini, dan perlu dicatat
agar tidak terulang.

Port `/dev/cu.*` hanya berlaku untuk perangkat Bluetooth Classic dengan profil
SPP. Modul BLE tidak pernah memiliki port semacam itu.

Namun macOS dapat salah mengenali modul BLE sebagai perangkat Classic, lalu
membuat port palsu. Gejala yang teramati pada macOS 15.0:

- Modul terpasang dengan status `ClassicPaired`, RSSI kuat (−47 dBm)
- macOS menebak layanannya sebagai `Braille SerialPort`
- Port `/dev/cu.HC-06` terbentuk, dapat dibuka, baud dapat diset tanpa error
- Namun nol byte mengalir, dan log `bluetoothd` tidak mencatat satu pun upaya
  koneksi RFCOMM

Log sistem juga menolak Class of Device yang dilaporkan modul:

```
Not setting new class of 7936, type BT_DEVICE_TYPE_GENERIC ... because it is invalid
```

Penjelasannya: modul tersebut memang BLE dan tidak memiliki layanan SPP sama
sekali, sehingga tidak ada kanal RFCOMM yang mungkin dibangun. Port yang
terbentuk hanya kulit tanpa isi.

Pembeda diagnostik yang berguna: **nol byte** menandakan tidak ada kanal radio,
sedangkan **karakter acak** menandakan kanal ada tetapi baud rate tidak cocok.

Untuk mengakses modul BLE dari macOS, gunakan aplikasi BLE seperti LightBlue
versi macOS, atau Chrome dengan Web Bluetooth — bukan port serial.

### Characteristic pengirim dan penerima dapat berbeda

Varian modul CC2541 tidak seragam dalam membagi tugas characteristic. Sebagian
memakai satu characteristic untuk kirim sekaligus terima, sebagian memisahkannya,
bahkan ke service yang berbeda.

Pada proyek ini, `FFE1` ternyata hanya mendukung `read` dan `notify` — **tidak
dapat ditulisi**. Gejalanya khas: status mengalir normal, tetapi setiap upaya
mengirim perintah ditolak dengan

```
GATT operation not permitted
```

Karena itu aplikasi web tidak lagi berasumsi. Saat tersambung ia memeriksa
seluruh service kandidat (`FFE0`, `FFE5`, `FFF0`, dan Nordic UART), mencatat
kemampuan setiap characteristic, lalu memilih sendiri jalur kirim dan jalur
terima secara terpisah.

Perlu dicatat juga, kegagalan mengaktifkan notifikasi tidak boleh membatalkan
koneksi. Sebagian modul tidak mendukung `notify`, dan pada kasus itu pengiriman
perintah tetap harus dapat dilakukan.

### Hanya satu koneksi pada satu waktu

Modul BLE melayani satu koneksi saja, dan selama tersambung ia **berhenti
memancar**. Akibatnya perangkat lain tidak akan menemukannya sama sekali.

Ini penyebab yang mudah terlewat saat berpindah perangkat. Bila modul masih
digenggam laptop, HP tidak akan melihatnya meski seluruh izin sudah benar.

Melepaskannya: putuskan koneksi pada perangkat lama, hapus pasangan dari
pengaturan Bluetooth sistem bila ada, lalu **reset modul** dengan mencabut dan
menancapkan kembali kabel USB Arduino. Langkah terakhir diperlukan karena modul
yang sebelumnya tersambung tidak otomatis kembali memancar.

### Modul sering tampil tanpa nama

Perangkat BLE dapat memiliki dua jenis nama: satu yang disiarkan dalam paket
advertisement, dan satu lagi yang tersimpan di basis datanya. Banyak modul
serial murah hanya memiliki yang kedua.

Akibatnya browser menampilkannya sebagai "perangkat tidak dikenal", dan nama
sebenarnya baru terbaca setelah tersambung. Jadi menunggu tulisan "HC-06" muncul
di daftar pemindaian adalah harapan yang keliru.

Cara memastikan entri mana yang benar: buka daftar pemindaian saat Arduino mati
dan catat entri yang ada, lalu nyalakan Arduino dan buka ulang daftarnya. Entri
baru itulah modulnya.

### Aplikasi

| Platform | Modul Classic (HC-06) | Modul BLE |
|---|---|---|
| Android | Serial Bluetooth Terminal, Bluetooth Electronics, Dabble | sama, pilih tab BLE |
| iPhone | tidak tersedia | BLE Serial HM-10, Bluetooth Serial Connect, LightBlue |
| Windows | COM port virtual, PuTTY, Serial Monitor | sama |

Modul BLE berbasis CC2541 (HC-08, HM-10, AT-09) memakai service UUID `FFE0`
dengan characteristic `FFE1`. Aplikasi perlu mengaktifkan **Notify** pada
characteristic tersebut agar data dari Arduino tampil.

Pada iOS, perangkat BLE **tidak muncul** di Settings → Bluetooth dan tidak perlu
dipasangkan di sana. Koneksi dilakukan dari dalam aplikasi. Sebaliknya, modul
Classic seperti HC-06 justru dipasangkan lewat menu Bluetooth sistem.

---

## 13. Penelusuran Masalah

### Pompa dan relay

**Pompa menyala terus sejak board dinyalakan.** Polaritas relay terbalik. Ubah
`RELAY_ACTIVE_LOW` menjadi `false`. Pembeda cepat: bila LED D13 mati sementara
relay menyala, polaritasnya salah. Bila LED D13 menyala bersama relay, program
memang sengaja menyalakannya.

**Pompa menyala terus padahal sensor terbaca kering.** Perilaku ini benar.
Selama pembacaan masih di atas `batasKering`, sistem akan terus menyiram.
Periksa penancapan probe: nilai mendekati 1023 berarti probe tidak bersentuhan
dengan tanah lembap.

**Pompa tidak pernah berhenti.** Terjadi bila `PAKAI_PROTEKSI_DURASI = false`
dan sensor tidak pernah mencapai ambang basah. Risikonya pompa berputar kering,
tanaman kebanjiran, dan baterai terkuras. Aktifkan kembali proteksi durasi, atau
perbaiki penempatan probe.

**Relay klik-klik cepat.** Pembacaan bergetar di sekitar ambang. Set
`PAKAI_HYSTERESIS = true`, atau perlebar jarak antara `batasKering` dan
`batasBasah`.

**Board mati atau restart saat relay aktif.** *Brownout*. Ada beban yang
menyedot daya dari Arduino. Pastikan pompa memakai baterai terpisah melalui
terminal COM dan NO relay, bukan dari pin 5V atau VIN. Bila coil relay saja
sudah membuat board drop, tambahkan baterai 9V ke DC jack.

### Sensor

**Nilai sensor mentok di 1014–1023.** Probe belum tertancap, kabel A0 lepas,
atau dua kabel antara probe dan modul sensor longgar. Pembeda: nilai yang
benar-benar mengambang biasanya melompat tidak beraturan, sedangkan nilai yang
diam stabil menandakan sensor memang terhubung dan membaca kondisi paling
kering.

**Nilai sensor selalu 0.** Periksa kabel VCC sensor ke D7 dan GND.

### Serial dan upload

**Serial Monitor menampilkan karakter acak.** Baud rate tidak sesuai. Atur ke
9600 pada dropdown di pojok kanan bawah.

**`Resource busy` saat upload.** Serial Monitor sedang memegang port. Tutup
Serial Monitor, atau gunakan tombol Upload di Arduino IDE yang melepas port
secara otomatis.

**Nama port berganti-ganti.** Nomor pada `/dev/cu.usbserial-XXXX` diturunkan
dari lokasi perangkat di bus USB. Nomor yang berubah menandakan perangkat
terdaftar ulang berkali-kali, umumnya karena memakai USB hub tanpa daya atau
kabel yang sudah lemah. Sambungkan board langsung ke komputer dan pilih ulang
port di IDE.

**`tcsetattr() failed` atau `Invalid argument` saat upload.** Driver serial
dalam kondisi macet. Cirinya seluruh baud rate ditolak, bahkan yang sebelumnya
berfungsi. Urutan penanganan: cabut dan tancapkan ulang setelah menunggu sepuluh
detik, hindari USB hub, lalu restart komputer bila masih gagal. Jangan memasang
driver CH34x pihak ketiga.

**Baris serial hilang sebagian.** Buffer kernel meluap. Program mengirim sekitar
75 byte per detik, dan bila tidak ada aplikasi yang membaca, data lama terbuang.
Ini artefak perekaman, bukan kesalahan program.

### Perintah

**Perintah tidak direspons.** Periksa tiga hal berurutan.

Pertama, pastikan board menjalankan versi yang mendukung perintah. Penandanya
kolom `Mode:` pada baris status. Mengubah berkas di komputer tidak mengubah isi
board — hanya upload yang melakukannya.

Kedua, pastikan mengetik di kolom `Message` di bagian atas Serial Monitor. Area
besar di bawahnya hanya menampilkan keluaran.

Ketiga, tekan Enter atau tombol kirim setelah mengetik.

**Status mengalir tapi perintah tidak dibalas.** Jalur D3 ke `RXD` belum
tersambung, atau pembagi tegangannya belum terpasang. Ciri khasnya memang satu
arah saja yang berfungsi.

### Bluetooth

**Modul tidak terlihat saat scan.** Periksa LED modul. Berkedip berarti modul
hidup dan menunggu koneksi. Mati total berarti masalah daya, bukan aplikasi.

**Terpasang tapi tidak ada data.** Pada modul BLE, pastikan aplikasi memakai
characteristic `FFE1` dan Notify sudah diaktifkan. Pada modul Classic, periksa
apakah tautan RFCOMM benar-benar terbentuk — lihat bab 12.

**Senyap total di kedua arah.** `TXD` dan `RXD` tertukar. Keduanya harus
menyilang: `TXD` modul ke D2, `RXD` modul ke D3.

**Modul panas atau mati.** Pembagi tegangan di jalur D3 ke `RXD` belum
dipasang.

**HC-06 tidak muncul di Settings Bluetooth iPhone.** Tidak akan pernah muncul.
Lihat bab 12.

**Modul BLE tidak muncul di Settings Bluetooth iPhone.** Normal. Perangkat BLE
dihubungkan dari dalam aplikasi, bukan dari menu Settings.

**Modul tampil sebagai "perangkat tidak dikenal".** Normal. Modul tidak
menyiarkan namanya. Ketuk saja entrinya — lihat bab 12.

**Modul tidak muncul saat memindai dari perangkat baru.** Kemungkinan masih
digenggam perangkat lain. Modul BLE melayani satu koneksi dan berhenti memancar
selama tersambung. Lihat bab 12.

### Antarmuka web

**Daftar perangkat tidak muncul di Android.** Layanan lokasi mati, atau izin
Chrome belum diberikan.

Android memblokir pemindaian Bluetooth bila lokasi mati, karena perangkat BLE di
sekitar dapat dipakai menebak posisi pengguna. Ketentuan ini **tetap berlaku di
Android 12 ke atas** meski versi tersebut sudah memisahkan izin Bluetooth dari
izin lokasi.

Nyalakan Location dari panel pengaturan cepat, lalu di Settings → Apps → Chrome →
Permissions aktifkan `Nearby devices` dan `Location` dengan akurasi *Precise*.

Pada sebagian perangkat Samsung dilaporkan masih ada penyaringan perangkat BLE
meski seluruh izin sudah diberikan.

**Peringatan browser tidak mendukung.** Safari dan Firefox tidak mendukung Web
Bluetooth. Seluruh browser di iOS memakai mesin Safari, sehingga iPhone dan iPad
tidak dapat memakai antarmuka web — gunakan aplikasi BLE Serial HM-10.

**Peringatan harus HTTPS atau localhost.** Web Bluetooth menolak alamat
`file://`. Jalankan server lokal, atau pakai versi GitHub Pages.

**`GATT operation not permitted`.** Characteristic yang dipakai mengirim tidak
mengizinkan penulisan. Lihat bab 12.

---

## 14. Batasan dan Pengembangan Lanjutan

### Batasan rancangan saat ini

- Sensor resistif tetap mengalami korosi dalam jangka panjang meski sudah
  memakai teknik suplai terputus. Sensor kapasitif lebih tahan lama.
- Ambang batas yang diubah lewat perintah `K` dan `B` hilang saat board
  dinyalakan ulang, karena hanya tersimpan di RAM.
- Tidak ada pencatatan riwayat. Data hilang begitu board dimatikan.
- Tidak ada deteksi ketinggian air pada wadah.
- Pembacaan tunggal tanpa pembanding, sehingga sensor yang rusak tidak terdeteksi
  secara otomatis.
- Bluetooth hanya menjangkau sekitar 10 meter dan tidak menyentuh internet.
- RAM 2 KB membatasi penambahan fitur. Konfigurasi dengan Bluetooth sudah
  memakai 17% RAM.

### Arah pengembangan

| Pengembangan | Catatan |
|---|---|
| Sensor ketinggian air | Mencegah pompa berputar kering |
| Modul RTC | Penjadwalan dan pembatasan jam penyiraman |
| Layar LCD atau OLED | Tidak bergantung Serial Monitor maupun HP |
| Penyimpanan EEPROM | Ambang batas bertahan setelah board dinyalakan ulang |
| Kontrol lewat internet | Perlu penggantian perangkat keras, lihat di bawah |

### Bila ingin kontrol lewat internet

Arduino Uno R3 tidak memiliki WiFi maupun Bluetooth bawaan. Isinya hanya
ATmega328P sebagai prosesor dan ATmega16U2 untuk komunikasi USB. Konektivitas
nirkabel apa pun harus ditambahkan dari luar.

| Pilihan | Keunggulan | Kelemahan |
|---|---|---|
| Uno R3 + Ethernet Shield | Stabil, 5V, tanpa penyesuaian tegangan | Perlu kabel LAN, memakai D10–D13 |
| Uno R3 + ESP-01 | Murah, nirkabel | Jalur legacy, butuh regulator 3,3V terpisah, kerap terputus |
| Uno R4 WiFi | WiFi dan BLE bawaan, pinout dan 5V sama dengan R3, ADC bawaan tetap 0–1023 | Lebih mahal |
| ESP32 / NodeMCU | Murah, cepat, RAM besar | ADC 12-bit sehingga ambang harus dikalibrasi ulang, logika 3,3V |

Uno R4 WiFi menuntut perubahan kode paling sedikit karena resolusi `analogRead`
bawaannya tetap 10-bit, sehingga nilai `batasKering` dan `batasBasah` hasil
kalibrasi tetap berlaku. ESP32 memerlukan kalibrasi ulang penuh karena
rentangnya menjadi 0–4095.

Bila memakai Uno R4 WiFi, core `arduino:renesas_uno` perlu dipasang lebih dulu
melalui Boards Manager.
