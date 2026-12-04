#include <Arduino.h>
#include <SPI.h>
#include "ConfigManager.h"
#include "WiFiManagerWrapper.h"
#include "Renderer.h"
#include "Crawler.h"
#include "MqttHandler.h"
#include <arduino-timer.h>
#include <ArduinoJson.h>
#include "Constants.h"


ConfigManager configManager;
WiFiManagerWrapper wifiManagerWrapper;
Crawler crawler;
Renderer& renderer = Renderer::getInstance();
WiFiClient wifiClient;
MqttHandler mqttHandler(wifiClient, renderer, configManager, wifiManagerWrapper);

enum AwtrixApiFormat { AWTRIX_API_V3, AWTRIX_API_NG };

String awtrixApiUrl;
AwtrixApiFormat currentApiFormat = AWTRIX_API_V3;
bool apiFormatConfirmed = false;
unsigned long firstFailureMillis = 0;
bool visualErrorShown = false;

String buildAwtrixApiUrl(AwtrixApiFormat format) {
  const char* path = format == AWTRIX_API_V3 ? AWTRIX_V3_API_PATH : AWTRIX_NG_API_PATH;
  return String("http://") + configManager.getAwtrixHostname() + path;
}

auto timer = timer_create_default();
bool saveConfig = false;

void saveConfigCallback () {
  saveConfig = true;
}

bool blankScreen(void *) {
  renderer.tft.fillScreen(TFT_BLACK);
  return true;
}

bool updateScreen(void *) {
  JsonDocument json;

  if (crawler.crawl(awtrixApiUrl, json, configManager.getAwtrixAuthUser(), configManager.getAwtrixAuthPass())) {
    apiFormatConfirmed = true;
    firstFailureMillis = 0;

    if (visualErrorShown) {
      renderer.tft.fillScreen(TFT_BLACK);
      visualErrorShown = false;
    }

    renderer.drawAwtrixScreen(json);
    timer.in(20, updateScreen);
  } else if (!apiFormatConfirmed && currentApiFormat == AWTRIX_API_V3) {
    Serial.println("Awtrix v3 endpoint failed, trying Awtrix NG endpoint");
    currentApiFormat = AWTRIX_API_NG;
    awtrixApiUrl = buildAwtrixApiUrl(currentApiFormat);
    timer.in(0, updateScreen);
  } else {
    unsigned long now = millis();
    if (firstFailureMillis == 0) firstFailureMillis = now;
    unsigned long elapsed = now - firstFailureMillis;

    if (elapsed >= AWTRIX_ERROR_ALERT_DELAY_MS) {
      firstFailureMillis = 0;
      visualErrorShown = false;
      Serial.println("Crawl failed.");
      renderer.alert("Awtrix: No HTTP response.\nRetrying in 5s", RED);
      timer.in(4800, blankScreen);
      timer.in(5000, updateScreen);
    } else {
      if (elapsed >= AWTRIX_ERROR_HINT_DELAY_MS && !visualErrorShown) {
        visualErrorShown = true;
        renderer.hint("Trying " + String(configManager.getAwtrixHostname()), ORANGE);
      }
      timer.in(AWTRIX_ERROR_RETRY_INTERVAL_MS, updateScreen);
    }
  }

  return true;
}

void setup() {
  Serial.begin(115200);
  Serial.println("AWTRIX STREAM starting");

  renderer.drawBootScreen();
  delay(1000);

  if (!configManager.loadConfig()) {
    Serial.println("Failed to load config, using defaults");
  }

  wifiManagerWrapper.isSetupComplete() ? renderer.addConnectingInfo(wifiManagerWrapper.getSSID()) : renderer.addSetupNote();
  
  wifiManagerWrapper.setupWiFi(AP_NAME, AP_PASSWORD, saveConfigCallback);
  if (saveConfig) {
    configManager.saveConfig(
      wifiManagerWrapper.getCustomHostname().getValue(),
      wifiManagerWrapper.getAwtrixHostname().getValue(),
      wifiManagerWrapper.getAwtrixAuthUser().getValue(),
      wifiManagerWrapper.getAwtrixAuthPass().getValue(),
      wifiManagerWrapper.getMqttBroker().getValue(),
      wifiManagerWrapper.getMqttPort().getValue(),
      wifiManagerWrapper.getMqttUsername().getValue(),
      wifiManagerWrapper.getMqttPassword().getValue(),
      wifiManagerWrapper.getMqttTopic().getValue()
    );
  }

  if (strlen(configManager.getMqttBroker()) > 0) {
    mqttHandler.begin(configManager.getMqttBroker(), atoi(configManager.getMqttPort()));
    mqttHandler.subscribe(configManager.getMqttTopic());
    if (mqttHandler.connect(configManager.getAwtrixHostname())) {
      Serial.println("Connected to MQTT");
      renderer.alert("MQTT connected.\nTopic: " + String(configManager.getMqttTopic()), GREEN);
      delay(2500);
    } else {
      Serial.println("MQTT unavailable, retrying in background");
    }
  } else {
    Serial.println("No MQTT broker configured, skipping MQTT setup");
  }

  currentApiFormat = AWTRIX_API_V3;
  apiFormatConfirmed = false;
  awtrixApiUrl = buildAwtrixApiUrl(currentApiFormat);

  timer.in(100, blankScreen);
  timer.in(200, updateScreen);
}

void loop() {
  wifiManagerWrapper.loop();
  timer.tick();
  mqttHandler.loop();
}
