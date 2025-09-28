# HydroBuddy Installation Guide

## Quick Start Checklist

- [ ] Hardware components acquired
- [ ] Arduino IDE installed with ESP32 support
- [ ] Required libraries installed
- [ ] Hardware assembled and wired
- [ ] Code uploaded and configured
- [ ] Sensors calibrated
- [ ] Initial system test completed

## Detailed Installation Steps

### Step 1: Arduino IDE Setup

#### 1.1 Install Arduino IDE
Download from [arduino.cc](https://www.arduino.cc/en/software)

#### 1.2 Add ESP32 Board Support
1. Open Arduino IDE
2. Go to **File > Preferences**
3. Add this URL to "Additional Board Manager URLs":
   ```
   https://dl.espressif.com/dl/package_esp32_index.json
   ```
4. Go to **Tools > Board > Boards Manager**
5. Search for "ESP32" and install "ESP32 by Espressif Systems"

#### 1.3 Install Required Libraries
Go to **Sketch > Include Library > Manage Libraries** and install:

```
DHT sensor library by Adafruit
OneWire by Paul Stoffregen
DallasTemperature by Miles Burton
ArduinoJson by Benoit Blanchon
BH1750 by Christopher Laws
```

### Step 2: Hardware Assembly

#### 2.1 Power Distribution
```
12V Power Supply
├── Buck Converter (5V) → Relays, Pumps
├── Buck Converter (3.3V) → ESP32, Sensors
└── Direct 12V → Fans, LED Drivers
```

#### 2.2 Sensor Connections

**Environmental Sensors:**
```cpp
// DHT22 - Air Temperature & Humidity
DHT22_VCC → ESP32 3.3V
DHT22_GND → ESP32 GND
DHT22_DATA → ESP32 Pin 4

// BH1750 - Light Sensor
BH1750_VCC → ESP32 3.3V
BH1750_GND → ESP32 GND
BH1750_SDA → ESP32 Pin 21
BH1750_SCL → ESP32 Pin 22
```

**Water Quality Sensors:**
```cpp
// pH Sensor
pH_VCC → ESP32 5V
pH_GND → ESP32 GND
pH_ANALOG → ESP32 Pin 36

// TDS Sensor
TDS_VCC → ESP32 5V
TDS_GND → ESP32 GND
TDS_ANALOG → ESP32 Pin 39

// Water Temperature DS18B20
DS18B20_VCC → ESP32 3.3V
DS18B20_GND → ESP32 GND
DS18B20_DATA → ESP32 Pin 2 (with 4.7kΩ pullup)

// Water Level Sensor
LEVEL_VCC → ESP32 3.3V
LEVEL_GND → ESP32 GND
LEVEL_ANALOG → ESP32 Pin 34
```

#### 2.3 Relay Module Connection
```cpp
// 8-Channel Relay Module
RELAY_VCC → 5V
RELAY_GND → GND
RELAY_IN1 → ESP32 Pin 16  // Nutrient Pump
RELAY_IN2 → ESP32 Pin 17  // Main Circulation
RELAY_IN3 → ESP32 Pin 18  // Humidifier
RELAY_IN4 → ESP32 Pin 19  // Dehumidifier
RELAY_IN5 → ESP32 Pin 23  // pH Up Dosing
RELAY_IN6 → ESP32 Pin 5   // pH Down Dosing
RELAY_IN7 → ESP32 Pin 14  // Water Refill
RELAY_IN8 → ESP32 Pin 12  // Spare
```

#### 2.4 PWM Outputs
```cpp
// PWM Controlled Devices
ESP32 Pin 25 → Water Pump Speed Controller
ESP32 Pin 26 → Fan Speed Controller
ESP32 Pin 27 → LED Dimmer Controller
```

### Step 3: Software Configuration

#### 3.1 Download Project Files
Clone or download all project files:
- `hydroponics_controller.ino`
- `data_logger.h`
- `wifi_manager.h`
- `growth_optimizer.h`
- `web_dashboard.html`

#### 3.2 Configure WiFi Credentials
Edit `hydroponics_controller.ino`:
```cpp
const char* ssid = "YOUR_WIFI_NETWORK";
const char* password = "YOUR_WIFI_PASSWORD";
```

#### 3.3 Configure Cloud Services (Optional)
Edit `data_logger.h`:
```cpp
// ThingSpeak Configuration
String thingSpeakAPI = "YOUR_THINGSPEAK_WRITE_KEY";

// Firebase Configuration
String firebaseURL = "https://your-project.firebaseio.com";
String firebaseAuth = "YOUR_FIREBASE_AUTH_TOKEN";
```

#### 3.4 Upload Code
1. Connect ESP32 via USB
2. Select **Board: ESP32 Dev Module**
3. Select correct **Port**
4. Upload the sketch

### Step 4: Initial System Test

#### 4.1 Power-On Sequence
1. Connect 12V power supply
2. Verify ESP32 boots (LED indicators)
3. Check WiFi connection in Serial Monitor
4. Access web interface at displayed IP address

#### 4.2 Sensor Verification
Open web dashboard and verify:
- [ ] Air temperature reading (room temperature)
- [ ] Humidity reading (approximate room humidity)
- [ ] Water temperature (if sensor in water)
- [ ] pH reading (should be ~7 for tap water)
- [ ] TDS reading (varies by water source)
- [ ] Light intensity (varies by ambient light)
- [ ] Water level (0-100% based on sensor position)

#### 4.3 Actuator Testing
Test each output via web dashboard:
- [ ] LED lights turn on/off and dim
- [ ] Fans start and vary speed
- [ ] Water pump operates
- [ ] Relays click when activated
- [ ] Dosing pumps operate briefly

### Step 5: Sensor Calibration

#### 5.1 pH Sensor Calibration

**Required:**
- pH 4.0 buffer solution
- pH 7.0 buffer solution
- pH 10.0 buffer solution

**Process:**
1. Access calibration mode in web interface
2. Rinse sensor with distilled water
3. Place in pH 7.0 buffer, wait for stable reading
4. Calibrate midpoint
5. Rinse and place in pH 4.0 buffer
6. Calibrate low point
7. Rinse and place in pH 10.0 buffer
8. Calibrate high point
9. Save calibration values

#### 5.2 TDS Sensor Calibration

**Required:**
- 1000 ppm calibration solution

**Process:**
1. Rinse sensor with distilled water
2. Place in 1000 ppm solution
3. Wait for stable reading
4. Adjust calibration factor in code if needed
5. Verify with known solution

#### 5.3 Water Level Calibration

**Process:**
1. Place sensor at minimum water level position
2. Record analog reading as 0%
3. Fill to maximum level
4. Record analog reading as 100%
5. Update scaling factors in code

### Step 6: System Integration

#### 6.1 Physical Installation
1. Mount ESP32 in waterproof enclosure
2. Install sensors in reservoir/growing area
3. Route cables safely away from water
4. Mount relay module in accessible location
5. Install dosing pumps and reservoirs

#### 6.2 Plumbing Connections
```
Main Reservoir
├── pH Sensor (submerged)
├── TDS Sensor (submerged)
├── Water Temp Sensor (submerged)
├── Water Level Sensor (above water)
├── Main Pump (circulation)
└── Drainage/Overflow

Dosing System
├── pH Up Reservoir → Peristaltic Pump → Main Reservoir
├── pH Down Reservoir → Peristaltic Pump → Main Reservoir
├── Nutrient Reservoir → Peristaltic Pump → Main Reservoir
└── Fresh Water → Solenoid Valve → Main Reservoir
```

#### 6.3 Electrical Safety
- Use GFCI outlets
- Waterproof all connections
- Separate low/high voltage wiring
- Include emergency shutoff

### Step 7: Configuration for Your Plants

#### 7.1 Select Plant Profile
In web dashboard:
1. Go to Settings tab
2. Select plant type from dropdown
3. Set current growth stage
4. Adjust photoperiod if needed

#### 7.2 Fine-tune Parameters
Monitor for 24-48 hours and adjust:
- pH target ranges
- TDS/nutrient levels
- Temperature preferences
- Light intensity/timing

### Step 8: Monitoring Setup

#### 8.1 Cloud Logging (Optional)
If configured, verify:
- Data appears in ThingSpeak channel
- Firebase database receives updates
- Historical data is preserved

#### 8.2 Alert Configuration
Set up notifications for:
- pH out of range
- Low water level
- System errors
- Maintenance reminders

## Troubleshooting Installation Issues

### ESP32 Won't Upload
- Check USB cable and port
- Hold BOOT button during upload
- Verify board selection
- Try different baud rate (115200)

### Sensors Read Zero/Invalid
- Check wiring connections
- Verify power supply voltages
- Test sensors individually
- Check for short circuits

### WiFi Won't Connect
- Verify SSID/password
- Check signal strength
- Use 2.4GHz network only
- Reset network settings

### Relays Don't Activate
- Check relay module power
- Verify signal connections
- Test with multimeter
- Check logic levels (3.3V vs 5V)

### Web Interface Not Accessible
- Check IP address in Serial Monitor
- Verify network connection
- Try different browser
- Check firewall settings

## Maintenance Schedule

### Daily
- Check system status
- Verify water level
- Review any alerts

### Weekly
- Clean pH sensor electrode
- Check pump operation
- Refill dosing solutions
- Review growth data

### Monthly
- Recalibrate pH sensor
- Clean all sensors
- Replace dosing solutions
- Backup data/settings

### Quarterly
- Full system calibration
- Replace worn components
- Update firmware
- Review optimization data

## Support Resources

- **GitHub Repository**: Latest code and issues
- **Community Forum**: User discussions and tips
- **Video Tutorials**: Step-by-step installation guides
- **Schematic Files**: Detailed wiring diagrams

---

**Installation Complete! Your HydroBuddy system is ready for optimal plant growth! 🌱**