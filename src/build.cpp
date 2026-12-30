#include "build.hpp"

namespace sol {

std::vector<V2> round(V2 m, float r, float a0, float a1) { std::vector<V2> o; const int n = std::max(2, (int)std::ceil(std::abs(a1 - a0) / 5)); for (int i = 0; i <= n; ++i) o.push_back(m + polar(rad(mix(a0, a1, (float)i / n)), r)); return o; }
std::vector<V3> curve(const std::vector<V3>& q, float step) {
    std::vector<V3> o; for (size_t i = 0; i + 1 < q.size(); ++i) {
        const V3 b = q[i], c = q[i + 1], a = i ? q[i - 1] : b + (b - c), d = i + 2 < q.size() ? q[i + 2] : c + (c - b); const float t1 = std::sqrt(std::max(1e-3f, len(b - a))), t2 = t1 + std::sqrt(std::max(1e-3f, len(c - b))), t3 = t2 + std::sqrt(std::max(1e-3f, len(d - c))); const int n = std::max(1, (int)std::ceil(len(c - b) / step));
        for (int k = 0; k < n; ++k) { const float t = mix(t1, t2, (float)k / n); const V3 a1 = a * ((t1 - t) / t1) + b * (t / t1), a2 = b * ((t2 - t) / (t2 - t1)) + c * ((t - t1) / (t2 - t1)), a3 = c * ((t3 - t) / (t3 - t2)) + d * ((t - t2) / (t3 - t2)), b1 = a1 * ((t2 - t) / t2) + a2 * (t / t2), b2 = a2 * ((t3 - t) / (t3 - t1)) + a3 * ((t - t1) / (t3 - t1)); o.push_back(b1 * ((t2 - t) / (t2 - t1)) + b2 * ((t - t1) / (t2 - t1))); }
    } o.push_back(q.back()); return o;
}

int Build::part(Kind k, V2 at, V2 dir, float size, float power, std::string tag) { t.parts.push_back({k, at, unit(dir), size, power, layer, layer ? t.floor1 : 0.f, std::move(tag)}); return (int)t.parts.size() - 1; }
void Build::wall(const std::vector<V2>& p, Mat m, float top, int look, int part) { for (size_t i = 0; i + 1 < p.size(); ++i) t.cols.push_back({Shape::Line, m, (uint8_t)layer, 0, (int16_t)part, p[i], p[i + 1], 0, top}); if (look != 4) t.lines.push_back({p, m, top, layer, look}); }
void Build::arc(V2 c, float r, float a0, float a1, Mat m, float top, int look) { t.cols.push_back({Shape::Arc, m, (uint8_t)layer, 0, -1, c, {rad(a0), rad(a1)}, r, top}); if (look != 4) t.lines.push_back({round(c, r, a0, a1), m, top, layer, look}); }
void Build::guide(const std::vector<V2>& p, float w) {
    const float h = w / 2; std::vector<V2> a, b; for (size_t i = 0; i < p.size(); ++i) { const V2 d = i == 0 ? unit(p[1] - p[0]) : i + 1 == p.size() ? unit(p[i] - p[i - 1]) : unit(unit(p[i] - p[i - 1]) + unit(p[i + 1] - p[i])); a.push_back(p[i] + left(d) * h); b.push_back(p[i] - left(d) * h); }
    for (auto* q : {&a, &b}) wall(*q, Mat::Steel, 1.5f, 4); for (V2 e : {p.front(), p.back()}) t.cols.push_back({Shape::Dot, Mat::Steel, (uint8_t)layer, 0, -1, e, {}, h, 1.5f}); t.lines.push_back({p, Mat::Steel, 1.1f, layer, 0});
}
void Build::post(V2 at, float r, Mat m, int look) { t.cols.push_back({Shape::Dot, m, (uint8_t)layer, 0, -1, at, {}, r, 1.5f}); t.posts.push_back({at, r, 1.3f, layer, look}); }
void Build::band(const std::vector<V2>& q, float r) {
    const size_t n = q.size(); std::vector<V2> loop; for (size_t i = 0; i < n; ++i) { const V2 a = q[i], b = q[(i + 1) % n], o = left(unit(b - a)) * -r; t.cols.push_back({Shape::Dot, Mat::Post, (uint8_t)layer, 0, -1, a, {}, r, 1.5f}); if (n > 1) t.cols.push_back({Shape::Line, Mat::Rubber, (uint8_t)layer, 0, -1, a + o, b + o, 0, 1.5f}); t.posts.push_back({a, r * 0.6f, 1.3f, layer, 5}); loop.push_back(a + o); loop.push_back(b + o); } loop.push_back(loop[0]); t.lines.push_back({loop, Mat::Rubber, 0.8f, layer, 2});
}
int Build::sling(V2 a, V2 b, float power, std::string tag) { const V2 n = left(unit(b - a)); const int p = part(Kind::Sling, (a + b) * 0.5f, n, len(b - a) / 2, power, std::move(tag)); t.cols.push_back({Shape::Line, Mat::Rubber, (uint8_t)layer, 0, (int16_t)p, a, b, 0, 1.5f}); return p; }
int Build::bumper(V2 at, float power, std::string tag) { const int p = part(Kind::Bumper, at, {0, 1}, 1.02f, power, std::move(tag)); t.cols.push_back({Shape::Dot, Mat::Rubber, (uint8_t)layer, 0, (int16_t)p, at, {}, 1.02f, 2.f}); return p; }
int Build::target(V2 at, V2 f, std::string tag, float w) { f = unit(f); const V2 s = left(f) * (w / 2); const int p = part(Kind::Target, at, f, w / 2, 0, std::move(tag)); t.cols.push_back({Shape::Line, Mat::Target, (uint8_t)layer, 0, (int16_t)p, at - s, at + s, 0, 1.5f}); const V2 back = f * -0.12f; for (V2 e : {at - s, at + s}) t.cols.push_back({Shape::Line, Mat::Target, (uint8_t)layer, 0, -1, e, e + back, 0, 1.5f}); return p; }
int Build::drop(V2 at, V2 f, std::string tag, float w) { f = unit(f); const V2 s = left(f) * (w / 2 - 0.02f); const int p = part(Kind::Drop, at, f, w / 2, 0, std::move(tag)); t.cols.push_back({Shape::Line, Mat::Target, (uint8_t)layer, 0, (int16_t)p, at - s, at + s, 0, 1.5f}); return p; }
int Build::body(V2 a, V2 b, std::string tag) { const int p = part(Kind::Body, (a + b) * 0.5f, left(unit(b - a)), len(b - a) / 2, 0, std::move(tag)); t.cols.push_back({Shape::Line, Mat::Target, (uint8_t)layer, 0, (int16_t)p, a, b, 0, 2.f}); return p; }
int Build::lane(V2 at, std::string tag, V2 dir, float half) { return part(Kind::Lane, at, dir, half, 0, std::move(tag)); }
int Build::button(V2 at, std::string tag, float r) { return part(Kind::Lane, at, {0, 1}, r, 1, std::move(tag)); }
int Build::spinner(V2 at, V2 dir, float half, std::string tag) { return part(Kind::Spinner, at, dir, half, 0, std::move(tag)); }
int Build::hole(V2 at, float r, float fastest, std::string tag, V2 kick) { const int p = part(Kind::Hole, at, {0, 1}, r, fastest, std::move(tag)); t.parts[(size_t)p].kick = kick; return p; }
int Build::gate(V2 a, V2 b, std::string tag, Mat m) { const int p = part(Kind::Gate, (a + b) * 0.5f, left(unit(b - a)), len(b - a) / 2, 1, std::move(tag)); t.cols.push_back({Shape::Line, m, (uint8_t)layer, 1, (int16_t)p, a, b, 0, 1.5f}); return p; }        // lets a ball through to the left of a to b
int Build::block(V2 a, V2 b, std::string tag) { const int p = part(Kind::Gate, (a + b) * 0.5f, left(unit(b - a)), len(b - a) / 2, 0, std::move(tag)); t.cols.push_back({Shape::Line, Mat::Steel, (uint8_t)layer, 0, (int16_t)p, a, b, 0, 1.5f}); return p; }        // a gate the rules open and shut
int Build::rail(const std::vector<V3>& q, std::string tag) { Strip s; s.p = curve(q); s.rail = true; s.layer = layer; if (!tag.empty()) { s.made = part(Kind::Made, {q.back().x, q.back().y}, {0, 1}, 0, 0, std::move(tag)); s.madeAt = 0.5f; } t.strips.push_back(std::move(s)); return (int)t.strips.size() - 1; }
int Build::ramp(const std::vector<V3>& q, float half, std::string tag, int next, float cap) {
    Strip s; s.p = curve(q); s.half = half; s.next = next; s.layer = layer; const V2 at{q[0].x, q[0].y}; const V2 d = unit(V2{q[1].x - at.x, q[1].y - at.y}); s.enter = part(Kind::Enter, at, d, half, 0, tag); s.made = part(Kind::Made, at, d, half, 0, tag + "!");
    // Where the ramp is still low, its sides stand in the way of balls on the table; where it is just high enough, a wall closes the wedge underneath.
    std::vector<V2> a, b; V2 n; for (size_t i = 0; i < s.p.size(); ++i) { const V2 m{s.p[i].x, s.p[i].y}, e = i + 1 < s.p.size() ? V2{s.p[i + 1].x, s.p[i + 1].y} : m; if (len(e - m) > 1e-4f) n = left(unit(e - m)); a.push_back(m + n * (half + 0.06f)); b.push_back(m - n * (half + 0.06f)); if (s.p[i].z - (layer ? t.floor1 : 0) > cap) break; }
    wall(a, Mat::Plastic, 1.5f, 4); wall(b, Mat::Plastic, 1.5f, 4); wall({a.back(), b.back()}, Mat::Plastic, 1.5f, 4); for (V2 e : {a[0], b[0]}) t.cols.push_back({Shape::Dot, Mat::Steel, (uint8_t)layer, 0, -1, e, {}, 0.05f, 1.5f}); t.strips.push_back(std::move(s)); return (int)t.strips.size() - 1;
}

// The lamps that every table has: lanes, outlanes, the multiplier, the modes in a ring, and the big one in the middle.
void Build::marks(const char* lanes, const char* sides, uint32_t lc, uint32_t sc, V2 mid, float ring, float size) {
    for (size_t i = 0; i < t.parts.size(); ++i) { const Part q = t.parts[i]; if (q.kind == Kind::Lane && q.tag.rfind("lane ", 0) == 0) lamp(q.tag, q.at + V2{0, -0.95f}, Cut::Round, 0.42f, lc, 0, std::string(1, lanes[q.tag.back() - '1'])); static const char* side[4] = {"left out", "left in", "right in", "right out"}; for (int k = 0; k < 4; ++k) if (q.tag == side[k]) lamp(q.tag, q.at + V2{0, 1.1f}, Cut::Round, 0.40f, sc, 0, std::string(1, sides[k])); }
    for (int i = 0; i < 5; ++i) lamp("x" + std::to_string(i + 2), {kMid + (i - 2) * 1.12f, 10.38f + 0.12f * (float)((i - 2) * (i - 2))}, Cut::Round, 0.40f, 0xFFF0D0, 0, std::to_string(i + 2) + "x");
    for (int i = 0; i < 6; ++i) lamp("mode " + std::to_string(i), mid + polar(rad(90 - 60 * i), ring), Cut::Round, size, 0xFFFFFF); lamp("wizard", mid, Cut::Star, ring * 0.42f, 0xFFFFFF); lamp("again", {kMid, 5.2f}, Cut::Arrow, 0.6f, 0xFF7A3A, rad(90)); lamp("kick", {1.02f, 10.0f}, Cut::Arrow, 0.42f, 0xFF7A3A, rad(90));
}

void Build::shell() {
    wall({{0, -2}, {0, 31.6f}}, Mat::Wood, 2.2f, 1); arc({10.125f, 31.6f}, 10.125f, 0, 180, Mat::Steel, 2.2f, 1); wall({{kWide, -2}, {kWide, 31.6f}}, Mat::Wood, 2.2f, 1); wall({{kRight, -2}, {kRight, 30.35f}}, Mat::Wood, 1.5f, 4); wall({{18.9f, -2}, {18.9f, 30.35f}}, Mat::Wood, 1.5f, 4); t.lines.push_back({{{18.8f, -2}, {18.8f, 30.35f}}, Mat::Wood, 1.5f, 0, 1}); t.cols.push_back({Shape::Dot, Mat::Steel, 0, 0, -1, {18.8f, 30.4f}, {}, 0.1f, 1.5f});
    gate({18.8f, 30.4f}, {kWide, 32.f}, "lane gate"); wall({{18.9f, t.shooter.y - kBall}, {kWide, t.shooter.y - kBall}}, Mat::Dead, 1.5f, 4); lane({19.575f, 20}, "shooter lane"); t.shooter.x = 19.575f;
}

// A swelling in the side wall. A ball that comes down an orbit is turned towards the flippers instead of running along the wall into the outlane.
void Build::shoulder(int side, float y, float in) { auto m = [&](V2 a) { return side ? flip(a) : a; }; const float r = in * 2; wall({m({0, y + 3.0f}), m({in * 0.35f, y + 1.6f}), m({in, y}), m({in, y - 4.6f}), m({in * 0.6f, y - 5.4f}), m({0, y - 6.2f})}, Mat::Wood, 1.5f, 1); (void)r; }

void Build::bottom(float tl, float tr) {
    for (int side = 0; side < 2; ++side) {
        auto m = [&](V2 a) { return side ? flip(a) : a; }; const float tight = side ? tr : tl; const std::string s = side ? "right" : "left";
        t.flips.push_back({m({5.97f, 7.0f}), 2.68f, 0.42f, 0.23f, side ? rad(210) : rad(-30), side ? rad(158) : rad(22), side, 0, 1});
        std::vector<V2> g{m({2.12f, 14.1f}), m({2.12f, 9.66f}), m({5.90f, 7.44f})}; guide(g, 0.2f); post(m({2.12f - tight, 14.5f}), 0.24f);
        const V2 a = m({4.0f, 15.0f}), b = m({4.0f, 10.75f}), c = m({6.35f, 9.4f}); if (side) band({a, c, b}); else band({a, b, c}); const V2 n = left(unit(side ? c - a : a - c)) * -0.26f; if (side) sling(c + n, a + n, 78, "right sling"); else sling(a + n, c + n, 78, "left sling");
        lane(m({1.02f, 11.6f}), s + " out"); lane(m({3.0f, 12.2f}), s + " in"); plate({m({3.95f, 15.05f}), m({3.95f, 10.7f}), m({6.4f, 9.35f})}, 0xFFFFFF);
    }
}

} // namespace sol
