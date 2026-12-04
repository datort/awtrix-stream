#pragma once
#include <cstdint>
#include <cstring>
#include <functional>
#include <string>

#define PROGMEM
#define D6 12
#define LOW 0
#define HIGH 1

class String : public std::string {
public:
    using std::string::string;
    String(const std::string& value) : std::string(value) {}
    String substring(size_t start) const { return substr(start); }
    int indexOf(char value) const { return static_cast<int>(find(value)); }
};

namespace fake {
inline uint32_t now = 0;
inline bool restarted = false;
}
inline uint32_t millis() { return fake::now; }
inline void delay(uint32_t duration) { fake::now += duration; }
inline void digitalWrite(int, int) {}
inline struct SerialStub {
    template<class T> void print(const T&) {}
    template<class T> void println(const T&) {}
} Serial;
inline struct EspStub {
    void restart() { fake::restarted = true; }
} ESP;
