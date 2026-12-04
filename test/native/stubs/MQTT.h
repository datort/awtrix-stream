#pragma once
#include "WiFiClient.h"
#include <vector>

namespace fake {
struct MqttState {
    bool connectResult = true;
    bool connected = false;
    bool dropDuringLoop = false;
    int connectCalls = 0;
    int loopCalls = 0;
    String clientId;
    String username;
    String password;
    std::vector<String> subscriptions;
    std::function<void(String&, String&)> onMessage;
};
inline MqttState mqtt;
}

class MQTTClient {
public:
    void begin(const char*, int, WiFiClient& transport) { client = &transport; }
    bool connect(const char* clientId, const char* username = "", const char* password = "") {
        ++fake::mqtt.connectCalls;
        fake::mqtt.clientId = clientId;
        fake::mqtt.username = username;
        fake::mqtt.password = password;
        fake::mqtt.connected = fake::mqtt.connectResult;
        client->socketConnected = fake::mqtt.connectResult;
        return fake::mqtt.connected;
    }
    bool connected() const {
        return client && client->socketConnected && fake::mqtt.connected;
    }
    bool subscribe(const String& topic) {
        if (!connected()) return false;
        fake::mqtt.subscriptions.push_back(topic);
        return true;
    }
    void onMessage(std::function<void(String&, String&)> callback) {
        fake::mqtt.onMessage = callback;
    }
    bool loop() {
        ++fake::mqtt.loopCalls;
        if (fake::mqtt.dropDuringLoop) {
            fake::mqtt.connected = false;
            fake::mqtt.dropDuringLoop = false;
        }
        return connected();
    }
private:
    WiFiClient* client = nullptr;
};
