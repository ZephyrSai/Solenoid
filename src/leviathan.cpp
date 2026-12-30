// Solenoid - Leviathan: something in the deep, a fan of seven shots around it, and a shield of teeth to break first.
#include "tables.hpp"

namespace sol {

Table leviathan() {
    Build b; b.shell(); b.bottom(0.3f, 0.3f);
    // Two orbits, and the pocket at the top with its three lanes and three bumpers
    b.wall({{2.45f, 24.9f}, {2.45f, 27.8f}}); b.wall({{2.45f, 30.1f}, {2.45f, 31.6f}}); b.arc({10.125f, 31.6f}, 7.675f, 117.3f, 180); b.wall({{6.6f, 38.42f}, {6.6f, 36.3f}}); b.gate({2.45f, 27.8f}, {2.45f, 30.1f}, "left way out");
    b.wall({{16.35f, 24.9f}, {16.35f, 27.8f}}); auto r = round({10.125f, 31.6f}, 7.675f, 67.6f, 20); r.push_back({16.5f, 32.3f}); r.push_back({16.35f, 30.1f}); b.wall(r); b.wall({{13.05f, 38.7f}, {13.05f, 36.3f}}); b.gate({16.35f, 30.1f}, {16.35f, 27.8f}, "right way out");
    for (float x : {8.75f, 10.9f}) b.guide({{x, 36.3f}, {x, 37.8f}}, 0.2f);
    b.lane({7.67f, 37}, "lane 1"); b.lane({9.82f, 37}, "lane 2"); b.lane({11.97f, 37}, "lane 3"); b.bumper({7.2f, 33.5f}, 62, "bumper 1"); b.bumper({12.0f, 33.7f}, 62, "bumper 2"); b.bumper({9.6f, 31.5f}, 62, "bumper 3");
    b.wall({{2.45f, 27.8f}, {7.3f, 29.4f}, {9.35f, 29.7f}, {11.4f, 29.4f}, {16.35f, 27.8f}}); b.lane({1.2f, 28.6f}, "left orbit"); b.lane({17.5f, 28.6f}, "right orbit"); b.spinner({17.5f, 26.2f}, {0, 1}, 1.1f, "spinner");
    // The beast, behind three teeth
    b.wall({{7.45f, 26.1f}, {7.45f, 29.4f}}); b.wall({{11.15f, 29.4f}, {11.15f, 26.1f}}); for (int i = 0; i < 3; ++i) b.drop({8.08f + 1.22f * i, 26.3f}, {0, -1}, "tooth " + std::to_string(i + 1), 1.2f); b.body({7.45f, 28.3f}, {11.15f, 28.3f}, "beast"); b.hole({9.3f, 27.6f}, 1.0f, 999, "maw", {0, -60}); b.post({7.32f, 25.85f}, 0.2f); b.post({11.28f, 25.85f}, 0.2f);
    // The bell: a scoop between the beast and the right ramp
    b.wall({{11.4f, 26.0f}, {11.5f, 27.9f}, {13.3f, 27.9f}, {13.42f, 25.7f}}); b.hole({12.42f, 27.05f}, 0.72f, 999, "bell", {-7, -62}); b.post({13.55f, 25.35f}, 0.2f);
    // Two ramps, each back to the flipper that can shoot the other
    const std::vector<V3> up{{4.7f, 24.6f, 0}, {4.25f, 26.4f, 0.78f}, {3.8f, 28.2f, 1.6f}, {3.4f, 30, 2.2f}, {2.95f, 32, 2.75f}, {2.45f, 33.6f, 3.2f}}; const std::vector<V3> home{{2.45f, 33.6f, 3.2f}, {1.7f, 34.5f, 3.12f}, {0.95f, 33.6f, 3.0f}, {0.85f, 31, 2.8f}, {0.85f, 25, 2.3f}, {1.0f, 20, 1.85f}, {1.9f, 16.8f, 1.5f}, {2.8f, 14.8f, 1.2f}, {3.0f, 13.4f, 1.0f}};
    auto over = [](std::vector<V3> q) { for (V3& p : q) p.x = kRight - p.x; return q; }; b.ramp(up, 1.08f, "left ramp", b.rail(home)); std::vector<V3> up2 = over(up); up2[0].x = 14.95f; up2[1].x = 15.25f; b.ramp(up2, 1.08f, "right ramp", b.rail(over(home)));
    b.post({3.05f, 24.7f}, 0.24f); b.target({6.55f, 25.5f}, {0.12f, -1}, "flare", 1.2f); b.wall({{7.2f, 25.7f}, {7.32f, 26}});
    b.shoulder(0, 22.6f, 1.3f); b.shoulder(1, 22.6f, 1.2f); b.gate({5.5f, 40.6f}, {6.6f, 38.45f}, "arch gate", Mat::Dead);
    const char* w[] = {"S", "O", "N", "A", "R"}; for (int i = 0; i < 3; ++i) b.target({1.42f, 18.7f + 1.35f * i}, {1, 0}, w[i], 1.15f); for (int i = 0; i < 2; ++i) b.target({17.38f, 21.1f - 1.45f * i}, {-1, 0}, w[3 + i], 1.2f);
    // Lamps
    b.marks("SEA", "TIDE", 0xFFB45A, 0x4FD8FF, {kMid, 16.9f}, 2.1f, 0.46f); b.arrow(0, {2.75f, 23.0f}, 101, 0x9FE8FF); b.arrow(1, {5.0f, 22.9f}, 98, 0x9FE8FF); b.arrow(2, {6.75f, 24.0f}, 92, 0xC07CFF); b.arrow(3, {9.3f, 24.2f}, 90, 0xFF5A3C); b.arrow(4, {12.2f, 23.8f}, 86, 0xFFD27A); b.arrow(5, {14.5f, 22.8f}, 83, 0x9FE8FF); b.arrow(6, {16.4f, 22.6f}, 79, 0x9FE8FF);
    b.three("feat", {8.0f, 21.5f}, {9.3f, 22.0f}, {10.6f, 21.5f}, Cut::Drop, 0.44f, 0xFF5A3C); b.three("lock", {12.35f, 21.8f}, {12.5f, 20.7f}, {12.65f, 19.6f}, Cut::Round, 0.32f, 0x4CFF7A); for (int i = 0; i < 3; ++i) b.lamp("tooth " + std::to_string(i + 1), {8.08f + 1.22f * i, 25.45f}, Cut::Bar, 0.36f, 0xFFE0B0);
    for (int i = 0; i < 3; ++i) b.lamp(w[i], {2.35f, 18.7f + 1.35f * i}, Cut::Round, 0.40f, 0x3CE0FF, 0, w[i]); for (int i = 0; i < 2; ++i) b.lamp(w[3 + i], {16.45f, 21.1f - 1.45f * i}, Cut::Round, 0.40f, 0x3CE0FF, 0, w[3 + i]);
    b.t.index(); return std::move(b.t);
}

} // namespace sol
