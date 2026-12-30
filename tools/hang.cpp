// Finds where a ball hangs: writes its place whenever nothing has happened for six seconds.   usage: hang <table> <minutes> <seed>
#include "../src/bot.hpp"
#include "../src/tables.hpp"
#include <cstdio>
using namespace sol;
int main(int argc, char** argv) {
    const int which = atoi(argv[1]); const Table t = which == 0 ? leviathan() : which == 1 ? totality() : watch(); Rng rng((uint64_t)atoi(argv[3])); Sim s; s.open(t); Bot bot; bot.want(t, {}); const float dt = 1 / 120.f; float quiet = 0, plungeAt = 0; int told = 0; std::vector<std::string> trail;
    for (float now = 0; now < atof(argv[2]) * 60 && told < 8; now += dt) {
        if (s.count() == 0) { s.add(t.shooter); plungeAt = now + 0.3f; trail.clear(); } if (plungeAt > 0 && now > plungeAt) { s.launch(52 + (float)rng.below(100)); plungeAt = 0; } if (plungeAt == 0 && s.inShooter() && quiet > 1) plungeAt = now + 0.1f; bot.play(s, dt); const V2 was = s.s.ball[0].p; const float wz = s.s.ball[0].z; const int wl = s.s.ball[0].layer; s.run(dt);
        for (int i = 0; i < kBalls; ++i) { Ball& b = s.s.ball[i]; if (b.where == At::Held && b.rest > 0.5f) { const V2 k = t.parts[(size_t)b.on].kick; s.eject(i, k); } }
        bool any = false; for (const Ev& e : s.events) { if (e.kind == Kind::None) { ++told; printf("OUT from (%.2f %.2f) z %.2f layer %d after:", was.x, was.y, wz, wl); for (size_t k = trail.size() > 8 ? trail.size() - 8 : 0; k < trail.size(); ++k) printf(" %s", trail[k].c_str()); printf("\n"); } if (e.kind != Kind::Wall && e.kind != Kind::Flip && e.kind != Kind::Land) any = true; char q[80]; snprintf(q, sizeof q, "%s%d(%.1f,%.1f)", e.part >= 0 ? t.parts[(size_t)e.part].tag.c_str() : "", (int)e.kind, e.at.x, e.at.y); trail.push_back(q); } s.events.clear(); quiet = any ? 0 : quiet + dt;
        for (const Ball& b : s.s.ball) if (b.where != At::Gone && b.where != At::Held && b.rest > 2 && b.p.x < 18.9f && b.p.y > 13) quiet = 7;
        if (quiet > 6) { quiet = 0; ++told; for (int i = 0; i < kBalls; ++i) { const Ball& b = s.s.ball[i]; if (b.where != At::Gone) printf("HANG at (%.2f %.2f) where %d on %d layer %d z %.2f v (%.2f %.2f) vz %.2f rest %.1f spin %.1f\n", b.p.x, b.p.y, (int)b.where, b.on, b.layer, b.z, b.v.x, b.v.y, b.vz, b.rest, b.spin); } printf("   after:"); for (size_t k = trail.size() > 8 ? trail.size() - 8 : 0; k < trail.size(); ++k) printf(" %s", trail[k].c_str()); printf("\n"); for (Ball& b : s.s.ball) b.where = At::Gone; }
    } }
