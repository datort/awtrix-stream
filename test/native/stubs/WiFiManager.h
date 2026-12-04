#pragma once
#include "WiFiClient.h"

namespace fake {
struct WiFiManagerState {
    bool autoConnectResult = true;
    bool restorePersistent = true;
    int resetCalls = 0;
};
inline WiFiManagerState manager;
}

class WiFiManagerParameter {
public:
    explicit WiFiManagerParameter(const char*) {}
    WiFiManagerParameter(const char*, const char*, const char* value, int, const char* = "")
        : value(value) {}
    const char* getValue() const { return value.c_str(); }
private:
    String value;
};

class WiFiManager {
public:
    void addParameter(WiFiManagerParameter*) {}
    void setClass(const char*) {}
    void setScanDispPerc(bool) {}
    void setSaveConfigCallback(std::function<void()>) {}
    void setWiFiAutoReconnect(bool enabled) { fake::wifi.autoReconnect = enabled; }
    void setRestorePersistent(bool enabled) { fake::manager.restorePersistent = enabled; }
    bool autoConnect(const char*, const char*) { return fake::manager.autoConnectResult; }
    bool getWiFiIsSaved() const { return true; }
    String getWiFiSSID() const { return "test-network"; }
    void resetSettings() { ++fake::manager.resetCalls; }
};
