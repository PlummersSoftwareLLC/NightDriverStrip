#pragma once

// Host substitutes for the ESP32 clock, memory pools and graphics device.
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <memory>
#include <sys/time.h>
#include <utility>
#include <vector>

#include "crgbw.h"

#define debugV(...)
#define debugW(...)
#define debugE(...)

constexpr int MICROS_PER_SECOND = 1000000;
struct Clock
{
    double CurrentTime() const { return 1777777777.25; }
};
struct Values { Clock AppTime; };
inline Values g_Values;

template<typename T> using allocated_unique_ptr = std::unique_ptr<T>;
inline bool failAllocation = false;
template<typename T> auto make_unique_psram(size_t size)
{
    if (failAllocation)
        throw std::bad_alloc();
    return std::make_unique<T>(size);
}

template<typename T, typename... Args> auto make_shared_psram(Args&&... args)
{
    return std::make_shared<T>(std::forward<Args>(args)...);
}

struct CRGB
{
    uint8_t r, g, b;
    static constexpr uint32_t Black = 0;
    CRGB(uint32_t rgb = 0) : r(rgb >> 16), g(rgb >> 8), b(rgb) {}
};
struct GFXBase
{
    size_t count = 4;
    CRGBW* whites = nullptr;
    std::vector<CRGB> output;
    size_t GetLEDCount() const { return count; }
    void fillLeds(const CRGB* pixels) { output.assign(pixels, pixels + count); }
};
