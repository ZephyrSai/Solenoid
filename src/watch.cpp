// Solenoid - Grand Complication: inside a watch. A raised field with its own flipper, a disc that never stops turning, a horseshoe, and two holes.
#include "tables.hpp"

namespace sol {

Table watch() {
    Build b; b.shell(); b.bottom(0.3f, 0.3f); b.shoulder(0, 22.4f, 1.3f); b.shoulder(1, 22.4f, 1.2f);
    // Orbit, top lanes, bumpers
    b.wall({{2.3f, 25.0f}, {2.3f, 28.6f}}); b.wall({{2.3f, 31.4f}, {2.45f, 32.2f}}); b.arc({10.125f, 31.6f}, 7.675f, 117.3f, 175); b.wall({{6.6f, 38.42f}, {6.6f, 36.9f}}); b.gate({2.3f, 28.6f}, {2.3f, 31.4f}, "left way out"); b.gate({5.5f, 40.6f}, {6.6f, 38.45f}, "arch gate", Mat::Dead);
    auto r = round({10.125f, 31.6f}, 7.675f, 67.6f, 20); r.push_back({16.8f, 33.6f}); b.wall(r); b.wall({{13.05f, 38.7f}, {13.05f, 36.9f}}); b.gate({16.8f, 33.6f}, {16.45f, 30.9f}, "right way out");
    for (float x : {8.75f, 10.9f}) b.guide({{x, 36.9f}, {x, 38.0f}}, 0.2f); b.lane({7.67f, 37.4f}, "lane 1"); b.lane({9.82f, 37.4f}, "lane 2"); b.lane({11.97f, 37.4f}, "lane 3"); b.bumper({11.1f, 34.7f}, 62, "bumper 1"); b.bumper({14.6f, 34.5f}, 62, "bumper 2");
    b.lane({1.15f, 29.8f}, "left orbit"); b.lane({17.55f, 29.4f}, "right orbit"); b.spinner({17.55f, 26.4f}, {0, 1}, 1.05f, "spinner");
    // The horseshoe, and the crown between its ends
    { auto o = round({13.45f, 28.6f}, 2.85f, 180, 0); std::vector<V2> w{{10.6f, 25.2f}}; w.insert(w.end(), o.begin(), o.end()); w.push_back({16.3f, 25.0f}); b.wall(w); auto q = round({13.45f, 28.6f}, 1.02f, 180, 0); std::vector<V2> i{{12.43f, 25.4f}}; i.insert(i.end(), q.begin(), q.end()); i.push_back({14.47f, 25.4f}); b.wall(i); b.wall({{12.6f, 25.4f}, {12.6f, 27.4f}, {14.3f, 27.4f}, {14.3f, 25.4f}}); b.post({12.5f, 25.25f}, 0.16f); b.post({14.4f, 25.25f}, 0.16f); }
    b.lane({11.52f, 28.4f}, "repeater left", {0, 1}, 0.9f); b.lane({15.38f, 28.4f}, "repeater right", {0, 1}, 0.9f); b.hole({13.45f, 26.5f}, 0.7f, 999, "crown", {-5, -60});
    // The disc, with four targets behind it
    b.part(Kind::Disc, {8.2f, 27.5f}, {0, 1}, 1.9f, 0, "tourbillon"); b.wall({{10.6f, 28.6f}, {10.6f, 25.2f}}, Mat::Plastic, 4.5f, 3); const char* w[] = {"T", "I2", "M", "E"}; for (int i = 0; i < 4; ++i) { const float a = rad(145 - 36.7f * i); b.target(V2{8.15f, 27.4f} + polar(a, 2.6f), V2{} - polar(a, 1), w[i], 1.1f); }
    b.wall({{6.6f, 36.9f}, {6.6f, 36.0f}, {8.75f, 34.5f}, {8.75f, 32.9f}, {13.45f, 31.7f}, {16.45f, 30.9f}, {16.3f, 28.6f}}); b.wall({{2.3f, 28.6f}, {5.0f, 30.2f}, {6.6f, 31.6f}, {8.75f, 32.9f}});        // under the lanes: everything rolls to the right, away from the raised field
    // The escapement: balls are kept here
    b.wall({{6.75f, 25.2f}, {6.6f, 27.0f}, {5.0f, 27.0f}, {5.0f, 25.4f}}); b.hole({5.8f, 26.2f}, 0.7f, 999, "escapement", {4, -56}); b.post({6.85f, 25.0f}, 0.18f); b.wall({{6.6f, 27.0f}, {5.75f, 28.0f}, {5.75f, 30.4f}}, Mat::Plastic, 4.5f, 3);
    // The mainspring: a ramp up to the raised field
    b.ramp({{3.75f, 24.6f, 0}, {3.45f, 26.4f, 0.8f}, {3.0f, 28.4f, 1.65f}, {2.3f, 31, 2.5f}, {1.75f, 33.6f, 3.1f}, {2.0f, 35.8f, 3.25f}, {3.2f, 37.2f, 3.15f}, {4.85f, 37.3f, 2.95f}}, 1.05f, "mainspring", -1); b.t.strips.back().up = true; b.post({4.93f, 24.5f}, 0.16f); b.post({2.5f, 24.5f}, 0.2f);
    b.layer = 1; b.wall({{4.2f, 38.3f}, {7.4f, 38.3f}, {8.6f, 37.2f}, {8.6f, 29.0f}}); b.wall({{4.2f, 36.2f}, {3.1f, 35.9f}, {3.1f, 32.4f}, {3.35f, 32.0f}, {3.75f, 31.7f}}); b.wall({{3.75f, 31.7f}, {3.75f, 30.75f}, {6.05f, 29.35f}, {6.2f, 29.0f}}); b.gate({4.2f, 38.35f}, {4.2f, 36.15f}, "gangway", Mat::Dead);
    b.t.flips.push_back({{4.0f, 31.2f}, 2.05f, 0.34f, 0.2f, rad(-28), rad(26), 0, 1, 0.9f}); b.target({8.45f, 32.6f}, {-1, 0}, "day", 1.2f); b.target({8.45f, 34.2f}, {-1, 0}, "month", 1.2f); b.target({8.45f, 35.8f}, {-1, 0}, "year", 1.2f); b.hole({6.0f, 37.4f}, 0.62f, 90, "moon", {9, -52}); b.part(Kind::Fall, {7.4f, 29.3f}, {0, -1}, 1.6f, 0, "edge"); b.layer = 0;
    const char* v[] = {"tick", "tock"}; for (int i = 0; i < 2; ++i) b.target({1.42f, 18.9f + 1.5f * i}, {1, 0}, v[i], 1.2f); b.target({17.38f, 20.0f}, {-1, 0}, "wind", 1.3f);
    // Lamps: a dial of twelve hours in the middle
    b.marks("XII", "GEAR", 0xFFE0A0, 0x8CD8FF, {kMid, 17.0f}, 1.62f, 0.38f); for (int i = 1; i <= 12; ++i) { static const char* h[] = {"", "I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X", "XI", "XII"}; b.lamp("hour " + std::to_string(i), V2{kMid, 17.0f} + polar(rad(90 - 30 * i), 2.95f), Cut::Round, 0.40f, 0xFFD080, 0, h[i]); }
    b.arrow(0, {2.7f, 23.0f}, 101, 0xFFE0A0); b.arrow(1, {4.15f, 22.8f}, 97, 0xFFE0A0); b.arrow(2, {5.95f, 23.9f}, 93, 0x4CFF7A); b.arrow(3, {8.3f, 24.3f}, 90, 0x8CFFD0); b.arrow(4, {11.5f, 23.8f}, 90, 0xFFD88A); b.arrow(5, {13.45f, 24.1f}, 88, 0xFF6A4A); b.arrow(4, {15.3f, 23.6f}, 86, 0xFFD88A, "b"); b.arrow(6, {16.6f, 22.3f}, 80, 0xFFE0A0);
    b.three("lock", {5.6f, 22.4f}, {5.75f, 21.3f}, {5.95f, 20.2f}, Cut::Square, 0.32f, 0x4CFF7A); const char* tm[] = {"T", "I", "M", "E"}; for (int i = 0; i < 4; ++i) { const float a = rad(145 - 36.7f * i); b.lamp(w[i], V2{8.15f, 27.4f} + polar(a, 2.02f), Cut::Round, 0.30f, 0x8CFFD0, 0, tm[i]); } for (int i = 0; i < 2; ++i) b.lamp(v[i], {2.35f, 18.9f + 1.5f * i}, Cut::Round, 0.40f, 0xFFB45A); b.lamp("wind", {16.45f, 20.0f}, Cut::Ring, 0.40f, 0xC07CFF);
    b.layer = 1; b.lamp("day", {7.65f, 32.6f}, Cut::Round, 0.30f, 0x8CD8FF, 0, "D"); b.lamp("month", {7.65f, 34.2f}, Cut::Round, 0.30f, 0x8CD8FF, 0, "M"); b.lamp("year", {7.65f, 35.8f}, Cut::Round, 0.30f, 0x8CD8FF, 0, "Y"); b.lamp("feat 1", {4.7f, 35.4f}, Cut::Moon, 0.34f, 0xC8D4FF); b.lamp("feat 2", {5.6f, 35.4f}, Cut::Moon, 0.34f, 0xC8D4FF); b.layer = 0;
    b.t.index(); return std::move(b.t);
}

} // namespace sol
