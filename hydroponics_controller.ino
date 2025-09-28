#include <WiFi.h>
#include <WebServer.h>
#include <DHT.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <Wire.h>
#include <BH1750.h>
#include <ArduinoJson.h>
#include <SPIFFS.h>
#include <time.h>

#define DHT_PIN 4
#define DHT_TYPE DHT22
#define ONE_WIRE_BUS 2
#define RELAY_PIN_BASE 16
#define PH_PIN 36
#define TDS_PIN 39
#define WATER_LEVEL_PIN 34
#define PUMP_PWM_PIN 25
#define FAN_PWM_PIN 26
#define LED_PWM_PIN 27

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

DHT dht(DHT_PIN, DHT_TYPE);
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature waterTempSensor(&oneWire);
BH1750 lightMeter;
WebServer server(80);

struct SensorData {
  float airTemp;
  float humidity;
  float waterTemp;
  float pH;
  float tds;
  float waterLevel;
  float lightIntensity;
  unsigned long timestamp;
};

struct OptimalRanges {
  float phMin = 5.5;
  float phMax = 6.5;
  float tdsMin = 600;
  float tdsMax = 1200;
  float waterTempMin = 18;
  float waterTempMax = 22;
  float airTempMin = 20;
  float airTempMax = 25;
  float humidityMin = 50;
  float humidityMax = 70;
  float lightMin = 200;
  float lightMax = 400;
};

SensorData currentData;
OptimalRanges optimalRanges;
bool systemActive = true;
int photoperiodHours = 16;
int lightStartHour = 6;

void setup() {
  Serial.begin(115200);

  dht.begin();
  waterTempSensor.begin();
  Wire.begin();
  lightMeter.begin();

  if (!SPIFFS.begin(true)) {
    Serial.println("SPIFFS Mount Failed");
    return;
  }

  initializePins();
  connectToWiFi();
  configTime(0, 0, "pool.ntp.org");

  server.on("/", handleRoot);
  server.on("/data", handleSensorData);
  server.on("/control", HTTP_POST, handleControl);
  server.on("/optimize", HTTP_POST, handleOptimize);
  server.begin();

  Serial.println("Hydroponics Controller Started");
}

void loop() {
  server.handleClient();

  if (millis() % 30000 == 0) {
    readSensors();
    logData();
    optimizeEnvironment();
  }

  delay(1000);
}

void initializePins() {
  for (int i = 0; i < 8; i++) {
    pinMode(RELAY_PIN_BASE + i, OUTPUT);
    digitalWrite(RELAY_PIN_BASE + i, LOW);
  }

  pinMode(PUMP_PWM_PIN, OUTPUT);
  pinMode(FAN_PWM_PIN, OUTPUT);
  pinMode(LED_PWM_PIN, OUTPUT);

  ledcSetup(0, 1000, 8);
  ledcSetup(1, 1000, 8);
  ledcSetup(2, 1000, 8);

  ledcAttachPin(PUMP_PWM_PIN, 0);
  ledcAttachPin(FAN_PWM_PIN, 1);
  ledcAttachPin(LED_PWM_PIN, 2);
}

void connectToWiFi() {
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.print("Connected to WiFi network with IP Address: ");
  Serial.println(WiFi.localIP());
}

void readSensors() {
  currentData.airTemp = dht.readTemperature();
  currentData.humidity = dht.readHumidity();

  waterTempSensor.requestTemperatures();
  currentData.waterTemp = waterTempSensor.getTempCByIndex(0);

  currentData.pH = readPH();
  currentData.tds = readTDS();
  currentData.waterLevel = readWaterLevel();
  currentData.lightIntensity = lightMeter.readLightLevel();

  time_t now;
  time(&now);
  currentData.timestamp = now;

  Serial.println("=== Sensor Readings ===");
  Serial.printf("Air Temp: %.1f°C, Humidity: %.1f%%\n", currentData.airTemp, currentData.humidity);
  Serial.printf("Water Temp: %.1f°C, pH: %.2f\n", currentData.waterTemp, currentData.pH);
  Serial.printf("TDS: %.0f ppm, Water Level: %.1f%%\n", currentData.tds, currentData.waterLevel);
  Serial.printf("Light: %.1f lux\n", currentData.lightIntensity);
}

float readPH() {
  int sensorValue = analogRead(PH_PIN);
  float voltage = sensorValue * (3.3 / 4095.0);
  float ph = 3.3 * voltage + 0.0;
  return ph;
}

float readTDS() {
  int sensorValue = analogRead(TDS_PIN);
  float voltage = sensorValue * (3.3 / 4095.0);
  float tdsValue = (133.42 * voltage * voltage * voltage - 255.86 * voltage * voltage + 857.39 * voltage) * 0.5;
  return tdsValue;
}

float readWaterLevel() {
  int sensorValue = analogRead(WATER_LEVEL_PIN);
  float percentage = (sensorValue / 4095.0) * 100;
  return percentage;
}

void optimizeEnvironment() {
  if (!systemActive) return;

  controlLighting();
  controlTemperature();
  controlHumidity();
  controlWaterQuality();
  controlNutrientFlow();
}

void controlLighting() {
  time_t now;
  struct tm timeinfo;
  time(&now);
  localtime_r(&now, &timeinfo);

  int currentHour = timeinfo.tm_hour;
  bool lightsShouldBeOn = (currentHour >= lightStartHour &&
                          currentHour < (lightStartHour + photoperiodHours)) ||
                         (lightStartHour + photoperiodHours > 24 &&
                          currentHour < (lightStartHour + photoperiodHours - 24));

  if (lightsShouldBeOn) {
    if (currentData.lightIntensity < optimalRanges.lightMin) {
      ledcWrite(2, 255);
      Serial.println("LED lights ON - Insufficient light");
    } else if (currentData.lightIntensity > optimalRanges.lightMax) {
      ledcWrite(2, 128);
      Serial.println("LED lights dimmed - Excessive light");
    } else {
      ledcWrite(2, 200);
    }
  } else {
    ledcWrite(2, 0);
  }
}

void controlTemperature() {
  if (currentData.airTemp > optimalRanges.airTempMax) {
    ledcWrite(1, 255);
    Serial.println("Cooling fan ON - High temperature");
  } else if (currentData.airTemp < optimalRanges.airTempMin) {
    ledcWrite(1, 0);
    Serial.println("Cooling fan OFF - Low temperature");
  } else {
    int fanSpeed = map(currentData.airTemp, optimalRanges.airTempMin, optimalRanges.airTempMax, 100, 200);
    ledcWrite(1, fanSpeed);
  }
}

void controlHumidity() {
  if (currentData.humidity > optimalRanges.humidityMax) {
    digitalWrite(RELAY_PIN_BASE + 2, HIGH);
    Serial.println("Dehumidifier ON - High humidity");
  } else {
    digitalWrite(RELAY_PIN_BASE + 2, LOW);
  }

  if (currentData.humidity < optimalRanges.humidityMin) {
    digitalWrite(RELAY_PIN_BASE + 3, HIGH);
    Serial.println("Humidifier ON - Low humidity");
  } else {
    digitalWrite(RELAY_PIN_BASE + 3, LOW);
  }
}

void controlWaterQuality() {
  if (currentData.pH < optimalRanges.phMin) {
    activateRelay(4, 2000);
    Serial.println("pH UP dosing");
  } else if (currentData.pH > optimalRanges.phMax) {
    activateRelay(5, 2000);
    Serial.println("pH DOWN dosing");
  }

  if (currentData.tds < optimalRanges.tdsMin) {
    activateRelay(6, 3000);
    Serial.println("Nutrient dosing - Low TDS");
  }

  if (currentData.waterLevel < 20) {
    activateRelay(7, 5000);
    Serial.println("Water refill - Low level");
  }
}

void controlNutrientFlow() {
  int pumpSpeed = 150;

  if (currentData.waterTemp > optimalRanges.waterTempMax) {
    pumpSpeed = 200;
  } else if (currentData.waterTemp < optimalRanges.waterTempMin) {
    pumpSpeed = 100;
  }

  ledcWrite(0, pumpSpeed);
}

void activateRelay(int relayIndex, int duration) {
  digitalWrite(RELAY_PIN_BASE + relayIndex, HIGH);
  delay(duration);
  digitalWrite(RELAY_PIN_BASE + relayIndex, LOW);
}

void logData() {
  File file = SPIFFS.open("/data.json", "a");
  if (file) {
    DynamicJsonDocument doc(1024);
    doc["timestamp"] = currentData.timestamp;
    doc["airTemp"] = currentData.airTemp;
    doc["humidity"] = currentData.humidity;
    doc["waterTemp"] = currentData.waterTemp;
    doc["pH"] = currentData.pH;
    doc["tds"] = currentData.tds;
    doc["waterLevel"] = currentData.waterLevel;
    doc["light"] = currentData.lightIntensity;

    String jsonString;
    serializeJson(doc, jsonString);
    file.println(jsonString);
    file.close();
  }
}

void handleRoot() {
  String html = R"(
<!DOCTYPE html>
<html>
<head>
    <title>HydroBuddy Controller</title>
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <style>
        body { font-family: Arial; margin: 20px; background: #f0f0f0; }
        .container { max-width: 800px; margin: 0 auto; background: white; padding: 20px; border-radius: 10px; }
        .sensor-grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(200px, 1fr)); gap: 15px; margin: 20px 0; }
        .sensor-card { background: #e8f5e8; padding: 15px; border-radius: 8px; text-align: center; }
        .sensor-value { font-size: 24px; font-weight: bold; color: #2c5530; }
        .sensor-label { font-size: 14px; color: #666; margin-top: 5px; }
        .status-good { border-left: 5px solid #4CAF50; }
        .status-warning { border-left: 5px solid #FF9800; }
        .status-critical { border-left: 5px solid #F44336; }
        .controls { margin: 20px 0; }
        .btn { background: #4CAF50; color: white; padding: 10px 20px; border: none; border-radius: 5px; cursor: pointer; margin: 5px; }
        .btn:hover { background: #45a049; }
        .btn-danger { background: #f44336; }
        .btn-danger:hover { background: #da190b; }
    </style>
</head>
<body>
    <div class="container">
        <h1>🌱 HydroBuddy Control System</h1>
        <div id="status">Loading...</div>
        <div class="sensor-grid" id="sensorGrid"></div>
        <div class="controls">
            <button class="btn" onclick="toggleSystem()">Toggle System</button>
            <button class="btn" onclick="optimizeNow()">Optimize Now</button>
            <button class="btn btn-danger" onclick="emergencyStop()">Emergency Stop</button>
        </div>
    </div>

    <script>
        function updateData() {
            fetch('/data')
                .then(response => response.json())
                .then(data => {
                    document.getElementById('status').innerHTML =
                        `<h3>System Status: ${data.systemActive ? 'Active' : 'Inactive'}</h3>`;

                    const grid = document.getElementById('sensorGrid');
                    grid.innerHTML = `
                        <div class="sensor-card ${getStatus(data.airTemp, 20, 25)}">
                            <div class="sensor-value">${data.airTemp.toFixed(1)}°C</div>
                            <div class="sensor-label">Air Temperature</div>
                        </div>
                        <div class="sensor-card ${getStatus(data.humidity, 50, 70)}">
                            <div class="sensor-value">${data.humidity.toFixed(1)}%</div>
                            <div class="sensor-label">Humidity</div>
                        </div>
                        <div class="sensor-card ${getStatus(data.waterTemp, 18, 22)}">
                            <div class="sensor-value">${data.waterTemp.toFixed(1)}°C</div>
                            <div class="sensor-label">Water Temperature</div>
                        </div>
                        <div class="sensor-card ${getStatus(data.pH, 5.5, 6.5)}">
                            <div class="sensor-value">${data.pH.toFixed(2)}</div>
                            <div class="sensor-label">pH Level</div>
                        </div>
                        <div class="sensor-card ${getStatus(data.tds, 600, 1200)}">
                            <div class="sensor-value">${data.tds.toFixed(0)}</div>
                            <div class="sensor-label">TDS (ppm)</div>
                        </div>
                        <div class="sensor-card ${getStatus(data.waterLevel, 30, 100)}">
                            <div class="sensor-value">${data.waterLevel.toFixed(1)}%</div>
                            <div class="sensor-label">Water Level</div>
                        </div>
                        <div class="sensor-card ${getStatus(data.light, 200, 400)}">
                            <div class="sensor-value">${data.light.toFixed(0)}</div>
                            <div class="sensor-label">Light (lux)</div>
                        </div>
                    `;
                });
        }

        function getStatus(value, min, max) {
            if (value >= min && value <= max) return 'status-good';
            if (value < min * 0.8 || value > max * 1.2) return 'status-critical';
            return 'status-warning';
        }

        function toggleSystem() {
            fetch('/control', { method: 'POST', body: 'action=toggle' });
        }

        function optimizeNow() {
            fetch('/optimize', { method: 'POST' });
        }

        function emergencyStop() {
            fetch('/control', { method: 'POST', body: 'action=emergency' });
        }

        setInterval(updateData, 5000);
        updateData();
    </script>
</body>
</html>
  )";
  server.send(200, "text/html", html);
}

void handleSensorData() {
  DynamicJsonDocument doc(1024);
  doc["airTemp"] = currentData.airTemp;
  doc["humidity"] = currentData.humidity;
  doc["waterTemp"] = currentData.waterTemp;
  doc["pH"] = currentData.pH;
  doc["tds"] = currentData.tds;
  doc["waterLevel"] = currentData.waterLevel;
  doc["light"] = currentData.lightIntensity;
  doc["timestamp"] = currentData.timestamp;
  doc["systemActive"] = systemActive;

  String response;
  serializeJson(doc, response);
  server.send(200, "application/json", response);
}

void handleControl() {
  String action = server.arg("action");

  if (action == "toggle") {
    systemActive = !systemActive;
    Serial.printf("System %s\n", systemActive ? "activated" : "deactivated");
  } else if (action == "emergency") {
    systemActive = false;
    for (int i = 0; i < 8; i++) {
      digitalWrite(RELAY_PIN_BASE + i, LOW);
    }
    ledcWrite(0, 0);
    ledcWrite(1, 0);
    ledcWrite(2, 0);
    Serial.println("EMERGENCY STOP ACTIVATED");
  }

  server.send(200, "text/plain", "OK");
}

void handleOptimize() {
  optimizeEnvironment();
  server.send(200, "text/plain", "Optimization complete");
}