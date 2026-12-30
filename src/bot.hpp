// Solenoid - a player made of arithmetic: it imagines pressing the button now, looks a second ahead, and decides. It tests the tables and plays them behind the menu.
#pragma once
#include "sim.hpp"
#include <map>

namespace sol {

struct Bot {
    std::vector<float> worth; float slip = 0.006f; Rng rng{7}; float up[2]{}, wait[2]{}; float tired = 0; Sim dream;        // worth: how much it wants each part; slip: how late or early its hand is, in seconds
    void want(const Table& t, const std::map<std::string, float>& w) { worth.assign(t.parts.size(), 0); for (size_t i = 0; i < t.parts.size(); ++i) { const Part& p = t.parts[i]; float v = p.kind == Kind::Made ? 8 : p.kind == Kind::Hole ? 7 : p.kind == Kind::Drop ? 5 : p.kind == Kind::Target ? 3 : p.kind == Kind::Body ? 5 : p.kind == Kind::Lane ? 1.5f : p.kind == Kind::Spinner ? 0.3f : 0; if (p.tag.find(" out") != std::string::npos) v = -9; if (p.tag.find(" in") != std::string::npos) v = 1; auto it = w.find(p.tag); if (it != w.end()) v = it->second; worth[i] = v; } }
    // How good is it to press this button right now?
    float look(const Sim& s, int side, float sec) { dream.table = s.table; dream.s = s.s; dream.events.clear(); dream.button(side, true); float v = 0, k = 1; for (float t = 0; t < sec; t += 0.05f) { dream.run(0.05f); if (t > 0.15f) dream.button(side, false); for (const Ev& e : dream.events) { if (e.kind == Kind::Drain) v -= 14; else if (e.part >= 0 && e.kind != Kind::Wall && e.kind != Kind::Flip && e.kind != Kind::Enter) { v += worth[(size_t)e.part] * k; if (worth[(size_t)e.part] > 2) k *= 0.5f; } } dream.events.clear(); } return v; }
    void play(Sim& s, float dt) {
        for (int side = 0; side < 2; ++side) {
            if (up[side] > 0) { up[side] -= dt; if (up[side] <= 0) { s.button(side, false); wait[side] = 0.05f; } continue; } if (wait[side] > 0) { wait[side] -= dt; continue; } bool near = false, last = false;
            for (size_t k = 0; k < s.table->flips.size(); ++k) { const FlipDef& f = s.table->flips[k]; if (f.button != side) continue; for (const Ball& b : s.s.ball) { if (b.where != At::Field || b.layer != f.layer || b.z > 1 + (b.layer ? 3 : 0)) continue; const V2 w = b.p - f.at; const V2 ax{std::cos(f.rest), std::sin(f.rest)}; const float x = dot(w, ax), y = std::abs(ax.x * w.y - ax.y * w.x); if (x < 0.1f || x > f.len + 0.9f || y > 1.9f || b.v.y > 40 || w.y < -2.2f) continue; near = true; if (x > f.len * 0.86f || w.y < -0.6f) last = true; } }
            if (!near) continue; const float v = look(s, side, 1.1f); if (v > 5.5f || (last && v > -13) || (last && rng.below(3) == 0)) { wait[side] = std::abs(rng.range(-slip, slip)); if (wait[side] < 0.003f || true) { s.button(side, true); up[side] = 0.17f; } }
        }
    }
};

} // namespace sol
