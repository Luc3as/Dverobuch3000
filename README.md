# Dverobuch3000

Smart door peephole camera with knock detection, door state monitoring, and Home Assistant integration.

Inteligentná kukátková kamera s detekciou klopania, monitorovaním stavu dverí a integráciou do Home Assistant.

![3D Render](images/render-front.png)

[🇬🇧 English](#english) | [🇸🇰 Slovensky](#slovensky)

---

## English

### The Idea

Traditional door peepholes are outdated - you have to physically walk to the door and look through a tiny lens to see who's there. **Dverobuch3000** transforms your door into a smart entrance by replacing the standard peephole with a WiFi-connected camera system.

When someone knocks, the system:

1. **Detects the knock** using a piezo sensor and confirms it's a real knock pattern (not just vibration)
2. **Checks if the door moved** - if the door opens right after the "knock", it was probably just you leaving, so no notification is sent
3. **Optionally uses AI** (Google Gemini) to analyze the camera image and verify a person is actually standing there
4. **Sends you a notification** with a live camera snapshot
5. **Asks via voice assistant** if you want to unlock the door (if you have a smart lock)

The device also continuously monitors whether the door is open or closed using a gyroscope, so you always know your door status from anywhere in the world.

### Features

- **Live Video Streaming** - Real-time camera feed via MJPEG stream or snapshots
- **Knock Detection** - BMI160 IMU + LM358 amplifier detects knocking patterns
- **Door State Monitoring** - Gyroscope-based door open/close detection
- **Home Assistant Integration** - Native ESPHome API integration
- **AI-Powered Visitor Detection** - Use Google AI to verify if someone is actually at the door
- **Voice Assistant Integration** - Ask to unlock door via voice command
- **OTA Updates** - Update ESP32 firmware wirelessly

### How It Works

The system uses two microcontrollers working together:

1. **Arduino Nano** - Handles sensor processing:

   - BMI160 6-axis IMU for door movement detection (gyroscope Y-axis)
   - LM358-amplified piezo sensor for knock detection
   - Outputs digital signals to ESP32-CAM

2. **ESP32-CAM** - Handles networking and camera:
   - OV2640 camera for video streaming
   - WiFi connectivity and Home Assistant API
   - Receives door state signals from Arduino Nano

### Bill of Materials

| Qty | Component       | Description                            |
| --- | --------------- | -------------------------------------- |
| 1   | ESP32-CAM       | AI-Thinker module with OV2640 camera   |
| 1   | Arduino Nano    | ATmega328P                             |
| 1   | BMI160          | 6-axis IMU (accelerometer + gyroscope) |
| 1   | LM358           | Weak signal amplifier module           |
| 1   | Piezo element   | For knock detection                    |
| 1   | LED + Resistor  | Status indicator (220Ω)                |
| -   | Wires           | Dupont jumper wires                    |
| 1   | 5V Power Supply | 1A minimum recommended                 |

### Wiring

![Wiring Schematic](PCB/schematic.png)

#### Arduino Nano Pinout

| Pin      | Function                            |
| -------- | ----------------------------------- |
| A0       | Knock sensor (from LM358 amplifier) |
| D7       | Knock output → ESP32 GPIO12         |
| D8       | Door open output → ESP32 GPIO13     |
| D9       | Door close output → ESP32 GPIO14    |
| D10      | Error indicator → ESP32 GPIO15      |
| A4 (SDA) | BMI160 I2C                          |
| A5 (SCL) | BMI160 I2C                          |

#### ESP32-CAM Pinout

| Pin    | Function                          |
| ------ | --------------------------------- |
| GPIO12 | Knock sensor input (from Nano D7) |
| GPIO13 | Door open input (from Nano D8)    |
| GPIO14 | Door close input (from Nano D9)   |
| GPIO15 | Error input (from Nano D10)       |
| GPIO26 | Camera I2C SDA                    |
| GPIO27 | Camera I2C SCL                    |

### Installation

#### 1. Flash Arduino Nano

```bash
# Clone repository
git clone https://github.com/Luc3as/Dverobuch3000.git
cd Dverobuch3000

# Install PlatformIO (if not installed)
pip install platformio

# Build and upload
pio run -t upload
```

#### 2. Configure ESPHome

```bash
# Copy secrets template
cp esphome/secrets.yaml.example esphome/secrets.yaml

# Edit with your values
nano esphome/secrets.yaml

# Flash ESP32-CAM
esphome run esphome/dverobuch3000.yaml
```

#### 3. Add to Home Assistant

1. Go to **Settings → Devices & Services**
2. Click **Add Integration → ESPHome**
3. Enter device IP address
4. Enter encryption key from your `secrets.yaml`

### Home Assistant Entities

| Entity                             | Type          | Description            |
| ---------------------------------- | ------------- | ---------------------- |
| `camera.dverobuch3000`             | Camera        | Live video feed        |
| `binary_sensor.knock_sensor`       | Binary Sensor | Knock detection        |
| `binary_sensor.door_state`         | Binary Sensor | Door open/closed       |
| `binary_sensor.error_sensor`       | Binary Sensor | System error indicator |
| `sensor.dverobuch3000_wifi_signal` | Sensor        | WiFi RSSI (dBm)        |
| `sensor.dverobuch3000_uptime`      | Sensor        | Device uptime          |
| `button.dverobuch3000_restart`     | Button        | Restart device         |

### Example Automation

See [docs/HOME_ASSISTANT.md](docs/HOME_ASSISTANT.md) for complete automation examples including AI-powered visitor verification.

### Physical Installation

![Installed](images/installed.jpg)

The device replaces a standard door peephole viewer. The camera lens protrudes through the door to the exterior, while electronics remain on the interior side.

### Assembly Photos

![Assembly Interior](images/assembly-interior.jpg)
_Electronics mounted inside the 3D printed enclosure: Arduino Nano, ESP32-CAM, BMI160 IMU (purple), and LM358 amplifier (green)_

![Assembly Wiring](images/assembly-wiring.jpg)
_Wiring detail showing connections between components_

![Piezo Element](images/assembly-piezo.jpg)
_Large piezo element covered with kapton tape for knock detection_

---

## Slovensky

### Myšlienka

Tradičné kukátka vo dverách sú zastarané - musíte fyzicky prísť ku dverám a pozerať cez maličký objektív. **Dverobuch3000** premení vaše dvere na inteligentný vchod tým, že nahradí štandardné kukátko WiFi kamerovým systémom.

Keď niekto zaklope, systém:

1. **Detekuje klopanie** pomocou piezo senzora a overí, že ide o skutočné klopanie (nie len vibrácie)
2. **Skontroluje pohyb dverí** - ak sa dvere otvoria hneď po "zaklopaní", pravdepodobne ste to len vy odchádzajúci, takže notifikácia sa nepošle
3. **Voliteľne použije AI** (Google Gemini) na analýzu obrazu z kamery a overenie, že tam skutočne niekto stojí
4. **Pošle vám notifikáciu** so snímkou z kamery
5. **Spýta sa cez hlasového asistenta**, či chcete odomknúť dvere (ak máte smart zámok)

Zariadenie tiež nepretržite monitoruje, či sú dvere otvorené alebo zatvorené pomocou gyroskopu, takže vždy viete stav vašich dverí odkiaľkoľvek na svete.

### Funkcie

- **Live video stream** - Obraz z kamery v reálnom čase cez MJPEG
- **Detekcia klopania** - BMI160 IMU + LM358 zosilňovač detekuje vzory klopania
- **Monitoring stavu dverí** - Detekcia otvárania/zatvárania dverí pomocou gyroskopu
- **Integrácia s Home Assistant** - Natívna ESPHome API integrácia
- **AI overenie návštevy** - Použitie Google AI na overenie či niekto skutočne stojí pri dverách
- **Hlasový asistent** - Možnosť odomknúť dvere hlasovým príkazom
- **OTA aktualizácie** - Bezdrôtová aktualizácia firmvéru ESP32

### Ako to funguje

Systém používa dva mikrokontroléry:

1. **Arduino Nano** - Spracovanie senzorov:

   - BMI160 6-osový IMU pre detekciu pohybu dverí (os Y gyroskopu)
   - LM358-zosilnený piezo senzor pre detekciu klopania
   - Výstup digitálnych signálov do ESP32-CAM

2. **ESP32-CAM** - Sieť a kamera:
   - OV2640 kamera pre video streaming
   - WiFi pripojenie a Home Assistant API
   - Príjem signálov o stave dverí z Arduino Nano

### Zoznam súčiastok

| Ks  | Súčiastka      | Popis                                  |
| --- | -------------- | -------------------------------------- |
| 1   | ESP32-CAM      | AI-Thinker modul s OV2640 kamerou      |
| 1   | Arduino Nano   | ATmega328P                             |
| 1   | BMI160         | 6-osový IMU (akcelerometer + gyroskop) |
| 1   | LM358          | Modul zosilňovača slabého signálu      |
| 1   | Piezo element  | Pre detekciu klopania                  |
| 1   | LED + Rezistor | Indikátor stavu (220Ω)                 |
| -   | Káble          | Dupont prepojovacie káble              |
| 1   | 5V Zdroj       | Minimálne 1A odporúčané                |

### Inštalácia

#### 1. Naprogramovanie Arduino Nano

```bash
# Klonovanie repozitára
git clone https://github.com/Luc3as/Dverobuch3000.git
cd Dverobuch3000

# Inštalácia PlatformIO (ak nie je nainštalované)
pip install platformio

# Kompilácia a nahratie
pio run -t upload
```

#### 2. Konfigurácia ESPHome

```bash
# Skopírovanie šablóny secrets
cp esphome/secrets.yaml.example esphome/secrets.yaml

# Úprava hodnôt
nano esphome/secrets.yaml

# Nahratie do ESP32-CAM
esphome run esphome/dverobuch3000.yaml
```

#### 3. Pridanie do Home Assistant

1. Prejdite na **Nastavenia → Zariadenia a služby**
2. Kliknite **Pridať integráciu → ESPHome**
3. Zadajte IP adresu zariadenia
4. Zadajte šifrovací kľúč z `secrets.yaml`

### Fyzická inštalácia

![Nainštalované](images/installed.jpg)

Zariadenie nahrádza štandardné kukátko vo dverách. Objektív kamery vyčnieva cez dvere von, elektronika zostáva na vnútornej strane.

### Fotky montáže

![Montáž interiér](images/assembly-interior.jpg)
_Elektronika namontovaná v 3D tlačenom kryte: Arduino Nano, ESP32-CAM, BMI160 IMU (fialový), a LM358 zosilňovač (zelený)_

![Detail zapojenia](images/assembly-wiring.jpg)
_Detail zapojenia ukazujúci prepojenia medzi komponentmi_

![Piezo element](images/assembly-piezo.jpg)
_Veľký piezo element prekrytý kapton páskou pre detekciu klopania_

---

## 3D Printed Parts / 3D tlačené diely

STL files for the enclosure are in the `3d-models/` directory.

STL súbory pre kryt sú v priečinku `3d-models/`.

![Render Back](images/render-back.png)
![Render Interior](images/render-interior.png)

---

## License / Licencia

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

Tento projekt je licencovaný pod MIT licenciou - pozri súbor [LICENSE](LICENSE).

---

### If You liked my work, You can buy me a coffee :)

<a class="" target="_blank" href="https://www.buymeacoffee.com/luc3as"><img src="https://lukasporubcan.sk/images/buymeacoffee.png" alt="Buy Me A Coffee" style="max-width: 217px !important;"></a>

### Or send some crypto

<a class="" target="_blank" href="https://lukasporubcan.sk/donate"><img src="https://lukasporubcan.sk/images/donatebitcoin.png" alt="Donate Bitcoin" style="max-width: 217px !important;"></a>
