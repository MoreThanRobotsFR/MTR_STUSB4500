#ifndef ARDUINO_H
#define ARDUINO_H

#include <cstdint>
#include <cstddef>
#include <cstdio>

#define HEX 16
#define DEC 10

struct FakeSerial {
    void begin(unsigned long) {}
    void print(const char*) {}
    void println(uint8_t, int = DEC) {}
    void println(const char*) {}
};

inline FakeSerial Serial;

inline void delay(unsigned long) {}

#endif // ARDUINO_H
