#include "tracks.hpp"

namespace sol {

const std::vector<Track>& tracks() {
    static const std::vector<Track> all = {
        {"nightfall", 159.998f, 640, 2, "Nightfall", "Scott Buckley", "scottbuckley.com.au"},
        {"dreams", 150, 688, 2, "Electric Dreams", "Scott Buckley", "scottbuckley.com.au"},
        {"resonance", 100.002f, 400, 1, "Resonance", "Scott Buckley", "scottbuckley.com.au"},
        {"convergence", 89.995f, 320, 1, "Convergence", "Scott Buckley", "scottbuckley.com.au"},
    }; return all;
}
const Track* track(const std::string& id) { for (const Track& t : tracks()) if (id == t.id) return &t; return &tracks()[0]; }

size_t firstBeat(const Samples& d) { int top = 0; size_t at = 0; for (size_t i = 0; i < std::min<size_t>(d.size() / 2, 7056); ++i) { int v = std::abs((int)d[i * 2]); if (v > top) { top = v; at = i; } } return at + 8820; }       // the files begin with a click; the first beat is exactly 0.2 seconds after it

void Pulse::read(const Track& t, const Heard* h, double at, float dt) {
    const double gap = t.every * 60.0 / t.bpm, all = at / t.every, in = (all - std::floor(all)) * gap, rise = std::min(0.125, gap * 0.4); const bool up = in > gap - rise; const int main = ((int)std::floor(all) + (up ? 1 : 0)) * t.every;
    const float e = up ? swell(1 - (gap - in) / rise) : swell(1 - in / std::min(0.6, gap - rise)); float hard = 0.6f, b = 0, d = 0, l = 0, y = 0.3f; const int n = h ? (int)(h->curves.size() / 5) : 0;
    if (n > 10) { const auto& q = h->curves; auto idx = [&](double beat) { return std::clamp((int)std::lround(beat * 6000 / t.bpm), 0, n - 1); }; const int c = idx(main % t.beats), i = idx(at); hard = 0; for (int k = std::max(0, c - 8); k <= std::min(n - 1, c + 8); ++k) hard = std::max(hard, q[(size_t)k * 5] / 255.f); b = q[(size_t)i * 5] / 255.f; d = q[(size_t)i * 5 + 1] / 255.f; y = q[(size_t)i * 5 + 2] / 255.f; l = q[(size_t)i * 5 + 3] / 255.f; note = q[(size_t)i * 5 + 4]; }
    // Followed softly: nothing the picture does with these can jump.
    beat = approach(beat, e * (0.4f + 0.6f * hard) * (main % (4 * t.every) == 0 ? 1 : 0.85f), 45, dt); bass = approach(bass, b, b > bass ? 26 : 9, dt); drum = approach(drum, d, d > drum ? 26 : 9, dt); lead = approach(lead, l, l > lead ? 22 : 7, dt); body = approach(body, y, 4, dt);
    const int nb = h ? (int)(h->bands.size() / kBands) : 0, ib = nb ? std::clamp((int)std::lround(at * 3000 / t.bpm), 0, nb - 1) : 0; for (int q = 0; q < kBands; ++q) { const float v = nb ? h->bands[(size_t)(ib * kBands + q)] / 255.f : 0; now[q] = approach(now[q], v, v > now[q] ? 24 : 6.5f, dt); } now[S_BASS] = bass; now[S_DRUM] = drum; now[S_TUNE] = lead;
    clock_ += dt * 60; while ((double)top_ < clock_) { ++top_; std::memcpy(kept_[top_ % kKeep], now, sizeof now); }
}
void Pulse::write(Small out[kPast][20], float k) const {
    for (int i = 0; i < kPast; ++i) { const double at = clock_ - i * 3.0; const int64_t a = (int64_t)std::floor(at); const float f = (float)(at - (double)a); const float *p = kept_[(a + kKeep * 4) % kKeep], *q = i ? kept_[(a + 1 + kKeep * 4) % kKeep] : now; for (int j = 0; j < 20; ++j) out[i][j] = j < S_ALL ? (Small)((p[j] + (q[j] - p[j]) * f) * k) : (Small)0; }
}

} // namespace sol
