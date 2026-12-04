#pragma once
#include "Arduino.h"

// Message parsing is outside these reconnect tests; compile the existing handlers.
struct JsonValueStub {
    template<class T> bool is() const { return false; }
    operator const char*() const { return ""; }
    bool operator==(bool) const { return false; }
};
struct JsonDocument {
    JsonValueStub operator[](const char*) { return {}; }
};
struct DeserializationError {
    explicit operator bool() const { return false; }
    const char* c_str() const { return ""; }
};
inline DeserializationError deserializeJson(JsonDocument&, const String&) { return {}; }
