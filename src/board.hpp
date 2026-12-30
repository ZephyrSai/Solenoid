// Solenoid - the dot display: 160 by 40 coloured dots, drawn thirty times a second. It shows the score, what has just been done, and the bonus being counted.
#pragma once
#include "rules.hpp"
#include <unordered_map>

namespace sol {

struct Best { char name[4] = {0, 0, 0, 0}; int64_t score = 0; };
struct Look { bool attract = false; float plunge = 0; double beat = 0; float pulse = 0; bool moving = true; const Best* best = nullptr; const char* how = ""; };      // attract: nobody is playing, so it shows the table and its records
class Board {
public:
    static constexpr int W = 160, H = 40; Board(); ~Board(); bool step(float dt, const Rules& r, const Look& l); const uint32_t* px() const { return out_; }        // step: true when there is a new picture
    static void small(uint8_t* to, int w, int h, int x, int y, const std::string& s); static int smallWidth(const std::string& s);        // letters seven dots high
    struct Shape { int w = 0, h = 0, x = 0, y = 0; float adv = 0; std::vector<uint8_t> a; }; const Shape& shape(int size, char c);        // one tall letter
private:
    float wide(int size, const std::string& s); void write(int size, float x, float y, const std::string& s, Col c, float k, float align = 0.5f); void tiny(float x, float y, const std::string& s, Col c, float k, float align = 0); int fit(const std::string& s, float w, std::initializer_list<int> sizes);
    void dot(int x, int y, Col c, float k) { if (x < 0 || y < 0 || x >= W || y >= H) return; float* p = px_ + (y * W + x) * 3; p[0] += c.r * k; p[1] += c.g * k; p[2] += c.b * k; } void shade(int x, int y, float k) { if (x < 0 || y < 0 || x >= W || y >= H) return; float* p = px_ + (y * W + x) * 3; p[0] *= k; p[1] *= k; p[2] *= k; }
    void scene(const Rules& r, const Look& l, float k); void rays(Col a, Col b, float k); void rings(Col c, float k); void balls(Col c, float k, float t); void bars(Col c, float k); void eyes(Col c, float open, float k); void gear(float x, float y, float r, int teeth, float turn, Col c, float k); void message(const Msg& m, const Rules& r, const Look& l); void score(const Rules& r, const Look& l); void attract(const Rules& r, const Look& l); void bar(int x, int y, int w, int h, float v, Col c);
    float px_[W * H * 3]{}; uint32_t out_[W * H]{}; float time_ = 0, wait_ = 0, page_ = 0; double shown_ = 0; void* font_[4]{}; std::unordered_map<int, Shape> shapes_;
};

} // namespace sol
