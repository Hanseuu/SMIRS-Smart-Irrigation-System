/*
 * I2C Scanner sederhana untuk Arduino Uno
 * Memindai alamat 0x01 sampai 0x7F dan melaporkan perangkat yang ditemukan.
 * 
 * Wiring:
 *   SDA -> A4
 *   SCL -> A5
 * 
 * BH1750 biasanya muncul di alamat 0x23 (ADDR ke GND atau mengambang)
 * atau 0x5C (ADDR ke VCC).
 */

#include <Wire.h>

void setup() {
  Serial.begin(9600);
  while (!Serial);  // tunggu Serial Monitor terbuka
  
  Serial.println("\n=== I2C Scanner ===");
  Serial.println("Memindai bus I2C...\n");
  
  Wire.begin();
  
  byte count = 0;
  
  for (byte addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    byte error = Wire.endTransmission();
    
    if (error == 0) {
      Serial.print("Perangkat ditemukan di alamat 0x");
      if (addr < 16) Serial.print("0");
      Serial.print(addr, HEX);
      Serial.println();
      count++;
    }
    else if (error == 4) {
      Serial.print("Error di alamat 0x");
      if (addr < 16) Serial.print("0");
      Serial.println(addr, HEX);
    }
  }
  
  Serial.println("\n--- Selesai ---");
  if (count == 0) {
    Serial.println("Tidak ada perangkat I2C ditemukan.");
    Serial.println("\nPenyebab umum:");
    Serial.println("- Kabel SDA atau SCL tidak terhubung");
    Serial.println("- Sensor tidak mendapat daya (cek VCC dan GND)");
    Serial.println("- Pull-up resistor tidak ada (kebanyakan modul sudah punya)");
  } else {
    Serial.print("Ditemukan ");
    Serial.print(count);
    Serial.println(" perangkat.");
    Serial.println("\nBH1750 biasanya di 0x23 atau 0x5C.");
  }
}

void loop() {
  // kosong, scan hanya sekali di setup
}
