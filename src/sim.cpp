#include "sim.hpp"

namespace sol {
namespace {
struct Feel { float bounce, tires, grip; };        // bounce at a crawl, how fast that is lost with speed (per metre a second), and grip
constexpr Feel kFeel[] = {{0.32f, 0.10f, 0.12f}, {0.38f, 0.12f, 0.18f}, {0.82f, 0.24f, 0.55f}, {0.80f, 0.32f, 0.50f}, {0.36f, 0.12f, 0.15f}, {0.42f, 0.16f, 0.20f}, {0.10f, 0.f, 0.25f}};
constexpr Feel kBat{0.84f, 0.17f, 0.75f};
constexpr float kRoll = 5 / 7.f;                    // part of the slope's pull goes into making the ball turn
constexpr float kCoil = 5600, kBack = 0.075f, kHold = 0.30f, kRamp = 0.018f, kBatI = 3.4f;        // a flipper: how hard the coil turns it, how weak the spring is, how it holds, how long the coil takes to wake, how heavy it is
inline float turnIn(float a, float lo) { a = std::fmod(a - lo, kTau); return a < 0 ? a + kTau : a; }
}

int Strip::find(float d) const { return (int)std::clamp<ptrdiff_t>(std::upper_bound(s.begin(), s.end(), d) - s.begin() - 1, 0, (ptrdiff_t)s.size() - 2); }
V3 Strip::at(float d, int* k) const { const int i = find(d); if (k) *k = i; const float t = clampf((d - s[(size_t)i]) / (s[(size_t)i + 1] - s[(size_t)i]), 0, 1); return p[(size_t)i] + (p[(size_t)i + 1] - p[(size_t)i]) * t; }
V3 Strip::dir(float d) const { const int i = find(d); return unit(p[(size_t)i + 1] - p[(size_t)i]); }

// Which walls are near each square inch, so that a ball only looks at its neighbours.
void Table::index() {
    for (auto& l : cell) for (auto& c : l) c.clear(); lanes.clear(); holes.clear(); pulls.clear(); const float reach = kBall + 0.35f;
    for (size_t i = 0; i < cols.size(); ++i) { const Edge& c = cols[i]; for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) { const V2 m{x + 0.5f, y - 0.5f}; float d; if (c.shape == Shape::Line) { const V2 e = c.b - c.a; const float t = sat(dot(m - c.a, e) / std::max(1e-9f, dot(e, e))); d = len(m - (c.a + e * t)); } else if (c.shape == Shape::Dot) d = std::max(0.f, len(m - c.a) - c.r); else { d = std::abs(len(m - c.a) - c.r); } if (d < reach + 0.71f) cell[c.layer][y * width + x].push_back((int16_t)i); } }
    for (size_t i = 0; i < parts.size(); ++i) { const Kind k = parts[i].kind; if (k == Kind::Lane || k == Kind::Spinner || k == Kind::Fall) lanes.push_back((int16_t)i); if (k == Kind::Hole) holes.push_back((int16_t)i); if (k == Kind::Magnet || k == Kind::Disc) pulls.push_back((int16_t)i); }
    for (Strip& t : strips) { t.s.assign(1, 0); for (size_t i = 1; i < t.p.size(); ++i) t.s.push_back(t.s.back() + std::max(1e-4f, len(t.p[i] - t.p[i - 1]))); }
}

void Sim::open(const Table& t) { table = &t; std::memset((void*)&s, 0, sizeof s); s = State{}; std::memset(s.off, 0, sizeof s.off); std::memset(s.cool, 0, sizeof s.cool); std::memset(s.pull, 0, sizeof s.pull); for (Turn& q : s.turn) q = {}; events.clear(); gx_ = kGrav * std::sin(rad(t.slope)) * kRoll; }
Ball* Sim::add(V2 at, V2 v) { for (Ball& b : s.ball) if (b.where == At::Gone) { b = {}; b.where = At::Field; b.p = at; b.v = v; b.id = ++s.made; return &b; } return nullptr; }
int Sim::count() const { int n = 0; for (const Ball& b : s.ball) n += b.where != At::Gone; return n; }
int Sim::free() const { int n = 0; for (const Ball& b : s.ball) n += b.where != At::Gone && b.where != At::Held; return n; }
void Sim::say(Kind k, int part, int ball, float v, V2 at, Mat m) { if (events.size() < 512) events.push_back({k, (int16_t)part, (int8_t)ball, m, v, at}); }
void Sim::eject(int i, V2 v, float vz) { Ball& b = s.ball[i]; if (b.where != At::Held) return; b.skip = b.on; b.where = At::Field; b.on = -1; b.v = v; b.vz = vz; b.z = std::max(b.z, b.layer ? table->floor1 : 0.f); b.spin = 0; b.rest = 0; }
void Sim::toRail(int i, int t, float speed) { Ball& b = s.ball[i]; b.where = At::Rail; b.on = (int16_t)t; b.s = 0.01f; b.spin = 0; b.vz = speed; b.rest = 0; const V3 q = table->strips[(size_t)t].p[0]; b.p = {q.x, q.y}; b.z = q.z; }
void Sim::nudge(V2 way) { s.shoveV = s.shoveV + way; }
void Sim::button(int which, bool on) { for (size_t i = 0; i < table->flips.size(); ++i) if (table->flips[i].button == which) s.flip[i].on = on && !s.dead; }
bool Sim::inShooter(int* ball) const { for (int i = 0; i < kBalls; ++i) { const Ball& b = s.ball[i]; if (b.where == At::Field && b.layer == 0 && std::abs(b.p.x - table->shooter.x) < 0.6f && b.p.y < table->shooter.y + 1.2f && std::abs(b.v.y) < 25) { if (ball) *ball = i; return true; } } return false; }
void Sim::launch(float k) { int i; if (inShooter(&i)) { s.ball[i].v = {0, k}; s.ball[i].p.y = std::max(s.ball[i].p.y, table->shooter.y); } }

void Sim::run(float seconds) { s.left += seconds; int n = (int)(s.left / kStep); s.left -= n * kStep; n = std::min(n, 1000); while (n-- > 0) step(); }

void Sim::step() {
    s.time += kStep; for (size_t i = 0; i < table->parts.size(); ++i) if (s.cool[i] > 0) s.cool[i] -= kStep;
    // A push moves the whole table a little; it swings back by itself. The balls feel it the other way round.
    { const V2 a = s.shove * -900.f - s.shoveV * 34.f; s.shoveV = s.shoveV + a * kStep; s.shove = s.shove + s.shoveV * kStep; s.push = a * -kRoll; }
    flips(); for (int i = 0; i < kBalls; ++i) { Ball& b = s.ball[i]; switch (b.where) { case At::Field: field(b, i); break; case At::Strip: strip(b, i); break; case At::Rail: rail(b, i); break; case At::Held: { const Part& h = table->parts[(size_t)b.on]; b.p = b.p + (h.at - b.p) * 0.01f; b.v = {}; b.rest += kStep; break; } default: break; } }
    clacks();
    for (size_t i = 0; i < table->parts.size(); ++i) { const Kind k = table->parts[i].kind; Turn& t = s.turn[i]; if (k == Kind::Spinner && t.w != 0) { const float was = t.a; t.a += t.w * kStep; t.w -= t.w * 0.95f * kStep + (t.w > 0 ? 1 : -1) * 3.2f * kStep; if (std::abs(t.w) < 2.5f) { t.w = 0; t.a = std::round(t.a / kPi) * kPi; } if (std::floor(was / kPi) != std::floor(t.a / kPi)) say(Kind::Spinner, (int)i, -1, std::abs(t.w), table->parts[i].at); } else if (k == Kind::Disc) t.a = std::fmod(t.a + t.w * kStep, kTau * 64); }
}

void Sim::flips() {
    for (size_t i = 0; i < table->flips.size(); ++i) {
        const FlipDef& d = table->flips[i]; Flip& f = s.flip[i]; const float full = span(d); f.coil = f.on ? std::min(1.f, f.coil + kStep / kRamp) : std::max(0.f, f.coil - kStep / 0.006f);
        const float far = full - f.a, acc = kCoil * d.power * (f.on ? (0.22f + 0.78f * f.coil) * (far < rad(5) && f.w >= 0 && f.coil >= 1 && far > 0 && f.w < 4 ? kHold * 2 : far < rad(5) && f.w < 1 ? kHold : 1) : -kBack); f.w += acc * kStep; f.a += f.w * kStep;
        if (f.a >= full) { f.a = full; if (f.w > 2) say(Kind::Flip, (int)i, -1, f.w, d.at); f.w = f.w > 6 ? -f.w * 0.12f : 0; } else if (f.a <= 0) { f.a = 0; f.w = f.w < -6 ? -f.w * 0.15f : 0; }
    }
}

// One touch: bounce, grip and spin. `surface` is how fast the thing itself is moving; `inv` is how easily it gives way (0: not at all).
void Sim::hit(Ball& b, int i, V2 n, V2 surface, Mat m, int part, float inv, float* push) {
    const Feel& f = part == -2 ? kBat : kFeel[(int)m]; V2 r = b.v - surface; const float vn = dot(r, n); if (vn >= 0) return; const float speed = -vn, e = speed < 4 ? 0 : f.bounce / (1 + f.tires * speed * 0.0254f), j = (1 + e) * speed / (1 + inv); b.v = b.v + n * j; if (push) *push = j;
    const V2 t = left(n); const float slip = dot(b.v - surface, t) + b.spin * kBall * -1, jt = clampf(-slip / 3.5f, -f.grip * j, f.grip * j); b.v = b.v + t * jt; b.spin -= jt / (0.4f * kBall);
    if (speed > 7 && (b.last != part || b.quiet <= 0)) { say(part == -2 ? Kind::Flip : Kind::Wall, part, i, speed, b.p, m); b.last = (int16_t)part; b.quiet = 0.04f; }
}

bool Sim::touch(Ball& b, int i) {
    // The deepest touch is settled first; often that settles its neighbours as well.
    float deep = 1e-5f; const Edge* best = nullptr; V2 bn; int bat = -1; float batArm = 0; V2 batV; const int cx = std::clamp((int)std::floor(b.p.x), 0, table->width - 1), cy = std::clamp((int)std::floor(b.p.y + 1), 0, table->height - 1); const float base = b.layer ? table->floor1 : 0;
    for (int16_t q : table->cell[b.layer][cy * table->width + cx]) {
        const Edge& c = table->cols[(size_t)q]; if (c.part >= 0 && s.off[c.part]) continue; if (b.z - base > c.top) continue; V2 n; float d;
        if (c.shape == Shape::Line) { const V2 e = c.b - c.a, w = b.p - c.a; const float t = sat(dot(w, e) / dot(e, e)); n = w - e * t; d = len(n); if (d > kBall || d < 1e-6f) continue; n = n * (1 / d); }
        else if (c.shape == Shape::Dot) { n = b.p - c.a; const float l = len(n); d = l - c.r; if (d > kBall || l < 1e-6f) continue; n = n * (1 / l); }
        else { const V2 w = b.p - c.a; const float l = len(w); if (std::abs(l - c.r) > kBall || l < 1e-6f || turnIn(std::atan2(w.y, w.x), c.b.x) > c.b.y - c.b.x) continue; d = std::abs(l - c.r); n = w * ((l > c.r ? 1 : -1) / l); }
        if (c.oneWay) { const V2 way = table->parts[(size_t)c.part].dir; if (dot(b.v, way) > 0 || dot(n, way) < 0) continue; }
        if (kBall - d > deep) { deep = kBall - d; best = &c; bn = n; }
    }
    for (size_t k = 0; k < table->flips.size(); ++k) {
        const FlipDef& f = table->flips[k]; if (f.layer != b.layer || b.z - base > 0.9f) continue; const V2 w = b.p - f.at; if (dot(w, w) > (f.len + 1.3f) * (f.len + 1.3f)) continue; const float a = flipAngle((int)k), c = std::cos(a), sn = std::sin(a); const V2 l{w.x * c + w.y * sn, -w.x * sn + w.y * c}; const float side = l.y < 0 ? -1.f : 1.f, y = std::abs(l.y), kk = (f.r0 - f.r1) / f.len, ca = std::sqrt(1 - kk * kk), u = -kk * y + ca * l.x; V2 n; float d;
        if (u < 0) { d = std::sqrt(l.x * l.x + y * y); n = {l.x / d, y / d}; d -= f.r0; } else if (u > ca * f.len) { const float x = l.x - f.len; d = std::sqrt(x * x + y * y); n = {x / d, y / d}; d -= f.r1; } else { d = ca * y + kk * l.x - f.r0; n = {kk, ca}; } n.y *= side; if (kBall - d <= deep) continue;
        deep = kBall - d; best = nullptr; bat = (int)k; bn = {n.x * c - n.y * sn, n.x * sn + n.y * c}; const V2 at = b.p - bn * kBall - f.at; const float w0 = s.flip[k].w * (f.up > f.rest ? 1 : -1); batV = {-w0 * at.y, w0 * at.x}; batArm = at.x * bn.y - at.y * bn.x;
    }
    if (!best && bat < 0) return false; b.p = b.p + bn * deep;
    if (bat >= 0) {
        const FlipDef& f = table->flips[(size_t)bat]; Flip& g = s.flip[bat]; const float sg = f.up > f.rest ? 1 : -1, arm = batArm * sg; const bool stop = (g.a <= 0 && arm > 0) || (g.a >= span(f) && arm < 0); float j = 0; hit(b, i, bn, batV, Mat::Rubber, -2, stop ? 0 : arm * arm / kBatI, &j); if (!stop) g.w -= j * arm / kBatI; return true;
    }
    const float speed = -dot(b.v, bn); hit(b, i, bn, {}, best->mat, best->part, 0, nullptr); if (best->part < 0) return true; const Part& p = table->parts[(size_t)best->part]; float& cool = s.cool[best->part];
    switch (p.kind) {
        case Kind::Sling: { const V2 e = best->b - best->a; const float t = dot(b.p - best->a, e) / dot(e, e); if (speed > 9 && cool <= 0 && !s.dead && t > 0.12f && t < 0.88f) { cool = 0.09f; b.v = b.v + bn * std::max(0.f, p.power - std::max(0.f, dot(b.v, bn))); say(Kind::Sling, best->part, i, speed, b.p); } break; }
        case Kind::Bumper: if (speed > 5 && cool <= 0 && !s.dead) { cool = 0.06f; b.v = b.v + bn * std::max(0.f, p.power - std::max(0.f, dot(b.v, bn)) * 0.6f); say(Kind::Bumper, best->part, i, speed, b.p); } break;
        case Kind::Target: case Kind::Body: if (speed > 10 && cool <= 0) { cool = 0.12f; say(p.kind, best->part, i, speed, b.p); } break;
        case Kind::Drop: if (speed > 9) { s.off[best->part] = 1; say(Kind::Drop, best->part, i, speed, b.p); } break;
        case Kind::Gate: if (!best->oneWay && speed > 10 && cool <= 0) { cool = 0.2f; say(Kind::Gate, best->part, i, speed, b.p); } break;
        default: break;
    }
    return true;
}

// A table is never perfectly still: a ball at rest feels a small tremble, so it cannot stay balanced on the tip of a post.
void Sim::field(Ball& b, int i) {
    const float base = b.layer ? table->floor1 : 0; V2 a{0, 0}; const V2 was = b.p; const bool down = b.z <= base + 1e-3f && b.vz <= 0; if (b.quiet > 0) b.quiet -= kStep;
    if (down) { b.z = base; b.vz = 0; a = {s.push.x, s.push.y - gx_}; const float v = len(b.v); if (v > 0.02f) a = a - b.v * (std::min(1.6f, v / kStep * 0.5f) / v + 0.018f); b.spin *= 1 - 0.6f * kStep; if (b.rest > 0.8f && b.p.x < 18.9f) a.x += 4 * std::sin(kTau * b.rest); } else { a = {0, -gx_ / kRoll}; b.vz -= kGrav * kStep; }
    if (down) for (int16_t q : table->pulls) {
        const Part& p = table->parts[(size_t)q]; if (p.layer != b.layer) continue; const V2 d = p.at - b.p; const float l = len(d);
        if (p.kind == Kind::Magnet) { const float k = s.pull[q]; if (k == 0 || l > p.size) continue; const float x = l / p.size, f = k * p.power * (1 - x) * (1 - x * 0.5f) * smooth(l / 0.5f); a = a + d * (f / std::max(l, 1e-4f)) - b.v * (std::abs(k) * 7 * (1 - x) * (l < 1.1f ? 2.2f : 0.35f)); }
        else if (l < p.size && s.turn[q].w != 0) { const V2 floor{s.turn[q].w * d.y, -s.turn[q].w * d.x}; const V2 e = floor - b.v; const float m = len(e); if (m > 0.01f) a = a + e * (std::min(150.f, m * 9) * (2 / 7.f) * 1.6f / m); }
    }
    b.v = b.v + a * kStep; const float v2 = dot(b.v, b.v); if (v2 > 330 * 330) b.v = b.v * (330 / std::sqrt(v2)); b.p = b.p + b.v * kStep; b.z += b.vz * kStep; if (!down && b.z <= base && b.vz < 0) { b.z = base; if (b.vz < -14) say(Kind::Land, -1, i, -b.vz, b.p); b.vz = b.vz < -30 ? -b.vz * 0.24f : 0; }
    for (int k = 0; k < 4 && touch(b, i); ++k) {}
    const float v = len(b.v); b.rest = v < 1.2f ? b.rest + kStep : 0;
    // Things that are crossed rather than hit
    for (int16_t q : table->lanes) {
        const Part& p = table->parts[(size_t)q]; if (p.layer != b.layer || b.z - base > 0.7f) continue; const uint32_t bit = 1u << (q & 31); (void)bit; const V2 d = b.p - p.at;
        if (p.kind == Kind::Lane) { const bool in = p.power > 0 ? dot(d, d) < p.size * p.size : std::abs(dot(d, left(p.dir))) < p.size && std::abs(dot(d, p.dir)) < 0.3f; if (in && s.cool[q] <= 0) say(Kind::Lane, q, i, dot(b.v, p.dir), b.p); if (in) s.cool[q] = 0.12f; }
        else { const float now = dot(d, p.dir), old = dot(was - p.at, p.dir); if (std::abs(dot(d, left(p.dir))) > p.size || now * old > 0 || now == old) continue; if (p.kind == Kind::Spinner) { const float w = dot(b.v, p.dir) * 0.62f; Turn& t = s.turn[q]; t.w = std::abs(w) > std::abs(t.w) ? w : t.w; b.v = b.v * 0.985f; } else if (now > 0) { b.layer = 0; b.z = table->floor1; b.vz = 0; say(Kind::Fall, q, i, v, b.p); return; } }
    }
    if (b.z - base < 0.25f) for (int16_t q : table->holes) { const Part& p = table->parts[(size_t)q]; if (p.layer != b.layer || s.off[q]) continue; const float l = len(b.p - p.at); if (b.skip == q) { if (l > p.size + 0.7f) b.skip = -1; continue; } if (l < p.size && v < p.power) { b.where = At::Held; b.on = q; b.rest = 0; b.v = {}; say(Kind::Hole, q, i, v, b.p); return; } }
    if (down) for (size_t k = 0; k < table->strips.size(); ++k) {
        const Strip& t = table->strips[k]; if (t.rail || t.layer != b.layer) continue; const V2 o{t.p[0].x, t.p[0].y}, w = b.p - o; if (std::abs(w.x) > 2.5f || std::abs(w.y) > 2.5f) continue; const V2 dir = unit(V2{t.p[1].x - t.p[0].x, t.p[1].y - t.p[0].y}); const float now = dot(w, dir), old = dot(was - o, dir); if (old >= 0 || now < 0 || std::abs(dot(w, left(dir))) > t.half) continue;
        b.where = At::Strip; b.on = (int16_t)k; b.s = now; b.in = 0; if (t.enter >= 0) say(Kind::Enter, t.enter, i, dot(b.v, dir), b.p); return;
    }
    if (b.p.y < -0.9f) { b.where = At::Gone; say(Kind::Drain, -1, i, v, b.p); }
    if (b.p.x < -1.5f || b.p.x > kWide + 1.5f || b.p.y > kLong + 2.5f || b.p.x != b.p.x) { b.p = {9.3f, 24}; b.v = {}; b.z = 0; b.layer = 0; say(Kind::None, -1, i, 0, b.p); }        // cannot happen; counted by the tests
}

void Sim::strip(Ball& b, int i) {
    const Strip& t = table->strips[(size_t)b.on]; int k; t.at(b.s, &k); V2 a{0, -gx_}; V2 tan; float lat = 0, s0 = 0, rise = 0; V2 mid;
    // The nearest place on the middle line
    float bd = 1e9f; for (int q = std::max(0, k - 1); q <= std::min((int)t.p.size() - 2, k + 1); ++q) { const V2 p0{t.p[(size_t)q].x, t.p[(size_t)q].y}, e{t.p[(size_t)q + 1].x - p0.x, t.p[(size_t)q + 1].y - p0.y}; const float l2 = std::max(1e-6f, dot(e, e)), u = q == 0 ? std::min(1.f, dot(b.p - p0, e) / l2) : q == (int)t.p.size() - 2 ? std::max(0.f, dot(b.p - p0, e) / l2) : sat(dot(b.p - p0, e) / l2); const V2 c = p0 + e * u; const float d = len(b.p - c); if (d < bd) { bd = d; tan = e * (1 / std::sqrt(l2)); mid = c; const float ds = t.s[(size_t)q + 1] - t.s[(size_t)q]; s0 = t.s[(size_t)q] + ds * u; rise = (t.p[(size_t)q + 1].z - t.p[(size_t)q].z) / std::sqrt(l2); b.z = t.p[(size_t)q].z + (t.p[(size_t)q + 1].z - t.p[(size_t)q].z) * u; } }
    const float old = b.s; b.s = s0; a = a + tan * (-kGrav * kRoll * rise / (1 + rise * rise)) + s.push; const float v = len(b.v); if (v > 0.02f) a = a - b.v * (std::min(2.2f, v / kStep * 0.5f) / v + 0.05f); b.v = b.v + a * kStep; b.p = b.p + b.v * kStep;
    lat = dot(b.p - mid, left(tan)); const float room = std::max(0.02f, t.half - kBall); if (std::abs(lat) > room) { const V2 n = left(tan) * (lat > 0 ? -1.f : 1.f); b.p = b.p + n * (std::abs(lat) - room); hit(b, i, n, {}, Mat::Plastic, -1, 0, nullptr); }
    if (b.quiet > 0) b.quiet -= kStep; b.rest = v < 1.2f ? b.rest + kStep : 0; const float half = t.total() * t.madeAt; if (t.made >= 0 && !(b.in & 1) && old < half && b.s >= half) { b.in |= 1; say(Kind::Made, t.made, i, v, b.p); }
    if (b.s < 0 || (k == 0 && dot(b.p - V2{t.p[0].x, t.p[0].y}, tan) < 0)) { b.where = At::Field; b.on = -1; b.z = t.layer ? table->floor1 : 0; b.vz = 0; return; }
    if (b.s >= t.total() - 0.02f) { const V3 e = t.p.back(); if (t.next >= 0) { const float sp = dot(b.v, tan); b.where = At::Rail; b.on = (int16_t)t.next; b.s = 0.01f; b.vz = std::max(12.f, sp); } else { b.where = At::Field; b.on = -1; b.z = e.z; b.vz = 0; b.layer = t.up ? 1 : 0; } }
}

void Sim::rail(Ball& b, int i) {        // vz is the speed along the wire here
    const Strip& t = table->strips[(size_t)b.on]; const int k = t.find(b.s); const V3 e = t.p[(size_t)k + 1] - t.p[(size_t)k]; const V3 d = e * (1 / std::max(1e-5f, len(e))); float a = -kRoll * kGrav * (d.z + std::sin(rad(table->slope)) * d.y) - b.vz * 0.10f - (b.vz > 0 ? 3.5f : -3.5f); b.vz += a * kStep; b.vz = std::max(b.vz, b.s < 1.5f ? 9.f : 5.f); b.vz = std::min(b.vz, 120.f); const float old = b.s; b.s += b.vz * kStep; if (b.s < 0) { b.s = 0; b.vz = 10; }
    const V3 q = t.at(b.s); b.v = {d.x * b.vz, d.y * b.vz}; b.p = {q.x, q.y}; b.z = q.z; b.rest = std::abs(b.vz) < 1.2f ? b.rest + kStep : 0; const float half = t.total() * t.madeAt; if (t.made >= 0 && old < half && b.s >= half) say(Kind::Made, t.made, i, b.vz, b.p);
    if (b.s >= t.total() - 0.01f) { b.where = At::Field; b.on = -1; b.layer = (uint8_t)t.layer; b.spin = 0; b.vz = 0; const float sp = std::min(len(b.v), 40.f); b.v = unit(b.v) * sp; }
}

void Sim::clacks() {
    for (int i = 0; i < kBalls; ++i) for (int j = i + 1; j < kBalls; ++j) {
        Ball &a = s.ball[i], &b = s.ball[j]; if (a.where == At::Gone || b.where == At::Gone || a.where == At::Held || b.where == At::Held) continue; const bool ra = a.where == At::Rail, rb = b.where == At::Rail;
        if (ra || rb) { if (ra && rb && a.on == b.on && std::abs(a.s - b.s) < 2 * kBall) { Ball &f = a.s > b.s ? a : b, &g = a.s > b.s ? b : a; const float gap = 2 * kBall - (f.s - g.s); f.s += gap * 0.5f; g.s = std::max(0.f, g.s - gap * 0.5f); if (g.vz > f.vz) std::swap(f.vz, g.vz); } continue; }
        if (a.where != b.where || a.layer != b.layer || (a.where == At::Strip && a.on != b.on) || std::abs(a.z - b.z) > 0.9f) continue; const V2 d = b.p - a.p; const float l = len(d); if (l >= 2 * kBall || l < 1e-5f) continue; const V2 n = d * (1 / l); const float over = 2 * kBall - l; a.p = a.p - n * (over * 0.5f); b.p = b.p + n * (over * 0.5f); const float vn = dot(b.v - a.v, n); if (vn >= 0) continue; const float q = -vn * 0.5f * (1 + (vn < -5 ? 0.88f : 0)); a.v = a.v - n * q; b.v = b.v + n * q; if (vn < -8) say(Kind::Clack, -1, i, -vn, (a.p + b.p) * 0.5f);
    }
}

} // namespace sol
