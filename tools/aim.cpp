// How aim follows timing: a ball rolls down the bat, the button is pressed at each place along it, and the direction and speed it leaves with are written down.
#include "../src/tables.hpp"
#include <cstdio>
using namespace sol;
int main() { const Table t = leviathan(); for (float roll : {0.f, 10.f, 25.f, 45.f}) { printf("rolling at %2.0f:", roll); float last = 999; for (float u = 0.15f; u < 1.06f; u += 0.05f) { Sim s; s.open(t); const FlipDef& f = t.flips[0]; const V2 ax{std::cos(f.rest), std::sin(f.rest)}, up{-ax.y, ax.x}; const float d = f.r0 + (f.r1 - f.r0) * u + kBall + 0.01f; Ball* b = s.add(f.at + ax * (f.len * u) + up * d, ax * roll); b->spin = -roll / kBall; s.button(0, true); for (int i = 0; i < 400 && b->p.y < 12; ++i) s.run(kStep * 1.01f); const float a = std::atan2(b->v.x, b->v.y) * 180 / kPi; printf(" %4.0f@%3.0f%s", a, len(b->v), a > last + 0.5f ? "!" : ""); last = last > 900 ? a : a; } printf("\n"); }
    // The stroke itself, a cradle, and a dead bounce
    Sim s; s.open(t); s.button(0, true); float up = 0; while (s.s.flip[0].a < Sim::span(t.flips[0]) - 1e-4f && up < 1) { s.run(kStep * 1.001f); up += kStep; } printf("stroke up %.1f ms", up * 1000); s.run(0.1f); s.button(0, false); float dn = 0; while (s.s.flip[0].a > 0 && dn < 1) { s.run(kStep * 1.001f); dn += kStep; } printf(", back %.1f ms\n", dn * 1000);
    s.open(t); s.button(0, true); s.run(0.2f); Ball* b = s.add({3.05f, 13}, {0, -30}); for (int i = 0; i < 40; ++i) { s.run(0.1f); if (i % 8 == 7) printf("  cradle %.1fs: at %.2f %.2f speed %.2f\n", (i + 1) * 0.1f, b->p.x, b->p.y, len(b->v)); }
    s.button(0, false); s.run(0.5f); printf("  let go: at %.2f %.2f speed %.2f\n", b->p.x, b->p.y, len(b->v)); }
