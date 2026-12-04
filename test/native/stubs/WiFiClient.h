#pragma once
#include "Arduino.h"

constexpr int WL_CONNECTED = 3;
constexpr int WL_DISCONNECTED = 6;
constexpr int WIFI_OFF = 0;
constexpr int WIFI_STA = 1;
constexpr int WIFI_AP = 2;

namespace fake {
struct WiFiState {
    int status = WL_CONNECTED;
    int mode = WIFI_STA;
    int reconnectCalls = 0;
    bool reconnectResult = true;
    bool persistent = true;
    bool autoReconnect = false;
};
inline WiFiState wifi;
}

inline struct WiFiStub {
    int status() const { return fake::wifi.status; }
    int getMode() const { return fake::wifi.mode; }
    bool reconnect() {
        ++fake::wifi.reconnectCalls;
        return fake::wifi.reconnectResult;
    }
    void persistent(bool enabled) { fake::wifi.persistent = enabled; }
} WiFi;

class WiFiClient {
public:
    bool socketConnected = false;
    int stopCalls = 0;
    void stop() { socketConnected = false; ++stopCalls; }
};
