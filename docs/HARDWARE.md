# Hardware Documentation

## System Architecture

```
┌─────────────────┐      Digital Signals      ┌─────────────────┐
│                 │  ───────────────────────▶ │                 │
│  Arduino Nano   │     D7 → GPIO12 (Knock)   │   ESP32-CAM     │
│                 │     D8 → GPIO13 (Open)    │                 │
│  - BMI160 IMU   │     D9 → GPIO14 (Close)   │  - OV2640 Cam   │
│  - LM358 + Piezo│     D10→ GPIO15 (Error)   │  - WiFi/API     │
│                 │                           │                 │
└─────────────────┘                           └─────────────────┘
```

## Arduino Nano - Sensor Processing

### Knock Detection

The knock detection uses a piezo element connected through an LM358 weak signal amplifier:

1. **Piezo element** - Generates voltage when vibration occurs
2. **LM358 amplifier** - Amplifies the weak piezo signal
3. **Arduino A0** - Reads the amplified analog signal
4. **Moving average filter** - Smooths out noise (7-sample window)
5. **Dynamic threshold** - Baseline voltage × 1.5 factor
6. **Pattern detection** - Looks for "SS" pattern (two knocks within 3 seconds)

### Door Movement Detection

The BMI160 6-axis IMU detects door opening/closing using gyroscope Y-axis:

| Movement | Gyro Y Value | Confidence Threshold |
|----------|--------------|---------------------|
| Opening | > 1.5 rad/s | 25 consecutive readings |
| Closing | < -1.5 rad/s | 25 consecutive readings |

The confidence counter prevents false triggers from brief movements.

### Error Handling

- **IMU communication failure** - If BMI160 stops responding, error pin goes HIGH
- **Watchdog reset** - If error persists for 5 seconds, Arduino resets itself
- **Auto-calibration** - Knock sensor baseline recalibrates every 60 seconds

## ESP32-CAM - Networking & Camera

### Camera Configuration

| Parameter | Value | Description |
|-----------|-------|-------------|
| Resolution | XGA (1024×768) | Balance of quality and performance |
| Max FPS | 8 | Active streaming framerate |
| Idle FPS | 1 | Power saving when not viewing |
| JPEG Quality | 10 | Higher quality (1-63, lower = better) |
| AGC Gain | 32× | Maximum gain for low-light |
| Brightness | +2 | Increased for dark hallways |

### Stream Access

- **MJPEG Stream**: `http://<device-ip>:8080/`
- **Snapshot**: `http://<device-ip>:8081/`

## Power Requirements

| Component | Current Draw |
|-----------|-------------|
| ESP32-CAM (streaming) | ~310mA |
| ESP32-CAM (idle) | ~80mA |
| Arduino Nano | ~50mA |
| BMI160 | ~1mA |
| LM358 + Piezo | ~5mA |
| **Total (active)** | **~370mA** |

**Recommended: 5V 1A power supply**

### Power Stability Tips

ESP32-CAM is sensitive to voltage drops:

1. Use quality power supply (not phone chargers)
2. Add 100µF capacitor across VCC-GND near ESP32-CAM
3. Use short, thick power cables
4. Separate power for Arduino and ESP32 if issues persist

## Tuning Parameters

### Arduino (src/main.cpp)

```cpp
// Knock sensitivity
const float knockThresholdFactor = 1.5;  // Lower = more sensitive

// Door movement thresholds
const float doorOpenThreshold = 1.5;     // rad/s - lower = more sensitive
const float doorCloseThreshold = -1.5;   // rad/s
const int confidenceThreshold = 25;      // readings needed to confirm

// Timing
const int debounceInterval = 150;        // ms between knocks
const int patternTimeout = 3000;         // ms to complete knock pattern
const unsigned long knockDisableTime = 3000;  // ms to ignore knocks after door move
```

### ESPHome (esphome/dverobuch3000.yaml)

```yaml
# Camera low-light optimization
esp32_camera:
  agc_gain_ceiling: 128x  # Maximum for very dark conditions
  brightness: 2           # -2 to +2
  
# Higher quality, slower
esp32_camera:
  resolution: UXGA  # 1600x1200
  max_framerate: 5 fps
  jpeg_quality: 5
```

## Troubleshooting

### Knock sensor not detecting

1. Check piezo polarity (red = positive)
2. Verify LM358 power (VCC to 5V)
3. Adjust `knockThresholdFactor` (lower = more sensitive)
4. Check serial output for voltage readings

### Door state not changing

1. Verify BMI160 I2C address (0x69)
2. Check I2C wiring (A4 = SDA, A5 = SCL)
3. Watch serial output for gyro values
4. Adjust `doorOpenThreshold` / `doorCloseThreshold`

### Camera not initializing

1. Reseat camera ribbon cable
2. Check GPIO0 is not pulled low during boot
3. Verify 5V power is stable
4. Try reducing clock frequency from 20MHz to 10MHz

### WiFi connection issues

1. ESP32 only supports 2.4GHz WiFi
2. Check signal strength via `sensor.dverobuch3000_wifi_signal`
3. Verify SSID/password in secrets.yaml
4. Consider external antenna if available on your ESP32-CAM
