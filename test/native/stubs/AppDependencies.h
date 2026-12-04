#pragma once
#include "ArduinoJson.h"

// Substitute unrelated display/storage dependencies while compiling the real handlers.
#define RENDERER_H
class Renderer {
public:
    struct Display {
        void fillScreen(int) {}
        void writecommand(int) {}
    } tft;
    void alert(String, uint32_t) {}
};

#define CONFIG_MANAGER_H
class ConfigManager {
public:
    String username;
    String password;
    const char* getMqttUsername() { return username.c_str(); }
    const char* getMqttPassword() { return password.c_str(); }
    void resetConfig() {}
    void updateSetting(const char*, const char*) {}
};
