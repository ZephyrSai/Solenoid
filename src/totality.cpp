// Solenoid - Totality: speed. Two crossing ramps that come back to the flipper that shot them, a full orbit that feeds a third flipper, and a loop of wire around the sun.
#include "tables.hpp"

namespace sol {

Table totality() {
    Build b; b.shell(); b.bottom(0.3f, 0.3f); b.shoulder(0, 22.4f, 1.3f);
    // Outer orbit. From the left it goes all the way round to the third flipper; from the right it drops into the lanes.
    b.wall({{2.45f, 25.6f}, {2.45f, 28.2f}}); b.wall({{2.45f, 31.0f}, {2.45f, 31.6f}}); b.arc({10.125f, 31.6f}, 7.675f, 117.3f, 180); b.wall({{6.6f, 38.42f}, {6.6f, 36.7f}}); b.gate({2.45f, 28.2f}, {2.45f, 31.0f}, "left way out"); b.gate({5.5f, 40.6f}, {6.6f, 38.45f}, "arch gate", Mat::Dead);
    b.wall({{16.2f, 25.8f}, {16.2f, 28.0f}}); auto r = round({10.125f, 31.6f}, 7.675f, 67.6f, 20); r.push_back({16.5f, 32.8f}); r.push_back({16.2f, 31.1f}); b.wall(r); b.wall({{13.05f, 38.7f}, {13.05f, 36.7f}}); b.gate({16.2f, 31.1f}, {16.2f, 28.0f}, "right way out");
    for (float x : {8.75f, 10.9f}) b.guide({{x, 36.9f}, {x, 38.0f}}, 0.2f); b.lane({7.67f, 37.3f}, "lane 1"); b.lane({9.82f, 37.3f}, "lane 2"); b.lane({11.97f, 37.3f}, "lane 3"); b.bumper({9.45f, 34.6f}, 60, "bumper 1"); b.bumper({13.9f, 34.8f}, 60, "bumper 2"); b.bumper({12.2f, 31.9f}, 60, "bumper 3");
    b.lane({1.2f, 29.4f}, "left orbit"); b.lane({17.45f, 29.8f}, "right orbit"); b.spinner({1.2f, 26.6f}, {0, 1}, 1.1f, "spinner");
    // The third flipper, high on the right
    b.wall({{kRight, 25.6f}, {18.25f, 24.4f}, {18.25f, 23.4f}}); b.t.flips.push_back({{18.0f, 22.9f}, 2.3f, 0.36f, 0.2f, rad(226), rad(172), 1, 0, 1}); b.wall({{18.25f, 22.4f}, {17.9f, 21.2f}, {17.5f, 18.6f}, {17.6f, 17.4f}, {kRight, 16.4f}}, Mat::Wood, 1.5f, 1);
    // The singularity: a hole with a magnet in front of it
    b.wall({{7.9f, 24.9f}, {7.9f, 26.5f}, {10.0f, 26.5f}, {10.0f, 25.1f}}); b.hole({8.95f, 25.7f}, 0.75f, 999, "singularity", {4, -58}); b.post({7.78f, 24.7f}, 0.2f); b.post({10.12f, 24.9f}, 0.2f); { const int m = b.part(Kind::Magnet, {9.3f, 20.6f}, {0, 1}, 3.4f, 900, "pull"); (void)m; }
    // The corona: only the third flipper sees it. It runs round the top and comes back to the same flipper.
    b.ramp({{10.1f, 28.2f, 0}, {8.9f, 29.4f, 0.75f}, {7.6f, 30.8f, 1.5f}, {6.2f, 32.7f, 2.2f}, {5.5f, 34.6f, 2.5f}}, 1.1f, "corona", b.rail({{5.5f, 34.6f, 2.5f}, {5.8f, 36.6f, 2.48f}, {7.6f, 38.6f, 2.44f}, {10.4f, 39.4f, 2.38f}, {13.6f, 38.7f, 2.3f}, {16.0f, 36.6f, 2.0f}, {17.3f, 33.6f, 1.6f}, {17.5f, 31.6f, 1.3f}}));
    // Two crossing ramps
    b.ramp({{5.1f, 25.0f, 0}, {4.75f, 26.8f, 0.78f}, {4.4f, 28.6f, 1.6f}, {4.1f, 31, 2.6f}, {4.0f, 33.4f, 3.5f}}, 1.08f, "left ramp", b.rail({{4.0f, 33.4f, 3.5f}, {4.6f, 35.4f, 3.45f}, {7.2f, 36.6f, 3.4f}, {11, 36.4f, 3.32f}, {14.8f, 34.8f, 3.2f}, {17.0f, 31.6f, 3.0f}, {17.7f, 27, 2.75f}, {17.6f, 21, 2.3f}, {17.0f, 17.4f, 1.8f}, {15.95f, 15, 1.3f}, {15.7f, 13.4f, 1.0f}}));
    b.ramp({{13.6f, 25.6f, 0}, {13.95f, 27.0f, 0.75f}, {14.3f, 28.4f, 1.6f}, {14.85f, 31.2f, 3.1f}, {14.9f, 34.2f, 4.7f}}, 1.08f, "right ramp", b.rail({{14.9f, 34.2f, 4.7f}, {14.0f, 36.2f, 4.65f}, {11.4f, 37.6f, 4.58f}, {7.6f, 37.4f, 4.48f}, {4, 35.6f, 4.35f}, {1.6f, 32.2f, 3.9f}, {0.9f, 27, 3.1f}, {0.95f, 21, 2.35f}, {1.6f, 17.2f, 1.75f}, {2.75f, 14.9f, 1.25f}, {3.0f, 13.4f, 1.0f}}));
    // What closes the pocket behind them
    b.wall({{2.45f, 28.2f}, {7.35f, 29.5f}}); b.wall({{10.9f, 29.3f}, {13.0f, 28.95f}, {16.2f, 28.0f}}); b.wall({{10.95f, 29.05f}, {12.35f, 27.0f}, {12.42f, 25.8f}}); b.wall({{6.3f, 25.4f}, {6.3f, 28.0f}, {8.9f, 27.4f}, {10.0f, 26.5f}}); b.post({12.3f, 25.5f}, 0.2f); b.post({15.3f, 25.4f}, 0.24f); b.post({3.35f, 25.1f}, 0.24f);
    b.target({7.1f, 25.3f}, {0.05f, -1}, "flare 1", 1.0f); const char* w[] = {"moon 1", "moon 2", "moon 3"}; for (int i = 0; i < 3; ++i) b.target({1.42f, 18.5f + 1.35f * i}, {1, 0}, w[i], 1.15f); b.target({17.55f, 20.2f}, {-1, 0.12f}, "flare 2", 1.2f);
    // Lamps
    b.marks("SUN", "STAR", 0xFFD27A, 0x9C8CFF, {kMid, 16.4f}, 2.1f, 0.46f); b.arrow(0, {2.75f, 23.1f}, 102, 0xFFD9A0); b.arrow(1, {5.2f, 23.3f}, 99, 0xFFD9A0); b.arrow(2, {7.15f, 23.9f}, 91, 0xFF6A3A); b.arrow(3, {8.95f, 23.4f}, 90, 0xA08CFF); b.arrow(4, {11.25f, 26.0f}, 118, 0xFFB45A); b.arrow(5, {13.45f, 23.7f}, 86, 0xFFD9A0); b.arrow(6, {16.95f, 25.3f}, 82, 0xFFD9A0);
    b.three("feat", {12.0f, 22.6f}, {12.5f, 21.4f}, {12.8f, 20.1f}, Cut::Ring, 0.40f, 0xFFB45A); b.three("lock", {6.6f, 22.0f}, {6.2f, 20.9f}, {5.95f, 19.8f}, Cut::Moon, 0.38f, 0x4CFF7A); for (int i = 0; i < 3; ++i) b.lamp(w[i], {2.35f, 18.5f + 1.35f * i}, Cut::Moon, 0.42f, 0xC8D4FF); b.lamp("flare 2", {16.6f, 20.1f}, Cut::Round, 0.36f, 0xFF6A3A);
    b.t.index(); return std::move(b.t);
}

} // namespace sol
