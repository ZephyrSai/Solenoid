// Solenoid - puts a table together. Every wall is said once, and is both what the ball touches and what is drawn.
#pragma once
#include "sim.hpp"

namespace sol {

constexpr float kMid = 9.35f, kRight = 18.7f;                    // the middle between the flippers, and the wall before the shooter lane
inline V2 flip(V2 a) { return {kRight - a.x, a.y}; }
std::vector<V2> round(V2 mid, float r, float a0, float a1);      // points on an arc, angles in degrees
std::vector<V3> curve(const std::vector<V3>& through, float step = 0.3f);

struct Build {
    Table t; int layer = 0;
    int part(Kind k, V2 at, V2 dir, float size, float power, std::string tag);
    void wall(const std::vector<V2>& p, Mat m = Mat::Steel, float top = 1.5f, int look = 0, int part = -1);
    void arc(V2 mid, float r, float a0, float a1, Mat m = Mat::Steel, float top = 1.5f, int look = 0);
    void guide(const std::vector<V2>& p, float thick = 0.16f);                       // a steel rail with two sides and round ends
    void post(V2 at, float r = 0.28f, Mat m = Mat::Post, int look = 2);              // a post with its rubber
    void band(const std::vector<V2>& posts, float r = 0.26f);                        // a rubber band round some posts, given turning left
    int sling(V2 a, V2 b, float power, std::string tag); int bumper(V2 at, float power, std::string tag); int target(V2 at, V2 face, std::string tag, float wide = 1.05f); int drop(V2 at, V2 face, std::string tag, float wide = 1.2f); int body(V2 a, V2 b, std::string tag);
    int lane(V2 at, std::string tag, V2 dir = {0, 1}, float half = 0.75f); int button(V2 at, std::string tag, float r = 0.55f); int spinner(V2 at, V2 dir, float half, std::string tag); int hole(V2 at, float r, float fastest, std::string tag, V2 kick); int gate(V2 a, V2 b, std::string tag, Mat m = Mat::Steel); int block(V2 a, V2 b, std::string tag);
    int ramp(const std::vector<V3>& mid, float half, std::string tag, int next, float cap = 1.2f); int rail(const std::vector<V3>& mid, std::string tag = "");
    void lamp(std::string tag, V2 at, Cut c, float size, uint32_t col, float turn = 0, std::string text = "") { t.lamps.push_back({at, size, turn, c, col, std::move(text), layer, std::move(tag)}); }
    void marks(const char* lanes, const char* sides, uint32_t laneCol, uint32_t sideCol, V2 mid, float ring, float size); void arrow(int shot, V2 at, float deg, uint32_t col, const char* more = "") { lamp("arrow " + std::to_string(shot) + more, at, Cut::Arrow, 0.62f, col, rad(deg)); } void three(const char* tag, V2 a, V2 b, V2 c, Cut cut, float size, uint32_t col) { const V2 q[3] = {a, b, c}; for (int i = 0; i < 3; ++i) lamp(std::string(tag) + " " + std::to_string(i + 1), q[i], cut, size, col); }
    void plate(const std::vector<V2>& p, uint32_t col, float z = 1.55f) { t.plates.push_back({p, z, col, layer}); }
    void shell(); void shoulder(int side, float y, float in); void bottom(float outLeft = 0, float outRight = 0);                // the case with its arch and shooter lane | flippers, slingshots, inlanes and outlanes. outLeft, outRight: how much tighter the outlanes are
};

} // namespace sol
