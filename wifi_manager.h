#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>
#include <ArduinoOTA.h>

class WiFiManager {
private:
  Preferences preferences;
  WebServer* server;
  DNSServer* dnsServer;
  bool apMode = false;
  String ssid;
  String password;

  const char* apSSID = "HydroBuddy-Setup";
  const char* apPassword = "hydroponics123";

public:
  WiFiManager();
  void begin();
  bool connect();
  void startConfigPortal();
  void handleConfigPortal();
  bool isConnected();
  void setupOTA();
  String getLocalIP();
  void reconnect();
};

WiFiManager::WiFiManager() {
  server = new WebServer(80);
  dnsServer = new DNSServer();
}

void WiFiManager::begin() {
  preferences.begin("wifi", false);
  ssid = preferences.getString("ssid", "");
  password = preferences.getString("password", "");

  if (ssid.length() == 0) {
    Serial.println("No WiFi credentials found, starting config portal");
    startConfigPortal();
  } else {
    if (!connect()) {
      Serial.println("Failed to connect, starting config portal");
      startConfigPortal();
    }
  }
}

bool WiFiManager::connect() {
  if (ssid.length() == 0) return false;

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid.c_str(), password.c_str());

  Serial.print("Connecting to " + ssid);

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println();
    Serial.println("WiFi connected successfully");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
    setupOTA();
    return true;
  } else {
    Serial.println();
    Serial.println("WiFi connection failed");
    return false;
  }
}

void WiFiManager::startConfigPortal() {
  apMode = true;
  WiFi.mode(WIFI_AP);
  WiFi.softAP(apSSID, apPassword);

  Serial.println("Config portal started");
  Serial.print("AP IP address: ");
  Serial.println(WiFi.softAPIP());
  Serial.println("Connect to 'HydroBuddy-Setup' network");
  Serial.println("Password: hydroponics123");

  dnsServer->start(53, "*", WiFi.softAPIP());

  server->on("/", [this]() {
    String html = R"(
<!DOCTYPE html>
<html>
<head>
    <title>HydroBuddy WiFi Setup</title>
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <style>
        body { font-family: Arial; margin: 40px; background: #f0f0f0; }
        .container { max-width: 400px; margin: 0 auto; background: white; padding: 30px; border-radius: 10px; }
        h1 { color: #2c5530; text-align: center; }
        .form-group { margin: 15px 0; }
        label { display: block; margin-bottom: 5px; font-weight: bold; }
        input[type="text"], input[type="password"] { width: 100%; padding: 10px; border: 1px solid #ddd; border-radius: 5px; }
        .btn { background: #4CAF50; color: white; padding: 12px 20px; border: none; border-radius: 5px; cursor: pointer; width: 100%; font-size: 16px; }
        .btn:hover { background: #45a049; }
        .network-list { margin: 20px 0; }
        .network { padding: 10px; background: #f9f9f9; margin: 5px 0; border-radius: 5px; cursor: pointer; }
        .network:hover { background: #e9e9e9; }
    </style>
</head>
<body>
    <div class="container">
        <h1>🌱 HydroBuddy WiFi Setup</h1>
        <form action="/save" method="post">
            <div class="form-group">
                <label for="ssid">WiFi Network:</label>
                <input type="text" id="ssid" name="ssid" required>
            </div>
            <div class="form-group">
                <label for="password">Password:</label>
                <input type="password" id="password" name="password">
            </div>
            <button type="submit" class="btn">Save & Connect</button>
        </form>

        <div class="network-list" id="networks">
            <h3>Available Networks:</h3>
            <div id="scan-results">Scanning...</div>
        </div>
    </div>

    <script>
        function selectNetwork(ssid) {
            document.getElementById('ssid').value = ssid;
        }

        function scanNetworks() {
            fetch('/scan')
                .then(response => response.json())
                .then(networks => {
                    const container = document.getElementById('scan-results');
                    container.innerHTML = '';
                    networks.forEach(network => {
                        const div = document.createElement('div');
                        div.className = 'network';
                        div.innerHTML = `${network.ssid} (${network.rssi} dBm)`;
                        div.onclick = () => selectNetwork(network.ssid);
                        container.appendChild(div);
                    });
                });
        }

        setTimeout(scanNetworks, 1000);
    </script>
</body>
</html>
    )";
    server->send(200, "text/html", html);
  });

  server->on("/scan", [this]() {
    int n = WiFi.scanNetworks();
    String json = "[";
    for (int i = 0; i < n; i++) {
      if (i > 0) json += ",";
      json += "{\"ssid\":\"" + WiFi.SSID(i) + "\",\"rssi\":" + String(WiFi.RSSI(i)) + "}";
    }
    json += "]";
    server->send(200, "application/json", json);
  });

  server->on("/save", HTTP_POST, [this]() {
    ssid = server->arg("ssid");
    password = server->arg("password");

    preferences.putString("ssid", ssid);
    preferences.putString("password", password);

    server->send(200, "text/html",
      "<html><body><h1>Saved! Restarting...</h1><script>setTimeout(function(){window.location='http://192.168.4.1';}, 3000);</script></body></html>");

    delay(1000);
    ESP.restart();
  });

  server->begin();
}

void WiFiManager::handleConfigPortal() {
  if (apMode) {
    dnsServer->processNextRequest();
    server->handleClient();
  }
}

bool WiFiManager::isConnected() {
  return WiFi.status() == WL_CONNECTED && !apMode;
}

void WiFiManager::setupOTA() {
  ArduinoOTA.setHostname("hydrobuddy");
  ArduinoOTA.setPassword("hydroponics123");

  ArduinoOTA.onStart([]() {
    String type;
    if (ArduinoOTA.getCommand() == U_FLASH) {
      type = "sketch";
    } else {
      type = "filesystem";
    }
    Serial.println("Start updating " + type);
  });

  ArduinoOTA.onEnd([]() {
    Serial.println("\nEnd");
  });

  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    Serial.printf("Progress: %u%%\r", (progress / (total / 100)));
  });

  ArduinoOTA.onError([](ota_error_t error) {
    Serial.printf("Error[%u]: ", error);
    if (error == OTA_AUTH_ERROR) {
      Serial.println("Auth Failed");
    } else if (error == OTA_BEGIN_ERROR) {
      Serial.println("Begin Failed");
    } else if (error == OTA_CONNECT_ERROR) {
      Serial.println("Connect Failed");
    } else if (error == OTA_RECEIVE_ERROR) {
      Serial.println("Receive Failed");
    } else if (error == OTA_END_ERROR) {
      Serial.println("End Failed");
    }
  });

  ArduinoOTA.begin();
  Serial.println("OTA Ready");
}

String WiFiManager::getLocalIP() {
  if (isConnected()) {
    return WiFi.localIP().toString();
  }
  return WiFi.softAPIP().toString();
}

void WiFiManager::reconnect() {
  if (WiFi.status() != WL_CONNECTED && ssid.length() > 0) {
    Serial.println("Attempting to reconnect to WiFi...");
    WiFi.disconnect();
    delay(1000);
    WiFi.begin(ssid.c_str(), password.c_str());

    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 10) {
      delay(500);
      Serial.print(".");
      attempts++;
    }

    if (WiFi.status() == WL_CONNECTED) {
      Serial.println("\nReconnected to WiFi");
    } else {
      Serial.println("\nFailed to reconnect");
    }
  }
}

#endif