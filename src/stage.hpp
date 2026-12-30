// Solenoid - puts the show on: where every moving thing is, what glows, where the camera stands. It watches the machine and the rules and never touches either.
#pragma once
#include "render.hpp"
#include "rules.hpp"

namespace sol {

struct Pop { V3 at; std::string s; Col c; float size, t, secs; };
class Stage {
public:
    void open(int table, const Mesh* mesh); void touch(const Ev& e, const Sim& sim, const Settings& set); void cue(const Cue& c, const Rules& r, const Settings& set);
    void step(float dt, const Sim& sim, const Rules& r, const Settings& set, const Uni& music); void fill(Renderer& r, const Sim& sim, const Rules& rules, const Settings& set);
    float plunge = 0, act = 1; bool menu = false; float menuTurn = 0, lift = 0; int table() const { return table_; } V3 eye, at; float fov = 34, dim = 1; float drift = 0, aside = 0;        // menu: the camera goes slowly round. aside: how far the table stands to the right of the middle, in inches
    void flash(V3 at, float reach, uint32_t col, float much, float fade = 4); void wave(V2 at, uint32_t col, float speed = 26); void burst(V3 at, int kind, uint32_t col, float much, V2 drift = {});
private:
    struct Light { V3 at; float reach; Col c; float v, goal, fade; }; struct Wave { V2 at; Col c; float t, speed; }; struct Spray { V3 at; Col c; float much, t; int kind; V2 drift; float seed; };
    int table_ = 0; const Mesh* mesh_ = nullptr; float hit_[kParts]{}, sink_[kParts]{}, glow_[kParts]{}; Spring head_, look_[2], sway_, dip_, turn_; std::vector<Light> lights_; std::vector<Wave> waves_; std::vector<Spray> sprays_; std::vector<Pop> pops_; std::array<std::array<float, 4>, 8> ripples_{}; int ripple_ = 0; Col gi_[4]; float focus_ = 16, side_ = kMid, time_ = 0, wake_ = 0, burst_ = 0, kick_ = 0, hour_ = 0, clock_ = 0, cover_ = 0, fold_ = 0, bend_ = 0, spin_ = 0, seed_ = 1; Uni music_{}; std::array<std::array<V3, 12>, kBalls> trail_{}; std::array<int, kBalls> trails_{}; uint32_t ids_[kBalls]{}; V3 eyeAt_{0, 0, 0}, ballAt_{kMid, 14, 0.5f}; bool fresh_ = true;
};

} // namespace sol
