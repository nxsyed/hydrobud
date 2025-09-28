#ifndef GROWTH_OPTIMIZER_H
#define GROWTH_OPTIMIZER_H

#include <Arduino.h>
#include <ArduinoJson.h>
#include <math.h>

struct PlantProfile {
  String plantType;
  struct {
    float phMin, phMax, phOptimal;
    float tdsMin, tdsMax, tdsOptimal;
    float tempMin, tempMax, tempOptimal;
    float humidityMin, humidityMax, humidityOptimal;
    float lightMin, lightMax, lightOptimal;
    int dlirequirement;
    int photoperiodHours;
  } requirements;

  struct {
    float seedling = 0.8;
    float vegetative = 1.0;
    float flowering = 1.2;
    float fruiting = 1.1;
  } nutrientMultipliers;
};

enum GrowthStage {
  SEEDLING,
  VEGETATIVE,
  FLOWERING,
  FRUITING
};

class GrowthOptimizer {
private:
  PlantProfile currentProfile;
  GrowthStage currentStage;
  unsigned long stageStartTime;

  float growthRate;
  float healthScore;
  float efficiencyScore;

  float phHistory[24];
  float tdsHistory[24];
  float tempHistory[24];
  int historyIndex;

  struct PIDController {
    float kp, ki, kd;
    float lastError, integral;
  } phPID, tdsPID, tempPID;

public:
  GrowthOptimizer();
  void begin(String plantType);
  void updateGrowthStage(GrowthStage stage);
  OptimalRanges calculateOptimalRanges(const SensorData& currentData);
  float calculateHealthScore(const SensorData& data);
  void updateHistory(const SensorData& data);
  void optimizeForGrowth(SensorData& targetData);
  String getRecommendations(const SensorData& data);
  void adaptiveOptimization(const SensorData& data);
  bool detectStressConditions(const SensorData& data);
  float predictOptimalAdjustment(float current, float target, float history[]);
};

GrowthOptimizer::GrowthOptimizer() {
  historyIndex = 0;
  currentStage = SEEDLING;
  stageStartTime = millis();

  phPID = {2.0, 0.1, 0.5, 0, 0};
  tdsPID = {1.5, 0.05, 0.3, 0, 0};
  tempPID = {1.0, 0.02, 0.2, 0, 0};

  for (int i = 0; i < 24; i++) {
    phHistory[i] = 6.0;
    tdsHistory[i] = 800;
    tempHistory[i] = 22;
  }
}

void GrowthOptimizer::begin(String plantType) {
  currentProfile.plantType = plantType;

  if (plantType == "lettuce") {
    currentProfile.requirements = {
      5.5, 6.5, 6.0,
      560, 840, 700,
      18, 24, 21,
      50, 70, 60,
      150, 300, 225,
      12, 14
    };
  } else if (plantType == "tomato") {
    currentProfile.requirements = {
      5.8, 6.2, 6.0,
      800, 1500, 1200,
      20, 26, 23,
      60, 80, 70,
      250, 400, 325,
      14, 16
    };
  } else if (plantType == "basil") {
    currentProfile.requirements = {
      5.5, 6.5, 6.0,
      560, 1260, 910,
      18, 25, 21,
      40, 60, 50,
      200, 350, 275,
      12, 14
    };
  } else {
    currentProfile.requirements = {
      5.5, 6.5, 6.0,
      600, 1200, 900,
      18, 25, 22,
      50, 70, 60,
      200, 400, 300,
      14, 16
    };
  }

  Serial.println("Growth optimizer initialized for: " + plantType);
}

OptimalRanges GrowthOptimizer::calculateOptimalRanges(const SensorData& currentData) {
  OptimalRanges ranges;

  float stageMultiplier = currentProfile.nutrientMultipliers.vegetative;
  switch (currentStage) {
    case SEEDLING:
      stageMultiplier = currentProfile.nutrientMultipliers.seedling;
      break;
    case VEGETATIVE:
      stageMultiplier = currentProfile.nutrientMultipliers.vegetative;
      break;
    case FLOWERING:
      stageMultiplier = currentProfile.nutrientMultipliers.flowering;
      break;
    case FRUITING:
      stageMultiplier = currentProfile.nutrientMultipliers.fruiting;
      break;
  }

  ranges.phMin = currentProfile.requirements.phMin;
  ranges.phMax = currentProfile.requirements.phMax;
  ranges.tdsMin = currentProfile.requirements.tdsMin * stageMultiplier;
  ranges.tdsMax = currentProfile.requirements.tdsMax * stageMultiplier;
  ranges.waterTempMin = currentProfile.requirements.tempMin;
  ranges.waterTempMax = currentProfile.requirements.tempMax;
  ranges.airTempMin = currentProfile.requirements.tempMin;
  ranges.airTempMax = currentProfile.requirements.tempMax;
  ranges.humidityMin = currentProfile.requirements.humidityMin;
  ranges.humidityMax = currentProfile.requirements.humidityMax;
  ranges.lightMin = currentProfile.requirements.lightMin;
  ranges.lightMax = currentProfile.requirements.lightMax;

  return ranges;
}

float GrowthOptimizer::calculateHealthScore(const SensorData& data) {
  float score = 100.0;

  if (data.pH < currentProfile.requirements.phMin || data.pH > currentProfile.requirements.phMax) {
    score -= abs(data.pH - currentProfile.requirements.phOptimal) * 10;
  }

  if (data.tds < currentProfile.requirements.tdsMin || data.tds > currentProfile.requirements.tdsMax) {
    score -= abs(data.tds - currentProfile.requirements.tdsOptimal) / 10;
  }

  if (data.waterTemp < currentProfile.requirements.tempMin || data.waterTemp > currentProfile.requirements.tempMax) {
    score -= abs(data.waterTemp - currentProfile.requirements.tempOptimal) * 2;
  }

  if (data.humidity < currentProfile.requirements.humidityMin || data.humidity > currentProfile.requirements.humidityMax) {
    score -= abs(data.humidity - currentProfile.requirements.humidityOptimal) * 0.5;
  }

  if (data.lightIntensity < currentProfile.requirements.lightMin || data.lightIntensity > currentProfile.requirements.lightMax) {
    score -= abs(data.lightIntensity - currentProfile.requirements.lightOptimal) / 5;
  }

  score = max(score, 0.0);
  healthScore = score;

  return score;
}

void GrowthOptimizer::updateHistory(const SensorData& data) {
  phHistory[historyIndex] = data.pH;
  tdsHistory[historyIndex] = data.tds;
  tempHistory[historyIndex] = data.waterTemp;

  historyIndex = (historyIndex + 1) % 24;
}

void GrowthOptimizer::optimizeForGrowth(SensorData& targetData) {
  float phTarget = currentProfile.requirements.phOptimal;
  float tdsTarget = currentProfile.requirements.tdsOptimal;
  float tempTarget = currentProfile.requirements.tempOptimal;

  switch (currentStage) {
    case SEEDLING:
      tdsTarget *= currentProfile.nutrientMultipliers.seedling;
      break;
    case VEGETATIVE:
      tdsTarget *= currentProfile.nutrientMultipliers.vegetative;
      phTarget = currentProfile.requirements.phOptimal + 0.1;
      break;
    case FLOWERING:
      tdsTarget *= currentProfile.nutrientMultipliers.flowering;
      phTarget = currentProfile.requirements.phOptimal - 0.1;
      break;
    case FRUITING:
      tdsTarget *= currentProfile.nutrientMultipliers.fruiting;
      break;
  }

  targetData.pH = predictOptimalAdjustment(targetData.pH, phTarget, phHistory);
  targetData.tds = predictOptimalAdjustment(targetData.tds, tdsTarget, tdsHistory);
  targetData.waterTemp = predictOptimalAdjustment(targetData.waterTemp, tempTarget, tempHistory);
}

String GrowthOptimizer::getRecommendations(const SensorData& data) {
  DynamicJsonDocument doc(1024);
  JsonArray recommendations = doc.createNestedArray("recommendations");

  float health = calculateHealthScore(data);
  doc["healthScore"] = health;
  doc["currentStage"] = (int)currentStage;
  doc["stageAge"] = (millis() - stageStartTime) / (1000 * 60 * 60 * 24);

  if (data.pH < currentProfile.requirements.phMin) {
    recommendations.add("pH too low - increase pH solution dosing");
  } else if (data.pH > currentProfile.requirements.phMax) {
    recommendations.add("pH too high - increase pH down solution dosing");
  }

  if (data.tds < currentProfile.requirements.tdsMin) {
    recommendations.add("Nutrient concentration too low - increase nutrient dosing");
  } else if (data.tds > currentProfile.requirements.tdsMax) {
    recommendations.add("Nutrient concentration too high - dilute with fresh water");
  }

  if (data.waterTemp < currentProfile.requirements.tempMin) {
    recommendations.add("Water temperature too low - increase circulation or add heater");
  } else if (data.waterTemp > currentProfile.requirements.tempMax) {
    recommendations.add("Water temperature too high - increase cooling or reduce pump speed");
  }

  if (data.lightIntensity < currentProfile.requirements.lightMin) {
    recommendations.add("Light intensity too low - increase LED power or duration");
  } else if (data.lightIntensity > currentProfile.requirements.lightMax) {
    recommendations.add("Light intensity too high - reduce LED power or add shading");
  }

  if (health < 70) {
    recommendations.add("ALERT: Plant health below optimal - immediate attention required");
  }

  if (detectStressConditions(data)) {
    recommendations.add("WARNING: Stress conditions detected - check system immediately");
  }

  unsigned long stageAge = (millis() - stageStartTime) / (1000 * 60 * 60 * 24);
  if (currentStage == SEEDLING && stageAge > 14) {
    recommendations.add("Consider transitioning to vegetative stage");
  } else if (currentStage == VEGETATIVE && stageAge > 30) {
    recommendations.add("Consider transitioning to flowering stage");
  }

  String result;
  serializeJson(doc, result);
  return result;
}

void GrowthOptimizer::adaptiveOptimization(const SensorData& data) {
  float avgPh = 0, avgTds = 0, avgTemp = 0;
  for (int i = 0; i < 24; i++) {
    avgPh += phHistory[i];
    avgTds += tdsHistory[i];
    avgTemp += tempHistory[i];
  }
  avgPh /= 24;
  avgTds /= 24;
  avgTemp /= 24;

  float phVariance = 0, tdsVariance = 0, tempVariance = 0;
  for (int i = 0; i < 24; i++) {
    phVariance += pow(phHistory[i] - avgPh, 2);
    tdsVariance += pow(tdsHistory[i] - avgTds, 2);
    tempVariance += pow(tempHistory[i] - avgTemp, 2);
  }
  phVariance /= 24;
  tdsVariance /= 24;
  tempVariance /= 24;

  if (phVariance > 0.1) {
    phPID.kp *= 1.1;
    phPID.ki *= 0.9;
  }
  if (tdsVariance > 10000) {
    tdsPID.kp *= 1.1;
    tdsPID.ki *= 0.9;
  }
  if (tempVariance > 4) {
    tempPID.kp *= 1.1;
    tempPID.ki *= 0.9;
  }

  phPID.kp = constrain(phPID.kp, 0.5, 5.0);
  tdsPID.kp = constrain(tdsPID.kp, 0.5, 3.0);
  tempPID.kp = constrain(tempPID.kp, 0.5, 2.0);
}

bool GrowthOptimizer::detectStressConditions(const SensorData& data) {
  if (data.pH < 4.0 || data.pH > 8.0) return true;
  if (data.tds < 200 || data.tds > 2000) return true;
  if (data.waterTemp < 10 || data.waterTemp > 35) return true;
  if (data.humidity < 20 || data.humidity > 90) return true;
  if (data.waterLevel < 10) return true;

  float phSlope = 0, tdsSlope = 0;
  for (int i = 1; i < 24; i++) {
    phSlope += phHistory[i] - phHistory[i-1];
    tdsSlope += tdsHistory[i] - tdsHistory[i-1];
  }

  if (abs(phSlope) > 2.0 || abs(tdsSlope) > 500) return true;

  return false;
}

float GrowthOptimizer::predictOptimalAdjustment(float current, float target, float history[]) {
  float trend = 0;
  for (int i = 1; i < 24; i++) {
    trend += history[i] - history[i-1];
  }
  trend /= 23;

  float prediction = current + trend;
  float adjustment = (target - prediction) * 0.3;

  return current + adjustment;
}

void GrowthOptimizer::updateGrowthStage(GrowthStage stage) {
  if (stage != currentStage) {
    currentStage = stage;
    stageStartTime = millis();
    Serial.println("Growth stage updated to: " + String((int)stage));
  }
}

#endif