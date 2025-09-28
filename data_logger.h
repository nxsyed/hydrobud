#ifndef DATA_LOGGER_H
#define DATA_LOGGER_H

#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <SPIFFS.h>
#include <time.h>

class DataLogger {
private:
  String thingSpeakAPI = "YOUR_THINGSPEAK_API_KEY";
  String thingSpeakURL = "http://api.thingspeak.com/update";
  String firebaseURL = "YOUR_FIREBASE_URL";
  String firebaseAuth = "YOUR_FIREBASE_AUTH";

  unsigned long lastUpload = 0;
  const unsigned long uploadInterval = 60000;

public:
  DataLogger();
  void begin();
  void logToLocal(const SensorData& data);
  void uploadToCloud(const SensorData& data);
  void syncOfflineData();
  String getLocalData(int hours = 24);
  void clearOldData(int daysToKeep = 7);
  bool isConnected();
};

DataLogger::DataLogger() {}

void DataLogger::begin() {
  if (!SPIFFS.begin(true)) {
    Serial.println("SPIFFS Mount Failed");
    return;
  }

  configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  Serial.println("Data Logger initialized");
}

void DataLogger::logToLocal(const SensorData& data) {
  File file = SPIFFS.open("/sensor_data.jsonl", "a");
  if (!file) {
    Serial.println("Failed to open file for writing");
    return;
  }

  DynamicJsonDocument doc(512);
  doc["timestamp"] = data.timestamp;
  doc["airTemp"] = data.airTemp;
  doc["humidity"] = data.humidity;
  doc["waterTemp"] = data.waterTemp;
  doc["pH"] = data.pH;
  doc["tds"] = data.tds;
  doc["waterLevel"] = data.waterLevel;
  doc["light"] = data.lightIntensity;

  String jsonString;
  serializeJson(doc, jsonString);
  file.println(jsonString);
  file.close();

  Serial.println("Data logged locally");
}

void DataLogger::uploadToCloud(const SensorData& data) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi not connected, storing offline");
    logToLocal(data);
    return;
  }

  if (millis() - lastUpload < uploadInterval) {
    return;
  }

  HTTPClient http;

  String thingSpeakData = thingSpeakURL + "?api_key=" + thingSpeakAPI +
                         "&field1=" + String(data.airTemp) +
                         "&field2=" + String(data.humidity) +
                         "&field3=" + String(data.waterTemp) +
                         "&field4=" + String(data.pH) +
                         "&field5=" + String(data.tds) +
                         "&field6=" + String(data.waterLevel) +
                         "&field7=" + String(data.lightIntensity);

  http.begin(thingSpeakData);
  int httpResponseCode = http.GET();

  if (httpResponseCode > 0) {
    String response = http.getString();
    Serial.println("ThingSpeak upload successful: " + response);
    lastUpload = millis();
  } else {
    Serial.println("ThingSpeak upload failed");
    logToLocal(data);
  }

  http.end();

  uploadToFirebase(data);
}

void DataLogger::uploadToFirebase(const SensorData& data) {
  if (firebaseURL.length() == 0) return;

  HTTPClient http;
  http.begin(firebaseURL + "/sensor_data.json?auth=" + firebaseAuth);
  http.addHeader("Content-Type", "application/json");

  DynamicJsonDocument doc(512);
  doc["timestamp"] = data.timestamp;
  doc["airTemp"] = data.airTemp;
  doc["humidity"] = data.humidity;
  doc["waterTemp"] = data.waterTemp;
  doc["pH"] = data.pH;
  doc["tds"] = data.tds;
  doc["waterLevel"] = data.waterLevel;
  doc["light"] = data.lightIntensity;

  String jsonString;
  serializeJson(doc, jsonString);

  int httpResponseCode = http.POST(jsonString);

  if (httpResponseCode > 0) {
    Serial.println("Firebase upload successful");
  } else {
    Serial.println("Firebase upload failed");
  }

  http.end();
}

void DataLogger::syncOfflineData() {
  if (WiFi.status() != WL_CONNECTED) return;

  File file = SPIFFS.open("/sensor_data.jsonl", "r");
  if (!file) return;

  Serial.println("Syncing offline data...");

  while (file.available()) {
    String line = file.readStringUntil('\n');
    if (line.length() > 0) {
      DynamicJsonDocument doc(512);
      deserializeJson(doc, line);

      SensorData data;
      data.timestamp = doc["timestamp"];
      data.airTemp = doc["airTemp"];
      data.humidity = doc["humidity"];
      data.waterTemp = doc["waterTemp"];
      data.pH = doc["pH"];
      data.tds = doc["tds"];
      data.waterLevel = doc["waterLevel"];
      data.lightIntensity = doc["light"];

      uploadToCloud(data);
      delay(1000);
    }
  }

  file.close();
  SPIFFS.remove("/sensor_data.jsonl");
  Serial.println("Offline data sync complete");
}

String DataLogger::getLocalData(int hours) {
  File file = SPIFFS.open("/sensor_data.jsonl", "r");
  if (!file) return "[]";

  time_t now;
  time(&now);
  time_t cutoff = now - (hours * 3600);

  String result = "[";
  bool first = true;

  while (file.available()) {
    String line = file.readStringUntil('\n');
    if (line.length() > 0) {
      DynamicJsonDocument doc(512);
      deserializeJson(doc, line);

      if (doc["timestamp"].as<time_t>() >= cutoff) {
        if (!first) result += ",";
        result += line;
        first = false;
      }
    }
  }

  result += "]";
  file.close();
  return result;
}

void DataLogger::clearOldData(int daysToKeep) {
  time_t now;
  time(&now);
  time_t cutoff = now - (daysToKeep * 24 * 3600);

  File inputFile = SPIFFS.open("/sensor_data.jsonl", "r");
  File outputFile = SPIFFS.open("/temp_data.jsonl", "w");

  if (!inputFile || !outputFile) return;

  while (inputFile.available()) {
    String line = inputFile.readStringUntil('\n');
    if (line.length() > 0) {
      DynamicJsonDocument doc(512);
      deserializeJson(doc, line);

      if (doc["timestamp"].as<time_t>() >= cutoff) {
        outputFile.println(line);
      }
    }
  }

  inputFile.close();
  outputFile.close();

  SPIFFS.remove("/sensor_data.jsonl");
  SPIFFS.rename("/temp_data.jsonl", "/sensor_data.jsonl");

  Serial.println("Old data cleared");
}

bool DataLogger::isConnected() {
  return WiFi.status() == WL_CONNECTED;
}

#endif