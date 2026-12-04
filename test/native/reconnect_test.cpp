#include "WiFiManagerWrapper.h"
#include "MqttHandler.h"
#include <iostream>
#include <stdexcept>

#define CHECK(condition) do { \
    if (!(condition)) throw std::runtime_error(std::string(__func__) + ":" + std::to_string(__LINE__) + " " #condition); \
} while (false)

void reset() {
    fake::now = 0;
    fake::restarted = false;
    fake::wifi = {};
    fake::manager = {};
    fake::mqtt = {};
}

void wifi_setup_and_retry_spacing() {
    WiFiManagerWrapper wifi;
    fake::wifi.status = WL_DISCONNECTED;
    fake::now = 60000;
    wifi.loop();
    CHECK(fake::wifi.reconnectCalls == 0);
    wifi.setupWiFi("setup", "password", [] {});
    CHECK(fake::wifi.autoReconnect);
    CHECK(!fake::wifi.persistent);
    CHECK(!fake::manager.restorePersistent);
    fake::now += 29999;
    wifi.loop();
    CHECK(fake::wifi.reconnectCalls == 0);
    ++fake::now;
    wifi.loop();
    CHECK(fake::wifi.reconnectCalls == 1);
    fake::wifi.reconnectResult = false;
    for (int i = 0; i < 100; ++i) wifi.loop();
    CHECK(fake::wifi.reconnectCalls == 1);
    fake::now += 30000;
    wifi.loop();
    CHECK(fake::wifi.reconnectCalls == 2);
}

void wifi_recovery_resets_grace_period() {
    WiFiManagerWrapper wifi;
    wifi.setupWiFi("setup", "password", [] {});
    fake::wifi.status = WL_DISCONNECTED;
    fake::now = 20000;
    wifi.loop();
    fake::wifi.status = WL_CONNECTED;
    fake::now = 25000;
    wifi.loop();
    fake::wifi.status = WL_DISCONNECTED;
    fake::now = 54999;
    wifi.loop();
    CHECK(fake::wifi.reconnectCalls == 0);
    fake::now = 55000;
    wifi.loop();
    CHECK(fake::wifi.reconnectCalls == 1);
}

void wifi_intentional_shutdown_and_erase() {
    WiFiManagerWrapper wifi;
    wifi.setupWiFi("setup", "password", [] {});
    fake::wifi.status = WL_DISCONNECTED;
    for (int mode : {WIFI_OFF, WIFI_AP}) {
        fake::wifi.mode = mode;
        fake::now += 60000;
        wifi.loop();
        CHECK(fake::wifi.reconnectCalls == 0);
    }
    fake::wifi.mode = WIFI_STA;
    wifi.eraseConfig();
    fake::now += 60000;
    wifi.loop();
    CHECK(fake::manager.resetCalls == 1);
    CHECK(fake::wifi.reconnectCalls == 0);
}

void wifi_failed_setup_never_enables_retries() {
    WiFiManagerWrapper wifi;
    fake::manager.autoConnectResult = false;
    wifi.setupWiFi("setup", "password", [] {});
    CHECK(fake::restarted);
    fake::wifi.status = WL_DISCONNECTED;
    fake::now += 60000;
    wifi.loop();
    CHECK(fake::wifi.reconnectCalls == 0);
}

void wifi_millis_rollover() {
    WiFiManagerWrapper wifi;
    fake::now = UINT32_MAX - 10000;
    wifi.setupWiFi("setup", "password", [] {});
    fake::wifi.status = WL_DISCONNECTED;
    fake::now += 29999;
    wifi.loop();
    CHECK(fake::wifi.reconnectCalls == 0);
    ++fake::now;
    wifi.loop();
    CHECK(fake::wifi.reconnectCalls == 1);
}

struct MqttFixture {
    WiFiClient client;
    Renderer renderer;
    ConfigManager config;
    WiFiManagerWrapper wifi;
    MqttHandler handler{client, renderer, config, wifi};

    void start() {
        CHECK(handler.begin("broker", 1883));
        handler.subscribe("awtrixstream");
        handler.connect("awtrix-host");
    }
};

void mqtt_disabled_does_not_attempt_network() {
    MqttFixture fixture;
    fake::now = 60000;
    fixture.handler.loop();
    CHECK(fake::mqtt.connectCalls == 0);
    CHECK(fake::mqtt.loopCalls == 0);
    CHECK(!fixture.handler.begin("", 1883));
    fixture.handler.loop();
    CHECK(fake::mqtt.connectCalls == 0);
}

void mqtt_healthy_connection_and_subscription() {
    MqttFixture fixture;
    fixture.start();
    CHECK(fake::mqtt.subscriptions.size() == 1);
    CHECK(fake::mqtt.subscriptions.back() == "awtrixstream/#");
    CHECK(static_cast<bool>(fake::mqtt.onMessage));
    fake::now = 60000;
    fixture.handler.loop();
    CHECK(fake::mqtt.connectCalls == 1);
    CHECK(fake::mqtt.loopCalls == 1);
    fixture.handler.subscribe("changed-topic");
    CHECK(fake::mqtt.subscriptions.back() == "changed-topic/#");
}

void mqtt_offline_at_start_retries_without_busy_loop() {
    MqttFixture fixture;
    fake::mqtt.connectResult = false;
    fixture.start();
    CHECK(fake::mqtt.connectCalls == 1);
    CHECK(fake::mqtt.subscriptions.empty());
    fake::now = 4999;
    fixture.handler.loop();
    CHECK(fake::mqtt.connectCalls == 1);
    ++fake::now;
    fixture.handler.loop();
    CHECK(fake::mqtt.connectCalls == 2);
    for (int i = 0; i < 100; ++i) fixture.handler.loop();
    CHECK(fake::mqtt.connectCalls == 2);
    fake::mqtt.connectResult = true;
    fake::now += 5000;
    fixture.handler.loop();
    CHECK(fake::mqtt.connectCalls == 3);
    CHECK(fake::mqtt.subscriptions.back() == "awtrixstream/#");
}

void mqtt_wifi_outage_closes_socket_and_restores_session() {
    MqttFixture fixture;
    fixture.config.username = "user";
    fixture.config.password = "password";
    fixture.start();
    fake::wifi.status = WL_DISCONNECTED;
    fake::now = 60000;
    fixture.handler.loop();
    CHECK(!fixture.client.socketConnected);
    CHECK(fixture.client.stopCalls == 1);
    CHECK(fake::mqtt.connectCalls == 1);
    CHECK(fake::mqtt.loopCalls == 0);
    fake::wifi.status = WL_CONNECTED;
    fixture.handler.loop();
    CHECK(fake::mqtt.connectCalls == 2);
    CHECK(fake::mqtt.clientId == "awtrix-host");
    CHECK(fake::mqtt.username == "user");
    CHECK(fake::mqtt.password == "password");
    CHECK(fake::mqtt.subscriptions.size() == 2);
    CHECK(fake::mqtt.subscriptions.back() == "awtrixstream/#");
}

void mqtt_broker_disconnect_during_loop_recovers() {
    MqttFixture fixture;
    fixture.start();
    fake::mqtt.dropDuringLoop = true;
    fake::now = 6000;
    fixture.handler.loop();
    CHECK(fake::mqtt.connectCalls == 2);
    CHECK(fake::mqtt.subscriptions.size() == 2);
}

void mqtt_millis_rollover() {
    MqttFixture fixture;
    fake::now = UINT32_MAX - 1000;
    fake::mqtt.connectResult = false;
    fixture.start();
    fake::now += 4999;
    fixture.handler.loop();
    CHECK(fake::mqtt.connectCalls == 1);
    ++fake::now;
    fixture.handler.loop();
    CHECK(fake::mqtt.connectCalls == 2);
}

int main() {
    const std::pair<const char*, void(*)()> tests[] = {
        {"WiFi setup and retry spacing", wifi_setup_and_retry_spacing},
        {"WiFi recovery resets grace period", wifi_recovery_resets_grace_period},
        {"WiFi intentional shutdown and erase", wifi_intentional_shutdown_and_erase},
        {"WiFi failed setup", wifi_failed_setup_never_enables_retries},
        {"WiFi millis rollover", wifi_millis_rollover},
        {"MQTT disabled", mqtt_disabled_does_not_attempt_network},
        {"MQTT healthy connection and subscription", mqtt_healthy_connection_and_subscription},
        {"MQTT broker offline at startup", mqtt_offline_at_start_retries_without_busy_loop},
        {"MQTT WiFi outage and session restoration", mqtt_wifi_outage_closes_socket_and_restores_session},
        {"MQTT broker disconnect during loop", mqtt_broker_disconnect_during_loop_recovers},
        {"MQTT millis rollover", mqtt_millis_rollover},
    };
    for (const auto& test : tests) {
        reset();
        try {
            test.second();
            std::cout << "PASS " << test.first << '\n';
        } catch (const std::exception& error) {
            std::cerr << "FAIL " << test.first << ": " << error.what() << '\n';
            return 1;
        }
    }
}
