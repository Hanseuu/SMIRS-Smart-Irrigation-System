# 🏗️ System Architecture - Decision Tree AI Watering System

## 📐 Architecture Overview

```
┌─────────────────────────────────────────────────────────────┐
│                   ARDUINO UNO R3 (ATmega328P)              │
│                                                             │
│  ┌────────────────────────────────────────────────────┐   │
│  │            Main Loop (Non-Blocking)                 │   │
│  │  ┌──────────────────────────────────────────────┐  │   │
│  │  │  Timing Control (millis-based)              │  │   │
│  │  │  - Sensor Read: 2s                          │  │   │
│  │  │  - BT Telemetry: 3s                         │  │   │
│  │  │  - Resap Period: 10min                      │  │   │
│  │  └──────────────────────────────────────────────┘  │   │
│  └────────────────────────────────────────────────────┘   │
│                                                             │
│  ┌─────────────┐  ┌──────────────┐  ┌─────────────────┐  │
│  │   Sensor    │  │  Decision    │  │  Actuator       │  │
│  │   Manager   │→ │  Tree AI     │→ │  Controller     │  │
│  │             │  │  (model.h)   │  │  (Relay/Pump)   │  │
│  └─────────────┘  └──────────────┘  └─────────────────┘  │
│         ↓               ↓                    ↓            │
│  ┌─────────────────────────────────────────────────┐     │
│  │         State Machine Controller                 │     │
│  │  SIAGA → MENYIRAM → RESAP → GANGGUAN           │     │
│  └─────────────────────────────────────────────────┘     │
│         ↓                                                  │
│  ┌─────────────────────────────────────────────────┐     │
│  │         Fault Detection System                   │     │
│  │  - 3-strike counter                             │     │
│  │  - Effectiveness check (△moisture >= 3%)        │     │
│  └─────────────────────────────────────────────────┘     │
│         ↓                                                  │
│  ┌─────────────────────────────────────────────────┐     │
│  │      Bluetooth Communication Handler             │     │
│  │  - Command processor (S/N/F/A/R/K/B/?)          │     │
│  │  - Telemetry output (periodic + on-demand)      │     │
│  └─────────────────────────────────────────────────┘     │
└─────────────────────────────────────────────────────────────┘
```

---

## 🧩 Component Architecture

### 1. **Input Layer** (Sensors)

```
┌─────────────────────────────────────────┐
│          SENSOR MANAGER                 │
├─────────────────────────────────────────┤
│                                         │
│  Analog Input:                          │
│  ┌──────────────────────┐              │
│  │  Soil Moisture (A0)  │              │
│  │  - VCC Control (D7)  │              │
│  │  - 10 samples avg    │              │
│  │  - Convert to %      │              │
│  └──────────────────────┘              │
│                                         │
│  I2C Bus (A4/A5):                      │
│  ┌────────────────┐                    │
│  │  AHT20 (0x38)  │ → Temp & RH       │
│  └────────────────┘                    │
│  ┌────────────────┐                    │
│  │  BMP280        │ → Pressure        │
│  │  (0x76/0x77)   │                   │
│  └────────────────┘                    │
│  ┌────────────────┐                    │
│  │  BH1750 (0x23) │ → Light (lux)     │
│  └────────────────┘                    │
│                                         │
│  Fault Tolerance:                      │
│  - I2C timeout: 3s                     │
│  - Default values if sensor fails      │
│  - Continue operation with warnings    │
└─────────────────────────────────────────┘
```

### 2. **Processing Layer** (AI & Logic)

```
┌────────────────────────────────────────────────┐
│          DECISION TREE AI ENGINE               │
├────────────────────────────────────────────────┤
│                                                │
│  Input Features (4):                           │
│  ┌──────────────────────────────┐             │
│  │  1. Soil Moisture (%)        │             │
│  │  2. Air Temperature (°C)     │             │
│  │  3. Relative Humidity (%)    │             │
│  │  4. Light Intensity (lux)    │             │
│  └──────────────────────────────┘             │
│                ↓                               │
│  ┌──────────────────────────────┐             │
│  │  prediksiSiram(soil, temp,   │             │
│  │                 rh, lux)      │             │
│  │  - Binary tree traversal     │             │
│  │  - Threshold-based decisions │             │
│  └──────────────────────────────┘             │
│                ↓                               │
│  Output Classification:                        │
│  ┌──────────────────────────────┐             │
│  │  Class 0 → 0s  (No watering) │             │
│  │  Class 1 → 5s  (Short)       │             │
│  │  Class 2 → 12s (Long)        │             │
│  └──────────────────────────────┘             │
└────────────────────────────────────────────────┘

┌────────────────────────────────────────────────┐
│          STATE MACHINE CONTROLLER              │
├────────────────────────────────────────────────┤
│                                                │
│  States:                                       │
│  ┌──────┐  AI says   ┌──────────┐            │
│  │SIAGA │  water     │MENYIRAM  │            │
│  │      │───────────→│          │            │
│  └──────┘            └──────────┘            │
│      ↑                     │                  │
│      │ OK/Reset       Duration ended          │
│      │                     ↓                  │
│  ┌──────────┐       ┌──────────┐            │
│  │GANGGUAN  │←──────│  RESAP   │            │
│  │(3 fails) │  Fail │(10 min)  │            │
│  └──────────┘       └──────────┘            │
│                                               │
│  Modes:                                       │
│  - OTOMATIS  (AI controlled)                 │
│  - MANUAL_ON (User override)                 │
│  - MANUAL_OFF (User stop)                    │
└────────────────────────────────────────────────┘
```

### 3. **Output Layer** (Actuators & Communication)

```
┌──────────────────────────────────────────────┐
│          ACTUATOR CONTROLLER                 │
├──────────────────────────────────────────────┤
│                                              │
│  Relay Control (D8):                        │
│  ┌────────────────────────────┐            │
│  │  digitalWrite(RELAY, state)│            │
│  │  - Active LOW/HIGH support │            │
│  │  - LED indicator (D13)     │            │
│  │  - Duration tracking       │            │
│  └────────────────────────────┘            │
│                ↓                            │
│  ┌────────────────────────────┐            │
│  │  DC Water Pump             │            │
│  │  - Separate power supply   │            │
│  │  - Flyback diode protected │            │
│  └────────────────────────────┘            │
└──────────────────────────────────────────────┘

┌──────────────────────────────────────────────┐
│          BLUETOOTH INTERFACE                 │
├──────────────────────────────────────────────┤
│                                              │
│  HC-08 Module (D2/D3):                      │
│  ┌────────────────────────────┐            │
│  │  SoftwareSerial @ 9600     │            │
│  │  - RX: D2 (from TXD)       │            │
│  │  - TX: D3 (to RXD via      │            │
│  │         voltage divider)    │            │
│  └────────────────────────────┘            │
│                                              │
│  Commands:                                   │
│  - S: Status request                        │
│  - N: Manual ON (30s)                       │
│  - F: Force OFF                             │
│  - A: Auto mode                             │
│  - R: Reset fault                           │
│  - K/B: Set thresholds (legacy)            │
│  - ?: Help                                  │
│                                              │
│  Output:                                     │
│  - Periodic telemetry (3s)                  │
│  - Command acknowledgment                   │
│  - Full status on demand                    │
└──────────────────────────────────────────────┘
```

---

## 🔄 Data Flow

### Normal Operation Flow

```
1. SENSOR READ CYCLE (every 2s)
   │
   ├─→ Read Soil Moisture (A0)
   │   └─→ Power on (D7) → Sample × 10 → Average → Power off
   │
   ├─→ Read I2C Sensors (A4/A5)
   │   ├─→ AHT20: Temperature & Humidity
   │   ├─→ BMP280: Pressure
   │   └─→ BH1750: Light intensity
   │
   ├─→ Convert to Standard Units
   │   ├─→ Soil: ADC → Percentage (0-100%)
   │   ├─→ Temp: Celsius
   │   ├─→ RH: Percentage
   │   └─→ Light: Lux
   │
   └─→ Feed to AI

2. AI DECISION MAKING
   │
   ├─→ Call prediksiSiram(soil, temp, rh, lux)
   │   └─→ Tree traversal → Classification (0/1/2)
   │
   └─→ Map to Duration
       ├─→ 0 → 0 seconds (skip watering)
       ├─→ 1 → 5 seconds
       └─→ 2 → 12 seconds

3. STATE EVALUATION
   │
   ├─→ Check Current State
   │   ├─→ SIAGA: Ready for new cycle
   │   ├─→ MENYIRAM: Watering in progress
   │   ├─→ RESAP: Absorption period (10 min)
   │   └─→ GANGGUAN: Fault mode (blocked)
   │
   ├─→ Check Mode
   │   ├─→ OTOMATIS: AI controlled
   │   ├─→ MANUAL_ON: User override
   │   └─→ MANUAL_OFF: User stopped
   │
   └─→ Execute Decision
       └─→ If (AI says water ≥ 2s AND state=SIAGA AND mode=AUTO)
           └─→ Activate pump

4. PUMP CONTROL
   │
   ├─→ Record Pre-Watering Moisture
   ├─→ Activate Relay (D8 LOW)
   ├─→ LED ON (D13)
   ├─→ State → MENYIRAM
   │
   └─→ Monitor Duration
       └─→ When elapsed → Deactivate
           ├─→ Relay OFF
           ├─→ LED OFF
           └─→ State → RESAP

5. ABSORPTION PERIOD (10 minutes)
   │
   ├─→ Wait for water absorption
   │
   └─→ After 10 minutes:
       ├─→ Measure New Moisture
       ├─→ Calculate △Moisture
       │
       └─→ Effectiveness Check
           ├─→ △Moisture ≥ 3% → SUCCESS
           │   └─→ Reset fail counter → State: SIAGA
           │
           └─→ △Moisture < 3% → FAIL
               ├─→ Increment fail counter
               │
               └─→ If counter ≥ 3:
                   └─→ State: GANGGUAN
                       └─→ Block watering
                       └─→ Alert user

6. TELEMETRY OUTPUT (every 3s)
   │
   └─→ Send via Bluetooth
       ├─→ Mode, Status
       ├─→ Sensor readings
       ├─→ AI recommendation
       └─→ Pump state
```

---

## ⚡ Fault Handling

### Sensor Failures

```
┌────────────────────────────────────┐
│  Soil Moisture Sensor Failure      │
├────────────────────────────────────┤
│  Detection: ADC < 50 or > 1000     │
│  Action: Skip watering cycle       │
│  Alert: "[WARN] CEK SENSOR TANAH"  │
└────────────────────────────────────┘

┌────────────────────────────────────┐
│  I2C Sensor Failures               │
├────────────────────────────────────┤
│  Detection: Wire timeout / NAK     │
│  Action: Use default values        │
│         - Temp: 28°C               │
│         - RH: 60%                  │
│         - Pressure: 1013 hPa       │
│         - Light: 10000 lux         │
│  Alert: "[WARN] sensor tidak       │
│          terdeteksi, pakai default"│
└────────────────────────────────────┘
```

### Watering Failures (Fault Detection)

```
┌──────────────────────────────────────────┐
│  Ineffective Watering Detection          │
├──────────────────────────────────────────┤
│  Trigger: △Moisture < 3% after 10 min   │
│                                          │
│  Strike 1: Warning + Continue            │
│  Strike 2: Warning + Continue            │
│  Strike 3: Enter GANGGUAN state          │
│                                          │
│  Possible Causes:                        │
│  - Water tank empty                      │
│  - Pump malfunction                      │
│  - Hose clogged/disconnected             │
│  - Soil sensor malfunction               │
│                                          │
│  Recovery:                               │
│  1. User fixes issue                     │
│  2. Send command 'R' (reset)             │
│  3. System returns to SIAGA              │
└──────────────────────────────────────────┘
```

---

## 🎛️ Configuration Parameters

### Hardware Configuration

```cpp
// Pin Assignments
PIN_SENSOR      = A0  // Soil moisture analog input
PIN_SENSOR_VCC  = D7  // Soil sensor power control
PIN_RELAY       = D8  // Relay control signal
PIN_LED         = D13 // Status indicator LED
PIN_BT_RX       = D2  // Bluetooth RX (from HC-08 TXD)
PIN_BT_TX       = D3  // Bluetooth TX (to HC-08 RXD)
I2C_SDA         = A4  // I2C data line
I2C_SCL         = A5  // I2C clock line
```

### Timing Configuration

```cpp
INTERVAL_BACA  = 2000ms    // Sensor read interval
INTERVAL_KIRIM = 3000ms    // Telemetry interval
JEDA_RESAP     = 600000ms  // Absorption period (10 min)
DURASI_MANUAL  = 30000ms   // Manual mode timeout
WAKTU_STABIL   = 50ms      // Sensor stabilization time
JUMLAH_SAMPEL  = 10        // ADC samples for averaging
```

### AI Configuration

```cpp
ADC_KERING = 750  // ADC value for dry soil
ADC_BASAH  = 350  // ADC value for wet soil

// Duration mapping
Class 0 → 0 seconds   // No watering needed
Class 1 → 5 seconds   // Short watering
Class 2 → 12 seconds  // Long watering
```

### Fault Detection Configuration

```cpp
MAX_GAGAL_SIRAM = 3       // Maximum failures before GANGGUAN
MIN_KENAIKAN_KELEMBAPAN = 3.0  // Minimum moisture increase (%)
```

---

## 💾 Memory Usage

### Estimated RAM Usage

```
Global Variables:        ~400 bytes
  - Sensor values:        32 bytes
  - Timing variables:     40 bytes
  - State variables:      20 bytes
  - Buffers (Serial/BT):  32 bytes
  - Objects (sensors):    280 bytes

Stack (worst case):      ~300 bytes
Library buffers:         ~400 bytes

Total:                   ~1100 bytes
Available (Uno):         2048 bytes
Margin:                  ~950 bytes (46%)
```

### Flash Usage

```
Main code:               ~15 KB
Libraries:               ~25 KB
  - Wire:                3 KB
  - SoftwareSerial:      2 KB
  - Adafruit_AHTX0:      8 KB
  - Adafruit_BMP280:     8 KB
  - BH1750:              4 KB

Total:                   ~40 KB
Available (Uno):         32 KB
Solution: Optimize or use Mega
```

---

## 🔐 Safety Features

### 1. **Power Management**
- Soil sensor powered only during reading (anti-corrosion)
- Pump isolated power supply (prevent Arduino brownout)

### 2. **Timing Safety**
- Manual mode timeout (30s max)
- Non-blocking timing (no delay(), use millis())
- Watchdog-free design (stability)

### 3. **State Machine Guards**
- Mode checks before state transitions
- Calibration mode lockout
- Fault state blocks watering

### 4. **Hardware Protection**
- Voltage divider on Bluetooth RX (3.3V protection)
- Relay active-low/high configuration support
- Flyback diode recommendation for pump

---

## 📡 Communication Protocol

### Bluetooth Command Format

```
Single character commands (case-insensitive)
Terminator: '\n' or '\r' or timeout (120ms)

Request-Response:
  User → S
  System → [Full status output]

One-way Commands:
  User → N
  System → [OK] Mode MANUAL

Error Handling:
  User → X (unknown)
  System → [ERR] Tidak dikenal, kirim ?
```

### Telemetry Format (Periodic)

```
Compact format for smartphone display:
[MODE] Tanah:XX% Suhu:XX.XC RH:XX% Lux:XXXXX AI:X.Xs | STATUS

Example:
[AI-AUTO] Tanah:25.5% Suhu:28.5C RH:65% Lux:15234 AI:12.0s | SIAGA MATI
```

---

## 🧪 Testing Strategy

### Unit Testing (Manual)

```
1. Sensor Reading
   - Test each sensor individually
   - Verify fallback to defaults
   - Check I2C timeout handling

2. AI Decision Making
   - Test with known input patterns
   - Verify duration mapping
   - Check boundary conditions

3. State Transitions
   - Test all state transitions
   - Verify mode overrides
   - Check fault detection triggers

4. Command Processing
   - Test all BT commands
   - Verify timeout handling
   - Check buffer overflow protection
```

### Integration Testing

```
1. Full Cycle Test
   SIAGA → MENYIRAM → RESAP → SIAGA

2. Fault Detection Test
   Simulate 3 failed waterings → GANGGUAN

3. Mode Switch Test
   AUTO → MANUAL → AUTO

4. Recovery Test
   GANGGUAN → Reset (R) → SIAGA
```

---

## 🚀 Performance Characteristics

```
Response Time:
  - Command processing: < 50ms
  - Sensor read cycle: ~500ms
  - AI inference: < 10ms
  - State transition: < 5ms

Accuracy:
  - Soil moisture: ±2% (after calibration)
  - Temperature: ±0.5°C (AHT20)
  - Humidity: ±2% RH (AHT20)
  - Light: ±10% (BH1750)

Reliability:
  - MTBF (est.): > 1000 hours
  - Fault tolerance: Degraded mode operation
  - Recovery time: < 1 minute (manual reset)
```

---

**Architecture Version:** 2.0 (AI Mode)  
**Last Updated:** December 2026  
**Compatible Hardware:** Arduino Uno R3, Nano
