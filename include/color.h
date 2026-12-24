#pragma once
#include <cstdint>

struct Color {
    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;
    float a = 1.0f;

    static constexpr Color fromFloat(float r, float g, float b, float a = 1.0f) {
        return {r, g, b, a};
    }

    static constexpr Color fromRGB8(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255) {
        return {r / 255.0f, g / 255.0f, b / 255.0f, a / 255.0f};
    }

    static constexpr Color from_hex(uint32_t hex, float a = 1.0f) {
        return {
            ((hex >> 16) & 0xFF) / 255.0f,
            ((hex >> 8) & 0xFF) / 255.0f,
            (hex & 0xFF) / 255.0f,
            a
        };
    }

    constexpr uint8_t r8() const { return static_cast<uint8_t>(r * 255.0f + 0.5f); }
    constexpr uint8_t g8() const { return static_cast<uint8_t>(g * 255.0f + 0.5f); }
    constexpr uint8_t b8() const { return static_cast<uint8_t>(b * 255.0f + 0.5f); }
    constexpr uint8_t a8() const { return static_cast<uint8_t>(a * 255.0f + 0.5f); }
};
