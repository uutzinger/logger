// Minimal Arduino stand-in so logger.cpp can be built and tested on a host PC.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

class __FlashStringHelper;
#define F(x) (reinterpret_cast<const __FlashStringHelper*>(x))

class Print {
public:
    virtual ~Print() {}
    virtual size_t write(const uint8_t* buffer, size_t size) = 0;
};

extern Print& Serial;
