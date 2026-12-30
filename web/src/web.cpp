// Solenoid for the browser - the bridge between the game and the page. The game is the Mac's own code; here it is given a renderer that only
// makes lists for WebGL, and a sound that only passes messages on. A second copy of the same program plays the music, in a worker.
#include "page.hpp"
#include "tree.hpp"
#include <cstdio>

#define JS(name) __attribute__((import_module("js"), import_name(#name))) extern "C"
#define OUT(name) extern "C" __attribute__((export_name(#name)))
JS(glyph) int js_glyph(int font, int px, int ch, float* to); JS(table) void js_table(int which); JS(snd) void js_snd(int what, double a, double b, double c, double d, double e, double f, double g); JS(shake) void js_shake(float strength, float seconds);
extern "C" void __wasm_call_ctors(); extern "C" const uint8_t letters_bin[];

namespace sol {
// The tall letters of the dot display, as the Mac draws them.
Board::Board() {} Board::~Board() {}
const Board::Shape& Board::shape(int size, char ch) {
    const int k = size << 8 | (uint8_t)ch; auto it = shapes_.find(k); if (it != shapes_.end()) return it->second; Shape o; const int want = size * 64 + std::clamp((int)(uint8_t)ch, 32, 95) - 32; const uint8_t* p = letters_bin; for (int i = 0; i < want; ++i) p += 5 + p[0] * p[1]; o.w = p[0]; o.h = p[1]; o.x = (int8_t)p[2]; o.y = (int8_t)p[3]; o.adv = p[4]; o.a.assign(p + 5, p + 5 + o.w * o.h); return shapes_[k] = std::move(o);
}

struct GV { float x, y, z, r, g, b, a, u, v; }; struct Glyph { float u0, v0, u1, v1, ox, oy, w, h, adv; bool ok; };
struct Shapes { uint32_t v, nv, ix, solid, moving, clear, box, nBox, tri, nTri; };
struct Frame { uint32_t uni, uniSize, pieces, nPieces, lamps, nLamps, bursts, nBursts, crowds, nCrowds, words, nWords, streaks, nStreaks, dots, table, balls, mirror, glow; };

struct Lists final : Renderer {
    void configure(int w, int h, bool, float, const Settings&) override { if (h != h_) glyphs_.clear(); w_ = w; h_ = h; }
    void load(int w) override { if (now_ == w || next_ == w || wanted_ == w) return; wanted_ = w; js_table(w); }
    bool ready(int w) const override { return now_ == w || next_ == w; }
    const Mesh* use(int w) override { if (next_ == w) { now_ = w; next_ = -1; mesh_ = std::move(coming_); } return now_ == w ? &mesh_ : nullptr; }
    // The page has fetched a table's light: its shapes are made here, given that light, and sorted for the ball to look through.
    Shapes* make(int w, const uint8_t* gi, int n) {
        if (w != wanted_) return nullptr; coming_ = shape(w, sol::table(w)); Mesh& m = coming_; if ((size_t)n != m.v.size() * 4) return nullptr; for (size_t i = 0; i < m.v.size(); ++i) std::memcpy(m.v[i].gi, gi + i * 4, 4);
        { std::vector<std::array<uint32_t, 3>> f(m.clear.size() / 3); std::memcpy(f.data(), m.clear.data(), m.clear.size() * 4); auto high = [&](const std::array<uint32_t, 3>& a) { return m.v[a[0]].z + m.v[a[1]].z + m.v[a[2]].z; }; std::stable_sort(f.begin(), f.end(), [&](auto& a, auto& b) { return high(a) < high(b); }); std::memcpy(m.clear.data(), f.data(), m.clear.size() * 4); }
        Tree tree(m.v, m.solid); box_ = std::move(tree.box); const size_t nt = m.solid.size() / 3; tri_.resize(nt * 16); auto four = [](const auto& a, int b) { return (uint32_t)(uint8_t)a[0] | (uint32_t)(uint8_t)a[1] << 8 | (uint32_t)(uint8_t)a[2] << 16 | (uint32_t)(uint8_t)b << 24; };
        flat_.resize(box_.size() * 8); for (size_t i = 0; i < box_.size(); ++i) { std::memcpy(&flat_[i * 8], box_[i].lo, 12); flat_[i * 8 + 3] = box_[i].a; std::memcpy(&flat_[i * 8 + 4], box_[i].hi, 12); flat_[i * 8 + 7] = box_[i].n; }
        for (size_t i = 0; i < nt; ++i) for (size_t k = 0; k < 3; ++k) { const Vert& q = m.v[m.solid[i * 3 + k]]; uint32_t* o = &tri_[i * 16 + k * 4]; std::memcpy(o, &q.x, 12); const signed char N[3] = {q.nx, q.ny, q.nz}; o[3] = four(N, q.mat); if (!k) { const uint8_t c[3] = {q.r, q.g, q.b}; tri_[i * 16 + 12] = four(c, q.a); } tri_[i * 16 + 13 + k] = four(q.gi, q.gi[3]); }
        ix_ = m.solid; ix_.insert(ix_.end(), m.moving.begin(), m.moving.end()); ix_.insert(ix_.end(), m.clear.begin(), m.clear.end()); out_ = {at(m.v), (uint32_t)m.v.size(), at(ix_), (uint32_t)m.solid.size(), (uint32_t)m.moving.size(), (uint32_t)m.clear.size(), at(flat_), (uint32_t)box_.size(), at(tri_), (uint32_t)nt}; return &out_;
    }
    void made() { box_ = {}; tri_ = {}; flat_ = {}; ix_ = {}; Mesh& m = coming_; m.v = {}; m.solid = {}; m.moving = {}; m.clear = {}; next_ = wanted_; wanted_ = -1; } void lost() { wanted_ = -1; } void forget() { now_ = next_ = wanted_ = -1; }
    float width() const override { return h_ ? 720.f * w_ / h_ : 1280.f; }
    void begin() override { words_.clear(); streaks_.clear(); scene.pieces.clear(); scene.lamps.clear(); scene.bursts.clear(); scene.crowds.clear(); scene.u.res = {(float)w_, (float)h_}; scene.u.aspect = (float)w_ / std::max(1, h_); scene.u.peak = 1; }
    float text(Font, float, float x, float, const std::string&, Col, float, float) override { return x; } float measure(Font, float, const std::string&, float) override { return 0; } void quad(V2, V2, V2, V2, Col, Col) override {} void rect(float, float, float, float, Col) override {} void line(V2, V2, float, Col) override {} void glass(float, float, float, float, float, float, int) override {}
    void dots(const uint32_t* px, int, int) override { dots_ = px; }
    const Glyph* glyph(Font f, int px, uint16_t ch) { const uint32_t k = (uint32_t)f << 28 | (uint32_t)px << 16 | ch; auto it = glyphs_.find(k); if (it == glyphs_.end()) { Glyph g{}; const int got = js_glyph((int)f, px, ch, &g.u0); if (got < 0) { full_ = true; return nullptr; } g.ok = got > 0; it = glyphs_.emplace(k, g).first; } return it->second.ok ? &it->second : nullptr; }
    static const std::vector<uint16_t>& utf16(const std::string& s) { static std::vector<uint16_t> o; o.clear(); for (size_t i = 0; i < s.size();) { const uint8_t c = (uint8_t)s[i]; uint32_t v; int n; if (c < 0x80) v = c, n = 1; else if (c >> 5 == 6) v = c & 31, n = 2; else if (c >> 4 == 14) v = c & 15, n = 3; else v = '?', n = 1; for (int k = 1; k < n && i + (size_t)k < s.size(); ++k) v = v << 6 | ((uint8_t)s[i + (size_t)k] & 63); o.push_back((uint16_t)v); i += (size_t)n; } return o; }
    void word(Font f, float size, V3 at, const std::string& s, Col c, float track) override {
        const Uni& u = scene.u; const V3 R{u.right.x, u.right.y, u.right.z}, U{u.up.x, u.up.y, u.up.z}; int px = std::max(12, (int)std::lround(size * h_ * 0.022f)); if (px > 120) px = px / 8 * 8; const float k = size / px; float w = 0; for (uint16_t ch : utf16(s)) { const Glyph* g = glyph(f, px, ch); if (g) w += g->adv * k + track; } w -= track; float pen = -w / 2; auto v = [&](float x, float y, float a, float b) { const V3 p = at + R * x + U * y; words_.push_back({p.x, p.y, p.z, c.r, c.g, c.b, c.a, a, b}); };
        for (uint16_t ch : utf16(s)) { const Glyph* g = glyph(f, px, ch); if (!g) continue; if (g->w > 0) { const float x0 = pen + g->ox * k, x1 = x0 + g->w * k, y0 = -g->oy * k, y1 = y0 - g->h * k; v(x0, y0, g->u0, g->v0); v(x1, y0, g->u1, g->v0); v(x1, y1, g->u1, g->v1); v(x0, y0, g->u0, g->v0); v(x1, y1, g->u1, g->v1); v(x0, y1, g->u0, g->v1); } pen += g->adv * k + track; }
    }
    void streak(V3 a, V3 b, float wide, Col c, float ca, float cb) override { const Uni& u = scene.u; const V3 f{u.fwd.x, u.fwd.y, u.fwd.z}; const V3 n = unit(cross(b - a, f)) * wide; auto v = [&](V3 p, float x, float k) { streaks_.push_back({p.x, p.y, p.z, c.r, c.g, c.b, c.a * k, x, 0}); }; v(a + n, -1, ca); v(b + n, -1, cb); v(b - n, 1, cb); v(a + n, -1, ca); v(b - n, 1, cb); v(a - n, 1, ca); }
    void draw(void*, void*) override {}
    // Everything one picture needs. The table is seen three times: from the eye, from under the glass, and small and flat for soft reflections.
    Frame* frame() {
        uni_[0] = uni_[1] = uni_[2] = scene.u; { Uni& v = uni_[1]; const simd_float4x4 flip = {{{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, -1, 0}, {0, 0, 0, 1}}}; v.vp = simd_mul(scene.u.vp, flip); v.eye.z = -v.eye.z; v.res = {(float)(w_ / 2), (float)(h_ / 2)}; } { Uni& v = uni_[2]; v.mirror = 0; const float W = kArtW, H = kArtH; v.vp = simd_float4x4{{{2 / W, 0, 0, 0}, {0, 2 / H, 0, 0}, {0, 0, -0.1f, 0}, {-1 - kArtX * 2 / W, -1 - kArtY * 2 / H, 0.5f, 1}}}; }
        f_ = {(uint32_t)(uintptr_t)uni_, sizeof(Uni), at(scene.pieces), (uint32_t)scene.pieces.size(), at(scene.lamps), (uint32_t)scene.lamps.size(), at(scene.bursts), (uint32_t)scene.bursts.size(), at(scene.crowds), (uint32_t)scene.crowds.size(), at(words_), (uint32_t)words_.size(), at(streaks_), (uint32_t)streaks_.size(), (uint32_t)(uintptr_t)dots_, (uint32_t)now_, (uint32_t)scene.u.nBalls, scene.u.mirror > 0, scene.u.glow > 0}; dots_ = nullptr; if (full_) { full_ = false; glyphs_.clear(); js_glyph(-1, 0, 0, nullptr); } return &f_;
    }
private:
    template <class T> static uint32_t at(const std::vector<T>& v) { return (uint32_t)(uintptr_t)v.data(); }
    int w_ = 0, h_ = 0, now_ = -1, next_ = -1, wanted_ = -1; Mesh mesh_, coming_; std::vector<Box> box_; std::vector<uint32_t> flat_, tri_, ix_; Shapes out_{}; Frame f_{}; Uni uni_[3]; std::vector<GV> words_, streaks_; std::unordered_map<uint32_t, Glyph> glyphs_; const uint32_t* dots_ = nullptr; bool full_ = false;
};

static Heard readEars(const uint8_t* p) { uint32_t n[3]; std::memcpy(n, p, 12); p += 12; Heard h; h.curves.assign(p, p + n[0]); p += n[0]; h.bands.assign(p, p + n[1]); p += n[1]; h.chords.resize(n[2]); std::memcpy(h.chords.data(), p, n[2] * 5); return h; }
static int indexOf(const Track* t) { return (int)(t - tracks().data()); }
struct Messages final : Sound {
    std::array<std::unique_ptr<Heard>, 8> ears;
    void music(const Track* t, Leg l, double beat, float fade) override { js_snd(0, indexOf(t), l.at, l.from, l.lo, l.hi, beat, fade); } void leg(Leg l) override { js_snd(1, l.at, l.from, l.lo, l.hi, 0, 0, 0); } void stop() override { js_snd(2, 0, 0, 0, 0, 0, 0, 0); }
    void sync(double beat, float open, const Roll& r, bool dying) override { js_snd(3, beat, open, r.wood, r.wire, r.pan, r.pull, dying); } void say(const Note& n) override { js_snd(4, (int)n.what, n.degree, n.strength, n.pan, n.count, 0, 0); } void world(int w) override { js_snd(5, w, 0, 0, 0, 0, 0, 0); }
    void gains(float m, float f, bool inTime, bool calls) override { if (m == m_ && f == f_ && inTime == t_ && calls == c_) return; m_ = m; f_ = f; t_ = inTime; c_ = calls; js_snd(6, m, f, inTime, calls, 0, 0, 0); } const Heard* heard(const Track* t) override { return ears[(size_t)indexOf(t)].get(); }
private: float m_ = -1, f_ = -1; bool t_ = false, c_ = false;
};
static Lists* R; static Messages* S; Game* G;
} // namespace sol
using namespace sol;

// ---- the game, on the page
OUT(boot) void boot() { __wasm_call_ctors(); }
OUT(start) void start(bool fingers) { R = new Lists; S = new Messages; R->configure(1280, 720, false, 1, {}); G = new Game(*R, *S, ""); G->fingers = fingers; G->go(G->screen); }
OUT(size) void size(int w, int h) { R->configure(w, h, false, 1, G->set); }
OUT(shapes) Shapes* shapes(int w, const uint8_t* gi, int n) { return R->make(w, gi, n); } OUT(made) void made() { R->made(); } OUT(lost) void lost() { R->lost(); } OUT(forget) void forget() { R->forget(); }
OUT(ears) void ears(int track, const uint8_t* p) { S->ears[(size_t)track] = std::make_unique<Heard>(readEars(p)); }
OUT(step) void step(double now) { G->update(now); for (const Shake& s : G->shakes) js_shake(s.strength, s.seconds); G->shakes.clear(); }
OUT(draw) Frame* draw() { G->draw(); return R->frame(); }
OUT(key) void key(int k, int down, double when) { G->key((Key)k, down != 0, when); } OUT(pull) void pull(float v) { G->pull(v); } OUT(type) void type(int c) { G->type((char)c); } OUT(away) void away() { G->focusLost(); } OUT(save) void save() { G->save(); }
OUT(pad) void pad(int kind) { if (G->pad == kind) return; G->pad = kind; Page::again(); }
OUT(screen) int screen() { return (int)G->screen; } OUT(swap) int swapOf() { return G->set.swap; }

// ---- the music, in the worker
static Synth* Y; static std::array<std::shared_ptr<Samples>, 8> pcm; static std::array<Ears, 8> heardIn; static float block[1024 * 2]; static Samples got;
OUT(s_boot) void s_boot() { __wasm_call_ctors(); Y = new Synth; }
OUT(s_room) int16_t* s_room(int frames) { got = {}; got.resize((size_t)frames * 2); return got.data(); }
OUT(s_notes) void s_notes() { const size_t first = firstBeat(got); auto n = std::make_shared<std::vector<float>>(); for (size_t i = first; i < got.size() / 2; ++i) n->push_back((float)got[i * 2] / 32768); got = {}; Y->notes = n; }
OUT(s_give) void s_give(int t) { const size_t first = firstBeat(got); if (got.size() / 2 <= first + kPcm) return; got.erase(got.begin(), got.begin() + (ptrdiff_t)((first - kLead) * 2)); pcm[(size_t)t] = std::make_shared<Samples>(std::move(got)); got = {}; Y->give(&tracks()[(size_t)t], pcm[(size_t)t], heardIn[(size_t)t]); }
OUT(s_ears) void s_ears(int t, const uint8_t* p) { heardIn[(size_t)t] = std::make_shared<Heard>(readEars(p)); if (pcm[(size_t)t]) Y->give(&tracks()[(size_t)t], pcm[(size_t)t], heardIn[(size_t)t]); }
OUT(s_drop) void s_drop(int t) { pcm[(size_t)t] = nullptr; }
OUT(s_music) void s_music(int t, double at, double from, double lo, double hi, double beat, float fade) { Y->music(&tracks()[(size_t)t], pcm[(size_t)t], heardIn[(size_t)t], {at, from, lo, hi}, beat, fade); Y->playing = true; }
OUT(s_leg) void s_leg(double at, double from, double lo, double hi) { Y->leg({at, from, lo, hi}); } OUT(s_stop) void s_stop() { Y->ease = 0.0008f; Y->playing = false; } OUT(s_world) void s_world(int w) { Y->world = w; }
OUT(s_sync) void s_sync(float open, float wood, float wire, float pan, float pull, int braking) { Y->playing = true; Y->open = open; Y->roll = {wood, wire, pan, pull}; Y->braking = braking != 0; }
OUT(s_say) void s_say(int what, int degree, float k, float pan, int count) { if (Y->soundGain > 0.001f) Y->say({(Say)what, degree, k, pan, count}); }
OUT(s_gains) void s_gains(float m, float f, int inTime, int calls) { Y->musicGain = m; Y->soundGain = f; Y->inTime = inTime != 0; Y->calls = calls != 0; }
OUT(s_beat) double s_beat() { return Y->beat(); } OUT(s_seek) void s_seek(double b) { Y->seek(b); } OUT(s_speed) void s_speed(float v) { Y->speed = v; } OUT(s_bpm) float s_bpm() { return Y->bpm(); } OUT(s_waiting) int s_waiting() { return Y->waiting(); } OUT(s_render) float* s_render(int frames) { Y->render(block, frames); return block; }
