// Solenoid - shared maths, random numbers, colours and settings.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace sol {

constexpr float kPi = 3.14159265358979f, kTau = 6.28318530717959f;
inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
inline float sat(float v) { return clampf(v, 0.f, 1.f); }
inline float mix(float a, float b, float t) { return a + (b - a) * t; }
inline float smooth(float t) { t = sat(t); return t * t * (3.f - 2.f * t); }
inline float approach(float cur, float target, float rate, float dt) { return target + (cur - target) * std::exp(-rate * dt); }      // the same at any frame rate

struct V2 { float x = 0, y = 0; };
inline V2 operator+(V2 a, V2 b) { return {a.x + b.x, a.y + b.y}; }
inline V2 operator-(V2 a, V2 b) { return {a.x - b.x, a.y - b.y}; }
inline V2 operator*(V2 a, float s) { return {a.x * s, a.y * s}; }
inline V2 polar(float a, float r) { return {std::cos(a) * r, std::sin(a) * r}; }

struct Col {
    float r = 0, g = 0, b = 0, a = 1;
    Col scaled(float s) const { return {r * s, g * s, b * s, a}; }
    Col alpha(float v) const { return {r, g, b, v}; }
};
inline Col mixc(Col a, Col b, float t) { return {mix(a.r, b.r, t), mix(a.g, b.g, t), mix(a.b, b.b, t), mix(a.a, b.a, t)}; }
inline float lin(float v) { return v <= 0.04045f ? v / 12.92f : std::pow((v + 0.055f) / 1.055f, 2.4f); }
inline Col hexc(uint32_t v) { return {((v >> 16) & 255) / 255.f, ((v >> 8) & 255) / 255.f, (v & 255) / 255.f, 1}; }
inline Col light(uint32_t v) { Col c = hexc(v); return {lin(c.r), lin(c.g), lin(c.b), 1}; }        // the same colour as an amount of light

// A weight on a spring: everything that leans, dips or bounces uses one.
struct Spring {
    float x = 0, v = 0;
    void step(float goal, float stiff, float damp, float dt) { for (int n = std::max(1, (int)std::ceil(dt / 0.004f)), i = 0; i < n; ++i) { const float h = dt / n; v += ((goal - x) * stiff - v * damp) * h; x += v * h; } }
};

// Small, fast, repeatable random numbers (xoshiro128++ seeded with splitmix64).
struct Rng {
    uint32_t s[4]{1, 2, 3, 4};
    Rng() { reseed(1); }
    explicit Rng(uint64_t seed) { reseed(seed); }
    void reseed(uint64_t seed) {
        for (int i = 0; i < 4; i += 2) { uint64_t z = (seed += 0x9E3779B97F4A7C15ull); z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull; z = (z ^ (z >> 27)) * 0x94D049BB133111EBull; z ^= z >> 31; s[i] = (uint32_t)z; s[i + 1] = (uint32_t)(z >> 32); }
    }
    static uint32_t rotl(uint32_t x, int k) { return (x << k) | (x >> (32 - k)); }
    uint32_t next() { uint32_t r = rotl(s[0] + s[3], 7) + s[0], t = s[1] << 9; s[2] ^= s[0]; s[3] ^= s[1]; s[1] ^= s[2]; s[0] ^= s[3]; s[2] ^= t; s[3] = rotl(s[3], 11); return r; }
    float real() { return (next() >> 8) * (1.f / 16777216.f); }
    float range(float a, float b) { return a + (b - a) * real(); }
    int below(int n) { return (int)(((uint64_t)next() * (uint64_t)n) >> 32); }
};

struct V3 { float x = 0, y = 0, z = 0; };
inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 operator*(V3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(V2 a, V2 b) { return a.x * b.x + a.y * b.y; }
inline float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline float len(V2 a) { return std::sqrt(a.x * a.x + a.y * a.y); }
inline float len(V3 a) { return std::sqrt(dot(a, a)); }
inline V2 unit(V2 a) { const float l = len(a); return l > 1e-9f ? a * (1 / l) : V2{0, 1}; }
inline V3 unit(V3 a) { const float l = len(a); return l > 1e-9f ? a * (1 / l) : V3{0, 0, 1}; }
inline V2 left(V2 a) { return {-a.y, a.x}; }                  // a quarter turn to the left
inline V3 cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline constexpr float rad(float deg) { return deg * kPi / 180; }

struct Settings {
    int difficulty = 1, balls = 0, camera = 0, swap = 0, fps = 0, scale = 0;            // Relaxed, Normal, Fierce | three or five | Follow, Whole table, Player's eye, Above | which controller buttons change places
    bool rumble = true, hints = true, inTime = true, calls = true;                      // calls: the notes a shot plays with the song
    bool pulse = true, glow = true, mirror = true, shadows = true, world = true, bursts = true, shows = true, shake = true, split = true, hdr = true, smoothing = true, stats = false, welcomed = false;
    float music = 0.7f, sounds = 0.8f;
};

} // namespace sol
