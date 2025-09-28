# HydroBuddy - Smart Vertical Hydroponics Controller

🌱 **Advanced IoT-based environment control system for optimal plant growth**

## Overview

HydroBuddy is a comprehensive Arduino-based system designed to monitor and optimize growing conditions in vertical hydroponic setups. It tracks water quality, environmental conditions, and plant growth, then automatically adjusts parameters for optimal yield.

## Features

### 🔬 **Advanced Monitoring**
- **Water Quality**: pH, TDS/EC, temperature, water level
- **Environment**: Air temperature, humidity, light intensity
- **Growth Tracking**: Time-lapse photography and data analysis
- **Real-time Data**: 30-second sensor readings with cloud logging

### 🤖 **Intelligent Automation**
- **Adaptive pH Control**: Automatic pH adjustment with PID control
- **Nutrient Management**: Smart dosing based on growth stage
- **Climate Control**: Temperature and humidity regulation
- **Lighting System**: Full-spectrum LED with photoperiod control

### 📱 **Web Dashboard**
- **Real-time Monitoring**: Live sensor data and trends
- **Remote Control**: Manual overrides and adjustments
- **Analytics**: Historical data and growth predictions
- **Alerts**: SMS/email notifications for critical conditions

### 🧠 **Machine Learning**
- **Growth Stage Detection**: Automatic progression tracking
- **Predictive Optimization**: Data-driven parameter adjustment
- **Plant-specific Profiles**: Optimized settings for different crops
- **Adaptive Learning**: System improves over time

## Hardware Requirements

### Core Components ($300-450 total)

#### **Controller & Connectivity**
- ESP32 DevKit V1 - $8-12
- MicroSD Card Module - $5
- 12V 5A Power Supply - $20-25
- Buck Converters (5V, 3.3V) - $5-10

#### **Water Quality Sensors**
- pH Sensor Kit (DFRobot Gravity) - $25-35
- TDS/EC Sensor (DFRobot Gravity) - $15-25
- DS18B20 Waterproof Temperature - $5-10
- Ultrasonic Water Level Sensor - $10-15

#### **Environmental Sensors**
- DHT22/SHT30 (Temp/Humidity) - $8-15
- BH1750 Light Sensor - $5-10
- ESP32-CAM Module - $20-30

#### **Actuators & Control**
- 8-Channel Relay Module - $8-12
- Submersible Water Pumps (2x) - $15-25 each
- Peristaltic Pumps (3x) - $25-40 each
- 12V Solenoid Valves (3x) - $20-30 each
- 12V PC Fans (2x) - $10-15 each

#### **Lighting System**
- Full Spectrum LED Strips - $30-50
- PWM Dimmer Controller - $10-15

## Software Setup

### 1. Arduino IDE Configuration

```bash
# Install ESP32 Board Package
# In Arduino IDE: File > Preferences > Additional Board Manager URLs:
https://dl.espressif.com/dl/package_esp32_index.json

# Install required libraries:
```

**Required Libraries:**
```
WiFi (built-in)
WebServer (built-in)
DHT sensor library
OneWire
DallasTemperature
ArduinoJson
BH1750
Preferences
ArduinoOTA
```

### 2. Upload Code

1. **Download all project files** to your Arduino IDE
2. **Configure WiFi credentials** in `hydroponics_controller.ino`:
   ```cpp
   const char* ssid = "YOUR_WIFI_SSID";
   const char* password = "YOUR_WIFI_PASSWORD";
   ```
3. **Set up cloud services** (optional):
   - ThingSpeak API key in `data_logger.h`
   - Firebase URL and auth in `data_logger.h`
4. **Upload to ESP32**

### 3. Hardware Assembly

#### **Pin Configuration**
```
ESP32 Pin | Component | Function
----------|-----------|----------
4         | DHT22     | Air Temp/Humidity
2         | DS18B20   | Water Temperature
21        | SDA       | I2C Bus (Light sensor)
22        | SCL       | I2C Bus
36        | pH Sensor | Analog pH reading
39        | TDS Sensor| Analog TDS reading
34        | Water Level| Analog level reading
16-23     | Relays    | Control outputs
25        | Pump PWM  | Water circulation
26        | Fan PWM   | Ventilation
27        | LED PWM   | Lighting control
```

#### **Wiring Diagram**
```
[ESP32] ----I2C----> [BH1750 Light Sensor]
   |                 [SHT30 Temp/Humidity]
   |
   |----- ADC -----> [pH Sensor]
   |                 [TDS Sensor]
   |                 [Water Level]
   |
   |----- 1-Wire --> [DS18B20 Water Temp]
   |
   |----- Digital -> [8-Channel Relay Module]
   |                    |
   |                    ├-> Nutrient Pump
   |                    ├-> pH Up Pump
   |                    ├-> pH Down Pump
   |                    ├-> Water Refill Valve
   |                    ├-> Humidifier
   |                    ├-> Dehumidifier
   |                    └-> Spare outputs
   |
   └----- PWM -----> [LED Controller]
                     [Fan Controller]
                     [Main Pump Controller]
```

### 4. Calibration

#### **pH Sensor Calibration**
1. Prepare pH 4.0, 7.0, and 10.0 buffer solutions
2. Access calibration mode via web interface
3. Follow on-screen prompts for 3-point calibration

#### **TDS Sensor Calibration**
1. Use standard 1000ppm calibration solution
2. Adjust scaling factor in code if needed
3. Verify with secondary measurement device

#### **Water Level Calibration**
1. Fill reservoir to maximum level
2. Record sensor reading as 100%
3. Empty to minimum level
4. Record sensor reading as 0%
5. Update scaling in code

## Plant Profiles

### Pre-configured Profiles

#### **Lettuce**
- pH: 5.5-6.5 (optimal: 6.0)
- TDS: 560-840 ppm (optimal: 700)
- Temperature: 18-24°C (optimal: 21°C)
- Humidity: 50-70% (optimal: 60%)
- Light: 150-300 µmol/m²/s
- DLI: 12-14 mol/m²/day

#### **Tomato**
- pH: 5.8-6.2 (optimal: 6.0)
- TDS: 800-1500 ppm (optimal: 1200)
- Temperature: 20-26°C (optimal: 23°C)
- Humidity: 60-80% (optimal: 70%)
- Light: 250-400 µmol/m²/s
- DLI: 14-16 mol/m²/day

#### **Basil**
- pH: 5.5-6.5 (optimal: 6.0)
- TDS: 560-1260 ppm (optimal: 910)
- Temperature: 18-25°C (optimal: 21°C)
- Humidity: 40-60% (optimal: 50%)
- Light: 200-350 µmol/m²/s
- DLI: 12-14 mol/m²/day

## System Operation

### 1. Initial Setup

1. **Power on system** and wait for WiFi connection
2. **Access web interface** at ESP32 IP address
3. **Select plant type** and growth stage
4. **Verify sensor readings** are reasonable
5. **Run initial optimization** cycle

### 2. Daily Operation

The system operates automatically with minimal intervention:

- **Continuous monitoring** every 30 seconds
- **Automatic adjustments** based on optimal ranges
- **Data logging** to local storage and cloud
- **Alert generation** for critical conditions

### 3. Manual Controls

Access via web dashboard:
- **pH adjustment** - Manual dosing controls
- **Nutrient dosing** - Add nutrients as needed
- **Lighting control** - Intensity and timing
- **Ventilation** - Fan speed adjustment
- **Water management** - Refill and circulation

## Troubleshooting

### Common Issues

#### **Sensor Readings Incorrect**
- Check wiring connections
- Verify power supply voltage
- Recalibrate affected sensors
- Replace if damaged

#### **WiFi Connection Problems**
- Verify credentials in code
- Check signal strength
- Reset ESP32 and reconnect
- Use AP mode for initial setup

#### **pH Drift**
- Calibrate pH sensor monthly
- Check buffer solution quality
- Verify electrode condition
- Clean sensor regularly

#### **Pump Not Working**
- Check relay operation (LED indicator)
- Verify pump power supply
- Test pump directly with multimeter
- Replace if motor burned out

### Maintenance Schedule

#### **Daily**
- Check water level
- Verify system status LED
- Review web dashboard alerts

#### **Weekly**
- Clean pH sensor
- Check pump operation
- Refill dosing solutions
- Review growth data

#### **Monthly**
- Calibrate pH sensor
- Clean TDS sensor
- Replace dosing solutions
- Update firmware if available

#### **Quarterly**
- Full system calibration
- Replace worn pumps/valves
- Review and optimize profiles
- Backup configuration data

## Advanced Features

### 1. Cloud Integration

#### **ThingSpeak Setup**
1. Create ThingSpeak account
2. Create new channel with 7 fields:
   - Field 1: Air Temperature
   - Field 2: Humidity
   - Field 3: Water Temperature
   - Field 4: pH
   - Field 5: TDS
   - Field 6: Water Level
   - Field 7: Light Intensity
3. Copy API key to `data_logger.h`

#### **Firebase Setup**
1. Create Firebase project
2. Enable Realtime Database
3. Generate service account key
4. Update credentials in `data_logger.h`

### 2. Mobile App Integration

The web dashboard is mobile-responsive and can be:
- **Bookmarked** as home screen app
- **Accessed remotely** via port forwarding
- **Integrated with notifications** via push services

### 3. Machine Learning Enhancement

Future updates may include:
- **Growth prediction models**
- **Yield optimization algorithms**
- **Disease detection from camera data**
- **Energy consumption optimization**

## Safety Considerations

### Electrical Safety
- Use GFCI outlets near water
- Waterproof all electrical connections
- Separate low and high voltage wiring
- Include emergency shutoff switch

### Chemical Safety
- Store pH solutions safely
- Label all dosing containers
- Use food-grade materials only
- Provide ventilation for chemical storage

### System Safety
- Monitor for leaks regularly
- Include water level protection
- Test emergency stops monthly
- Backup power for critical functions

## Support & Community

### Documentation
- Hardware schematics: `/docs/hardware/`
- API documentation: `/docs/api/`
- Troubleshooting guide: `/docs/troubleshooting/`

### Community
- GitHub Issues: Report bugs and feature requests
- Discord Server: Real-time community support
- Forum: Share growing tips and modifications

### Contributing
We welcome contributions! Please see `CONTRIBUTING.md` for guidelines.

## License

This project is licensed under the MIT License - see `LICENSE` file for details.

---

**Happy Growing! 🌱**

For questions or support, please open an issue on GitHub or contact the community.