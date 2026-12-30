#include "synth.hpp"

namespace sol {

constexpr float kDt = 1.f / kRate; constexpr int kEcho = 1 << 16;
static inline float sin1(float p) { p -= std::floor(p); p = p * 2 - 1; const float y = 4 * p * (1 - std::abs(p)); return -(0.225f * (y * std::abs(y) - y) + y); }        // sine of p turns
static inline float knee(float x) { const float a = std::abs(x); if (a <= 0.62f) return x; const float y = 0.62f + 0.36f * std::tanh((a - 0.62f) / 0.36f); return x < 0 ? -y : y; }        // straight until loud, then rounds off

void Deck::render(float* L, float* R, float rate) {
    const float bt = kBlk * kDt, g0 = gain; gain = goal > gain ? std::min(goal, gain + slope * bt) : std::max(goal, gain - slope * bt); if (!track) return; const double was = beat; beat += (double)rate * track->bpm / 60 * bt; if (!pcm) return;
    // Blend early, so that the new part is already there in full when its first beat strikes.
    const double ahead = 0.016 * track->bpm / 60, step = (double)rate * kPcm / kRate, last = (double)(pcm->size() / 2) - 4; const double want = kLead + road.where(was + ahead) * per_ - ahead * per_; if (std::abs(want - pos_) > kPcm * 0.03) hop(std::max(1.0, want), true);
    const int16_t* d = pcm->data(); const float i0 = in_; in_ = std::min(1.f, in_ + bt / 0.25f); const float hold = std::min(1.f, rate / 0.12f);        // a track that has slowed to a stop must be silent, not stuck on one value
    for (int i = 0; i < kBlk; ++i) {
        const double p = std::clamp(pos_, 1.0, last); const size_t j = (size_t)p * 2; const float f = (float)(p - std::floor(p)), w0 = f * (-0.5f + f - 0.5f * f * f), w1 = 1 + f * f * (1.5f * f - 2.5f), w2 = f * (0.5f + 2 * f - 1.5f * f * f), w3 = f * f * (0.5f * f - 0.5f);
        float l = d[j - 2] * w0 + d[j] * w1 + d[j + 2] * w2 + d[j + 4] * w3, r = d[j - 1] * w0 + d[j + 1] * w1 + d[j + 3] * w2 + d[j + 5] * w3;
        if (since_ < (ring_ ? 43200 : 720)) { const double o = std::clamp(old_, 1.0, last); const size_t m = (size_t)o * 2; const float q = (float)(o - std::floor(o)), s = smooth((float)since_ / 720), z = 1 - (float)since_ / 43200, e = 1 - s + (ring_ ? s * 0.2f * z * z : 0); l = l * s + (d[m] + (d[m + 2] - d[m]) * q) * e; r = r * s + (d[m + 1] + (d[m + 3] - d[m + 1]) * q) * e; old_ += step; ++since_; }
        const float t = (float)i / kBlk, g = (g0 + (gain - g0) * t) * (i0 + (in_ - i0) * t) * hold / 32768; L[i] += l * g; R[i] += r * g; pos_ += step;
    }
}

Synth::Synth() { for (int i = 0; i < 8; ++i) room_[i].assign((size_t)kLen[i], 0.f); for (auto& e : echo_) e.assign(kEcho, 0.f); }

void Synth::music(const Track* t, Pcm p, Ears e, Leg l, double at, float fade) { next_ = {true, t, std::move(p), std::move(e), l, std::max(0.02f, fade), at}; playing = true; braking = false; ease = 0.0008f; Deck& other = deck_[cur_ ^ 1]; if (other.gain > 0) { other.goal = 0; other.slope = 25; } }

// Where each recording lies in the file, how long it is, how high it rings (0: a drum) and how loud it should be. The first three come from tools/notes.mm.
struct Take { float from, len, f, gain; }; static const Take kTake[] = {{0.0000f, 1.9f, 499.11f, 1.5f}, {1.9340f, 1.7f, 755.36f, 1.5f}, {3.6680f, 2.6f, 519.77f, 1.5f}, {6.3020f, 1.3f, 524.60f, 1.7f}, {7.6361f, 2.4f, 1046.47f, 1.4f}, {10.0701f, 2.2f, 2111.86f, 1.3f}, {12.3041f, 3.4f, 1181.80f, 1.7f}, {15.7381f, 0.8f, 0, 1.3f}, {16.5721f, 1.6f, 0, 1.5f}, {18.2061f, 0.3f, 0, 1.2f}, {18.5401f, 0.6f, 0, 1.5f}};
// The chord that is playing now, or will be when the note is due. A note that lands together with a new chord belongs to the new one.
const std::array<uint8_t, 5>& Synth::chord(int wait) const {
    static const std::array<uint8_t, 5> plain = {0, 3, 5, 7, 10}; const Deck& k = deck_[cur_]; if (!k.ears || !k.track || k.ears->chords.empty()) return plain; const double b = k.road.peek(k.beat + wait * (double)kDt * k.track->bpm / 60 + 0.03); return k.ears->chords[(size_t)std::clamp((int)(b / 2), 0, (int)k.ears->chords.size() - 1)];
}
static inline float hertz(float key) { return 440.f * std::exp2((key - 69) / 12.f); }
// A step of the chord as a pitch. Five steps make an octave.
float Synth::pitch(int d, int wait) const { const int o = d >= 0 ? d / 5 : -((4 - d) / 5), i = d - o * 5; return hertz(60 + 12 * o + (float)chord(wait)[(size_t)i]); }
// The tone of the chord that lies closest to this one, in any octave. Whatever the machine is made of, it rings in tune.
float Synth::near(float f) const { float best = f, gap = 9; for (uint8_t q : chord(0)) { float g = hertz(24 + (float)q); g *= std::exp2(std::round(std::log2(f / g))); const float d = std::abs(std::log2(f / g)); if (d < gap) gap = d, best = g; } return best; }
int Synth::untilGrid(double g) const { const Deck& k = deck_[cur_]; if (!inTime || !playing || !k.pcm || !k.track || g <= 0) return 0; const double spb = 60.0 / k.track->bpm * kRate; const double b = k.beat, late = 0.045 * k.track->bpm / 60; auto wait = [&](double q) { return std::max(0.0, (std::ceil((b - late) / q) * q - b) * spb); }; double w = wait(g); if (w > 0.085 * kRate) w = wait(g / 2); return (int)w; }        // never so long that a hit feels late

Synth::Shot& Synth::shot(Tone t, float f, float amp, int wait, float len, float send, float pan) {
    if (t == Tone::Kalimba && f > 612) t = Tone::KalimbaHigh; Shot* s = &shots_[0]; float best = -1; for (Shot& o : shots_) { const float v = o.tone == Tone::None ? 1e9f : o.wait > 0 ? 0 : o.t / o.len; if (v > best) best = v, s = &o; } *s = {}; s->tone = t; s->f = f; s->amp = amp; s->wait = wait; s->len = len; s->send = send; s->pan = clampf(pan, -0.8f, 0.8f); return *s;
}

// Each table has its own instruments: thumb piano and harp in the sea, soft synthesizer and glass for the eclipse, bars of wood and steel in the watch.
struct Band { int low, high, lift, liftHigh; float amp, ampHigh; };
static const Band kBand[4] = {{0, 2, 0, 0, 1, 1}, {16, 4, -5, 0, 1.25f, 1}, {3, 5, 0, 5, 1.1f, 0.62f}, {4, 6, 0, 0, 1, 0.8f}};
// One note with the song. Several within one step of the beat become the last of them, so a ball between three bumpers plays a melody and not a rattle.
void Synth::tune(int d, float amp, float len, float pan, bool high) {
    if (!calls) return; const Band& b = kBand[std::clamp(world, 0, 3)]; const double fast = bpm() > 140 ? 0.5 : 0.25; const int w = untilGrid(fast), at = d + (high ? b.liftHigh : b.lift); for (Shot& o : shots_) if (o.melodic && o.wait > 0) { o.f = pitch(at, o.wait); o.pan = clampf(pan, -0.8f, 0.8f); o.amp = std::max(o.amp, amp); return; }
    shot((Tone)(high ? b.high : b.low), pitch(at, w), amp * (high ? b.ampHigh : b.amp), w, len, 0.42f, pan).melodic = true;
}
void Synth::run(int from, int many, int step, float amp, double gap, int wait, float len, bool high) { if (!calls) return; const Band& b = kBand[std::clamp(world, 0, 3)]; const float spb = 60 / bpm() * kRate; for (int i = 0; i < many; ++i) { const int w = wait + (int)(spb * gap * i); shot((Tone)(high ? b.high : b.low), pitch(from + i * step + (high ? b.liftHigh : b.lift), w), amp * (1 - 0.35f * (float)i / (float)many) * (high ? b.ampHigh : b.amp), w, len, 0.55f, i & 1 ? 0.45f : -0.45f); } }
void Synth::pad(int from, float amp, float len, int wait) { if (!calls) return; for (int i = 0; i < 4; ++i) shot(Tone::Glass, pitch(from + i * 2 - (i == 3 ? 1 : 0), wait), amp * (1 - 0.12f * i), wait, len, 0.6f, -0.45f + 0.3f * i); }

void Synth::say(const Note& n) {
    const float g = n.strength, p = n.pan, fast = bpm() > 140 ? 0.5f : 0.25f; auto fresh = [&](float gap) { int64_t& t = saidAt_[(int)n.what]; if (now_ - t < (int64_t)(gap * kRate) && t) return false; t = now_; return true; };
    switch (n.what) {
        // ---- the machine
        case Say::FlipUp: knock(0.40f * g); click(2700, 0.15f * g, 0.026f, p); click(820, 0.30f * g, 0.040f, p); shot(Tone::Log, 1.42f * vary(0.03f), 0.23f * g, 0, 0.16f, 0.05f, p); break;
        case Say::FlipDown: knock(0.13f * g); click(1650, 0.085f * g, 0.022f, p); shot(Tone::Log, 1.08f * vary(0.03f), 0.12f * g, 0, 0.14f, 0.04f, p); break;
        case Say::Bumper: { if (!fresh(0.03f)) break; push(0.10f); knock(0.75f * g); click(1350, 0.24f * g, 0.045f, p); shot(Tone::Drum, 1.55f * vary(0.03f), 0.24f * g, 0, 0.45f, 0.10f, p); shot(Tone::Thump, near(74), 0.26f * g, 0, 0.16f, 0.02f, p * 0.4f); if (now_ - chainAt_ > (int64_t)(1.2f * kRate)) chain_ = 0; chainAt_ = now_; static const int up[8] = {2, 4, 5, 7, 6, 9, 7, 10}; tune(up[chain_++ & 7], 0.30f * g, 0.95f, p); break; }
        case Say::Sling: if (!fresh(0.03f)) break; push(0.06f); knock(0.45f * g); click(3000, 0.21f * g, 0.022f, p); shot(Tone::Wood, 1.12f * vary(0.04f), 0.26f * g, 0, 0.2f, 0.08f, p); tune(p < 0 ? 1 : 3, 0.17f * g, 0.7f, p); break;
        case Say::Target: push(0.07f); knock(0.22f * g); click(3700, 0.16f * g, 0.016f, p); shot(Tone::Wood, 1.55f * vary(0.05f), 0.20f * g, 0, 0.16f, 0.10f, p); tune(5 + n.degree % 5, 0.26f * g, 1.1f, p, true); break;
        case Say::Drop: push(0.12f); knock(0.70f * g); click(2050, 0.18f * g, 0.030f, p); shot(Tone::Log, 0.86f * vary(0.03f), 0.46f * g, 0, 0.35f, 0.12f, p); tune(n.degree % 5 - 5 + 5 * (n.count & 1), 0.28f * g, 1.2f, p); break;
        case Say::Spinner: { if (now_ - spinAt_ > (int64_t)(0.5f * kRate)) spins_ = 0; if (now_ - spinAt_ < (int64_t)(0.028f * kRate)) break; spinAt_ = now_; ++spins_; click(4300, 0.060f * g, 0.007f, p); steel(2300, 0.022f * g, 0.05f, p); if (spins_ & 1) tune((int)(2 + 8 * g) - (spins_ >> 2) % 3, 0.10f + 0.06f * g, 0.5f, p, true); break; }
        case Say::Lane: click(5200, 0.055f * g, 0.006f, p); tune(4 + n.degree, 0.19f * g, 0.9f, p, true); break;
        case Say::Gate: if (fresh(0.05f)) { steel(3000, 0.030f * g, 0.10f, p); click(4600, 0.035f * g, 0.008f, p); } break;
        case Say::Wall: if (!fresh(0.012f)) break; switch (n.count) { case 0: steel(1850, 0.055f * g, 0.10f, p); click(3900, 0.045f * g, 0.010f, p); break; case 1: shot(Tone::Log, 1.30f * vary(0.06f), 0.17f * g, 0, 0.2f, 0.08f, p); knock(0.10f * g); break; case 2: case 3: shot(Tone::Thump, near(150), 0.10f * g, 0, 0.055f, 0.03f, p); click(620, 0.10f * g, 0.024f, p); break; default: click(2300, 0.085f * g, 0.014f, p); shot(Tone::Wood, 1.8f * vary(0.05f), 0.06f * g, 0, 0.1f, 0.06f, p); break; } break;
        case Say::Clack: if (fresh(0.012f)) { steel(3350, 0.105f * g, 0.050f, p); click(6200, 0.075f * g, 0.005f, p); } break;
        case Say::Land: knock(0.26f * g); shot(Tone::Log, 1.15f * vary(0.05f), 0.24f * g, 0, 0.22f, 0.06f, p); break;
        case Say::Hole: push(0.10f); knock(0.42f * g); shot(Tone::Log, 0.78f, 0.32f * g, 0, 0.4f, 0.10f, p); shot(Tone::Frame, 0.9f, 0.22f * g, 0, 0.5f, 0.15f, p); break;
        case Say::Kick: push(0.12f); knock(0.80f * g); click(1700, 0.24f * g, 0.040f, p); shot(Tone::Air, 700, 0.13f * g, 0, 0.26f, 0.20f, p); shot(Tone::Log, 1.2f, 0.28f * g, 0, 0.2f, 0.06f, p); break;
        case Say::Launch: push(0.10f); knock(0.55f + 0.35f * g); click(1500, 0.20f, 0.034f, 0.6f); shot(Tone::Air, 460 + 420 * g, 0.12f + 0.10f * g, 0, 0.55f, 0.35f, 0.5f); steel(1450, 0.045f, 0.32f, 0.6f); break;
        case Say::Drain: push(0.20f); shot(Tone::Log, 0.70f, 0.30f, 0, 0.6f, 0.12f, 0); shot(Tone::Thump, near(58), 0.30f, 0, 0.5f, 0.06f, 0); knock(0.4f); shot(Tone::Air, 220, 0.12f, 0, 0.9f, 0.5f, 0); if (n.count) run(4, 3, -2, 0.20f, fast * 2, untilGrid(fast), 1.6f); break;
        case Say::Nudge: knock(0.85f); shot(Tone::Log, 0.62f, 0.30f, 0, 0.35f, 0.06f, p); shot(Tone::Frame, 0.7f, 0.22f, 0, 0.4f, 0.05f, p); break;
        case Say::Raise: for (int i = 0; i < 3; ++i) { shot(Tone::Log, 1.1f + 0.08f * i, 0.20f, (int)(kRate * 0.045f * i), 0.2f, 0.06f, -0.2f + 0.2f * i); } knock(0.4f); click(1500, 0.14f, 0.04f, 0); break;
        // ---- what it is worth
        case Say::Shot: push(0.16f); shot(Tone::Air, 760, 0.10f, 0, 0.4f, 0.4f, p); run(n.degree, 3, 2, 0.27f * g, fast * 0.5f, untilGrid(fast), 1.2f); break;
        case Say::Combo: { push(0.20f); const int c = std::min(n.count, 8); shot(Tone::Air, 640 + 90.f * c, 0.12f, 0, 0.5f, 0.4f, p); run(c, 3 + c / 2, 2, 0.26f, fast * 0.5f, untilGrid(fast), 1.3f, c > 2); break; }
        case Say::Lanes: case Say::Skill: push(0.24f); shot(Tone::Air, 900, 0.15f, 0, 0.6f, 0.5f, p); run(0, n.what == Say::Skill ? 7 : 5, 1, 0.28f, fast * 0.5f, untilGrid(fast), 1.6f); if (n.what == Say::Skill) pad(0, 0.10f, 2.2f, 0); break;
        case Say::Lit: push(0.10f); run(5, 2, 4, 0.20f, fast, untilGrid(fast), 1.6f, true); break;
        case Say::Lock: push(0.26f); shot(Tone::Thump, near(44), 0.36f, 0, 0.8f, 0.12f, 0); shot(Tone::Drum, 0.9f, 0.34f, 0, 1.4f, 0.2f, 0); run(5 * (n.count - 1), 4, 1, 0.26f, fast, untilGrid(fast), 1.8f); pad(n.count - 1, 0.10f, 2.6f, 0); break;
        case Say::FeatHit: push(0.20f); shot(Tone::Drum, 1.0f, 0.36f, 0, 1.2f, 0.16f, p); shot(Tone::Thump, near(52), 0.28f, 0, 0.5f, 0.06f, 0); run(n.count, 3, 2, 0.24f, fast * 0.5f, untilGrid(fast), 1.4f); break;
        case Say::ModeOn: push(0.36f); shot(Tone::Air, 380, 0.20f, 0, 1.7f, 0.7f, 0); shot(Tone::Thump, near(38), 0.44f, 0, 1.0f, 0.14f, 0); shot(Tone::Drum, 0.75f, 0.38f, 0, 1.8f, 0.3f, 0); run(0, 6, 1, 0.24f, fast, untilGrid(fast * 2), 2.0f); pad(0, 0.12f, 3.2f, 0); break;
        case Say::ModeStep: push(0.18f); run(n.count, 4, 1, 0.26f, fast * 0.5f, untilGrid(fast), 1.4f); break;
        case Say::ModeWon: case Say::Feat: push(0.40f); shot(Tone::Drum, 0.8f, 0.44f, 0, 1.9f, 0.3f, 0); shot(Tone::Thump, near(38), 0.46f, 0, 1.0f, 0.12f, 0); shot(Tone::Air, 420, 0.22f, 0, 1.4f, 0.6f, 0); run(0, 9, 1, 0.28f, fast * 0.5f, untilGrid(fast), 2.2f); run(5, 4, 2, 0.16f, fast, untilGrid(fast * 2), 2.4f, true); pad(0, 0.13f, 3.4f, 0); break;
        case Say::ModeLost: push(0.12f); run(5, 4, -2, 0.17f, fast, untilGrid(fast), 1.6f); shot(Tone::Air, 260, 0.12f, 0, 1.2f, 0.5f, 0); break;
        case Say::Multi: case Say::Wizard: push(0.46f); shot(Tone::Air, 1500, 0.24f, 0, 1.7f, 0.7f, 0); shot(Tone::Thump, near(33), 0.58f, 0, 1.4f, 0.2f, 0); shot(Tone::Drum, 0.7f, 0.50f, 0, 2.2f, 0.35f, 0); run(10, 5, -2, 0.18f, fast * 0.5f, 0, 2.0f, true); run(0, 10, 1, 0.27f, fast * 0.5f, untilGrid(fast * 2), 2.4f); pad(0, 0.14f, 4.0f, 0); break;
        case Say::Jackpot: push(0.42f); shot(Tone::Drum, 0.85f, 0.46f, 0, 1.8f, 0.28f, 0); shot(Tone::Thump, near(40), 0.46f, 0, 0.9f, 0.12f, 0); shot(Tone::Air, 520, 0.20f, 0, 1.0f, 0.5f, 0); run(std::min(n.count, 5), 7, 1, 0.29f, fast * 0.5f, untilGrid(fast), 2.0f); pad(std::min(n.count, 4), 0.12f, 2.6f, 0); break;
        case Say::SuperLit: push(0.16f); run(0, 5, 2, 0.20f, fast, untilGrid(fast * 2), 2.2f, true); break;
        case Say::Super: case Say::WizardWon: push(0.52f); shot(Tone::Drum, 0.66f, 0.56f, 0, 2.6f, 0.4f, 0); shot(Tone::Thump, near(32), 0.60f, 0, 1.6f, 0.2f, 0); shot(Tone::Air, 340, 0.26f, 0, 2.2f, 0.7f, 0); run(0, 12, 1, 0.29f, fast * 0.5f, untilGrid(fast), 2.6f); run(5, 6, 2, 0.17f, fast, untilGrid(fast * 2), 3.0f, true); pad(0, 0.15f, 4.5f, 0); break;
        case Say::Extra: push(0.4f); for (int i = 0; i < 2; ++i) shot(Tone::Log, 0.62f, 0.60f, (int)(kRate * 0.11f * i), 0.5f, 0.10f, 0); knock(0.9f); run(0, 8, 1, 0.24f, fast * 0.5f, untilGrid(fast), 2.2f, true); pad(0, 0.10f, 3.0f, 0); break;        // the knocker inside the case
        case Say::Save: push(0.14f); shot(Tone::Air, 540, 0.14f, 0, 0.7f, 0.5f, 0); run(2, 3, 2, 0.20f, fast * 0.5f, untilGrid(fast), 1.3f); break;
        case Say::Tick: click(3800, 0.05f, 0.008f, 0); if (calls) shot(Tone::Vibes, pitch(std::min(n.degree, 14) - 2, 0), 0.15f, 0, 0.6f, 0.35f, n.degree & 1 ? 0.25f : -0.25f); break;
        case Say::Goal: push(0.3f); run(5, 6, 1, 0.20f, fast * 0.5f, untilGrid(fast), 2.4f, true); pad(2, 0.12f, 3.2f, 0); break;
        case Say::Warn: push(0.3f); for (int i = 0; i < 2; ++i) { shot(Tone::Night, pitch(-10, 0), 0.40f, (int)(kRate * 0.15f * i), 0.3f, 0.1f, 0); shot(Tone::Thump, near(62), 0.30f, (int)(kRate * 0.15f * i), 0.2f, 0.02f, 0); } break;
        case Say::Tilt: push(0.6f); shot(Tone::Thump, near(30), 0.6f, 0, 1.8f, 0.2f, 0); shot(Tone::Air, 150, 0.26f, 0, 2.2f, 0.5f, 0); knock(0.8f); for (int i = 0; i < 4; ++i) shot(Tone::Night, pitch(-3 - i * 2, 0), 0.34f, (int)(kRate * 0.17f * i), 1.0f, 0.4f, 0); break;
        case Say::Over: shot(Tone::Thump, near(36), 0.44f, 0, 1.6f, 0.3f, 0); shot(Tone::Air, 200, 0.18f, 0, 2.4f, 0.7f, 0); if (calls) for (int i = 0; i < 4; ++i) shot(Tone::Vibes, pitch(6 - i * 2, 0), 0.15f, (int)(kRate * 0.17f * i), 2.6f, 0.8f, -0.3f + 0.2f * i); break;
        case Say::Best: if (calls) for (int i = 0; i < 7; ++i) shot(Tone::Vibes, pitch(i + (i > 3 ? 2 : 0), 0), 0.16f, (int)(kRate * 0.1f * i), 2.2f, 0.7f, i & 1 ? 0.4f : -0.4f); pad(0, 0.12f, 3.6f, (int)(kRate * 0.6f)); break;
        // ---- menus: low and rounded, no clicks
        case Say::Move: shot(Tone::Vibes, pitch(n.degree % 5 - 5, 0), 0.20f, 0, 0.7f, 0.4f, 0); break;
        case Say::Pick: shot(Tone::Vibes, pitch(0, 0), 0.22f, 0, 1.0f, 0.5f, -0.2f); shot(Tone::Vibes, pitch(3, 0), 0.22f, 3400, 1.2f, 0.5f, 0.2f); break;
        case Say::Back: shot(Tone::Vibes, pitch(0, 0), 0.19f, 0, 0.8f, 0.4f, 0.2f); shot(Tone::Vibes, pitch(-3, 0), 0.19f, 3400, 0.9f, 0.4f, -0.2f); break;
        default: break;
    }
}

void Synth::tone(Shot& s, float& L, float& R, float& wl, float& wr) {
    if (s.wait > 0) { --s.wait; return; } const float t = s.t; s.t += kDt;
    if (s.tone <= Tone::Log) {        // a recording, played faster or slower to reach the note
        const Take& q = kTake[(int)s.tone]; const double n = q.len * kPcm - 3; if (!notes || s.at > n || t > s.len) { s.tone = Tone::None; return; } const float* d = notes->data() + (size_t)(q.from * kPcm + 0.5f) + (size_t)s.at; const float f = (float)(s.at - std::floor(s.at)); s.at += (double)(q.f > 0 ? s.f / q.f : s.f) * kPcm / kRate;
        const float a = d[1], b = d[2], z = d[0], y = d[3]; float o = a + 0.5f * f * (b - z + f * (2 * z - 5 * a + 4 * b - y + f * (3 * (a - b) + y - z)));
        if (s.tone == Tone::Glass) { const float x = t / s.len; o *= smooth(x / 0.28f) * (1 - smooth((x - 0.28f) / 0.72f)); } else o *= smooth((s.len - t) * 5); o *= s.amp * q.gain; const float l = o * (1 - s.pan), r = o * (1 + s.pan); L += l; R += r; wl += l * s.send; wr += r * s.send; return; } float o = 0, rise = 900; auto osc = [&](int i, float f) { s.ph[i] += f * kDt; if (s.ph[i] > 1) s.ph[i] -= 1; return sin1(s.ph[i]); };
    switch (s.tone) {
        case Tone::Thump: o = osc(0, s.f * (1 + 1.5f * std::exp(-t * 34))) * std::exp(-t * 3.2f / s.len); rise = 500; break;
        case Tone::Air: { const float x = t / s.len, f = std::min(0.45f, s.f * (1 + 2.4f * std::sin(x * kPi)) * kTau * kDt); s.lp += f * s.bp; const float h = noise() - s.lp - 0.55f * s.bp; s.bp += f * h; o = s.bp * std::sin(std::min(1.f, x) * kPi) * 0.8f; rise = 60; break; }
        case Tone::Click: { const float w = 2 * std::sin(kPi * std::min(s.f, 9000.f) * kDt); s.lp += w * s.bp; const float h = noise() - s.lp - 0.7f * s.bp; s.bp += w * h; o = s.bp * std::exp(-t * 5 / s.len) * 1.5f; rise = 4000; break; }        // a switch or the end of a coil: a breath of noise, a few thousandths of a second long
        case Tone::Steel: o = (osc(0, s.f) + 0.55f * osc(1, s.f * 2.0027f) * std::exp(-t * 9 / s.len) + 0.38f * osc(2, std::min(s.f * 2.996f, 15000.f)) * std::exp(-t * 14 / s.len)) * std::exp(-t * 4.6f / s.len); rise = 3000; break;
        case Tone::Knock: hitBox_ += s.amp * std::sin(std::min(1.f, t / 0.0015f) * kPi) * 0.0218f; if (t > 0.0015f) s.tone = Tone::None; return;
        // Two saws a hair apart behind a filter that shuts as the note dies, and one plain tone for the body.
        case Tone::Night: { auto saw = [&](int i, float f) { const float d = f * kDt; s.ph[i] += d; if (s.ph[i] > 1) s.ph[i] -= 1; const float p = s.ph[i]; float v = 2 * p - 1; if (p < d) { const float q = p / d; v -= q + q - q * q - 1; } else if (p > 1 - d) { const float q = (p - 1) / d; v -= q * q + q + q + 1; } return v; };
            const float cut = std::min(2600.f, 1.3f * s.f + 1500 * std::exp(-t * 12)) * kTau * kDt, in = 0.5f * (saw(0, s.f * 0.9965f) + saw(1, s.f * 1.0035f)); s.lp += cut * s.bp; const float h = in - s.lp - 0.9f * s.bp; s.bp += cut * h; o = (0.8f * s.lp + 0.45f * osc(2, s.f)) * smooth(t / 0.010f) * std::exp(-t * 3.6f / s.len); break; }
        default: break;
    }
    o *= s.amp * sat(t * rise) * sat((s.len - t) * 30); const float l = o * (1 - s.pan), r = o * (1 + s.pan); L += l; R += r; wl += l * s.send; wr += r * s.send; if (t > s.len) s.tone = Tone::None;
}

void Synth::render(float* out, int frames) {
    for (int at = 0; at + kBlk <= frames; at += kBlk) {
        float L[kBlk]{}, R[kBlk]{}; const float want = playing ? musicGain : 0; const bool quiet = want <= 0.001f && mg_ < 0.0015f;
        if (next_.on && (quiet || deck_[cur_ ^ 1].gain <= 0.001f)) { oldRate_ = speed * brake_; brake_ = 1; Deck &a = deck_[cur_], &b = deck_[cur_ ^ 1]; a.goal = 0; a.slope = 1.2f / next_.fade; b.start(next_.track, std::move(next_.pcm), std::move(next_.ears), next_.leg, next_.beat); b.gain = 0; b.goal = 1; b.slope = 1 / next_.fade; cur_ ^= 1; next_.on = false; next_.pcm = nullptr; }
        if (!quiet) { if (!next_.on) brake_ += ((braking ? 0.f : 1.f) - brake_) * (braking ? 0.0016f : 0.06f); if (deck_[cur_].track) deck_[cur_].render(L, R, speed * brake_); Deck& o = deck_[cur_ ^ 1]; if (o.gain > 0.0005f) o.render(L, R, oldRate_); else if (o.pcm) o.pcm = nullptr; }        // when a run ends the track slows to a stop, like a record
        push_ *= 0.99655f; duck_ += (push_ - duck_) * (push_ > duck_ ? 0.16f : 0.02f);        // the song makes a little room for what the player does, and comes back in a fifth of a second
        now_ += kBlk; const float root = near(55), spb = 60 / bpm() * kRate; const int gap = std::clamp((int)(spb * (bpm() > 140 ? 1.5f : 0.75f)), 2400, kEcho - 2); static const float feed = 0.36f;
        // The box, and what a ball sounds like as it rolls. Their tones glide to the next chord with it.
        { static const float base[4] = {80, 121, 188, 292}, last[4] = {0.115f, 0.080f, 0.055f, 0.036f}; auto set = [](Bar& b, float f, float secs) { b.f += (f - b.f) * 0.02f; const float r = std::exp(-kDt / secs), w = kTau * b.f * kDt; b.c = 2 * r * std::cos(w); b.r = r * r; b.g = std::sin(w); }; for (int q = 0; q < 4; ++q) set(box_[q], near(base[q]), last[q]); set(roll_.ring[0], near(1280), 0.012f); set(roll_.ring[1], near(2750), 0.008f); }
        const float cutWood = std::min(0.9f, 2 * std::sin(kPi * (150 + 620 * sat(roll.wood)) * kDt));
        for (int i = 0; i < kBlk; ++i) {
            open_ += (open - open_) * (open > open_ ? 0.00012f : 0.0003f); mg_ += (want - mg_) * ease; hum_ += (roll.pull - hum_) * 0.0004f; roll_.wood += (roll.wood - roll_.wood) * 0.0012f; roll_.wire += (roll.wire - roll_.wire) * 0.0012f; roll_.pan += (roll.pan - roll_.pan) * 0.0008f; float l = L[i], r = R[i];
            // One tone control for the music: a little closed at the start of a world and in menus, nearly shut in Zone.
            if (open_ < 0.985f) { const float f = std::min(0.95f, 2 * std::sin(kPi * std::min(140 * std::exp2(open_ * 7.1f), 9000.f) * kDt)), w = sat((open_ - 0.9f) * 10); lp_[0] += (l - lp_[0]) * f; lp_[1] += (r - lp_[1]) * f; lp_[2] += (lp_[0] - lp_[2]) * f; lp_[3] += (lp_[1] - lp_[3]) * f; l = mix(lp_[2], l, w); r = mix(lp_[3], r, w); } else { lp_[0] = lp_[2] = l; lp_[1] = lp_[3] = r; }
            float a = 0, b = 0, wl = 0, wr = 0; for (Shot& s : shots_) if (s.tone != Tone::None) tone(s, a, b, wl, wr);
            { float box = 0; const float in = hitBox_ + 1e-15f; hitBox_ = 0; static const float k[4] = {0.62f, 0.44f, 0.30f, 0.18f}; for (int q = 0; q < 4; ++q) { Bar& z = box_[q]; const float y = z.c * z.y1 - z.r * z.y2 + z.g * in; z.y2 = z.y1; z.y1 = y; box += y * k[q]; } a += box; b += box; wl += box * 0.05f; wr += box * 0.05f; }
            if (roll_.wood > 0.001f || roll_.wire > 0.001f) { const float n = noise(); roll_.lp += cutWood * roll_.bp; const float h = n - roll_.lp - 0.9f * roll_.bp; roll_.bp += cutWood * h; float o = roll_.bp * roll_.wood * roll_.wood * 0.085f; if (roll_.wire > 0.001f) { const float in = (n - roll_.lp2) * 0.10f; roll_.lp2 = n; float w = 0; for (Bar& z : roll_.ring) { const float y = z.c * z.y1 - z.r * z.y2 + z.g * in; z.y2 = z.y1; z.y1 = y; w += y; } o += w * roll_.wire * 0.055f; } a += o * (1 - roll_.pan); b += o * (1 + roll_.pan); wl += o * 0.12f; wr += o * 0.12f; }
            if (hum_ > 0.002f) { static const float iv[3] = {1, 2, 2.997f}; float o = 0; for (int q = 0; q < 3; ++q) { drone_[q] += root * iv[q] * (1 + 0.0012f * (q - 1)) * kDt; if (drone_[q] > 1) drone_[q] -= 1; o += sin1(drone_[q]) / (1.2f + q); } a += o * hum_ * 0.16f; b += o * hum_ * 0.16f; }
            // Echoes, then the room.
            const int e = (eat_ - gap) & (kEcho - 1); const float e0 = echo_[0][(size_t)e], e1 = echo_[1][(size_t)e]; elp_[0] += (e0 - elp_[0]) * 0.35f; elp_[1] += (e1 - elp_[1]) * 0.35f; echo_[0][(size_t)eat_] = wl * 0.8f + elp_[1] * feed + 1e-12f; echo_[1][(size_t)eat_] = wr * 0.8f + elp_[0] * feed; eat_ = (eat_ + 1) & (kEcho - 1); const float xl = wl + e0 * 0.45f, xr = wr + e1 * 0.45f;
            float v[8], sum = 0; for (int q = 0; q < 8; ++q) { v[q] = room_[q][(size_t)at_[q]]; sum += v[q]; } sum *= 0.25f; for (int q = 0; q < 8; ++q) { const float y = (v[q] - sum) * (0.955f - 0.012f * q); damp_[q] += (y - damp_[q]) * 0.52f; room_[q][(size_t)at_[q]] = damp_[q] + (q & 1 ? xr : xl) * 0.35f; if (++at_[q] >= kLen[q]) at_[q] = 0; }
            const float rl = (v[0] + v[2] - v[4] + v[6]) * 0.5f, rr = (v[1] - v[3] + v[5] + v[7]) * 0.5f; a += e0 * 0.45f + rl * 0.55f; b += e1 * 0.45f + rr * 0.55f;
            const float room = mg_ * 1.2f * (1 - duck_); l = l * room + a * soundGain * 0.78f; r = r * room + b * soundGain * 0.78f; out[(at + i) * 2] = knee(l); out[(at + i) * 2 + 1] = knee(r);
        }
    }
}

} // namespace sol
