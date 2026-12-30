// Solenoid - what is heard in a song: its hits, its melody, its chords and its sixteen bands. Worked out on the Mac; the browser version is given the answers.
#include "tracks.hpp"
#include <Accelerate/Accelerate.h>

namespace sol {

static void hear(const Samples& s, Heard& h) {
    const int16_t* d = s.data() + kLead * 2; const int n = (int)((s.size() / 2 - kLead) / kHop); if (n < 10) return; std::vector<float> lo((size_t)n), mi((size_t)n), hi((size_t)n); std::vector<int> up((size_t)n); h.curves.assign((size_t)n * 5, 0); float a = 0, b = 0, c = 0; bool was = false;
    for (int t = 0; t < n; ++t) { float sl = 0, sm = 0, sh = 0; int z = 0; const int16_t* p = d + (size_t)t * kHop * 2; for (int i = 0; i < kHop; ++i) { float x = (float)(p[i * 2] + p[i * 2 + 1]) / 65536; a += (x - a) * 0.01975f; b += (a - b) * 0.01975f; c += (x - c) * 0.348f; float m = c - b, g = x - c; bool on = m > 0; z += on != was; was = on; sl += b * b; sm += m * m; sh += g * g; } lo[(size_t)t] = std::sqrt(sl); mi[(size_t)t] = std::sqrt(sm); hi[(size_t)t] = std::sqrt(sh); up[(size_t)t] = std::min(255, z); }
    auto high = [&](std::vector<float> e, float q) { std::sort(e.begin(), e.end()); return std::max(1e-6f, e[(size_t)std::min(n - 1, (int)((float)n * q))]); };
    std::vector<int> note((size_t)n, -1); auto hits = [&](const std::vector<float>& e, int lane, float fall, int gap, bool tune) {      // a hit is a sudden rise; each starts at its own strength and dies away
        std::vector<float> r((size_t)n), at((size_t)n); for (int t = 4; t < n; ++t) r[(size_t)t] = std::max(0.f, e[(size_t)t] - 0.5f * (e[(size_t)t - 3] + e[(size_t)t - 4])); const float top = high(r, 0.97f); int last = -99; auto R = [&](int t) { return t < n ? r[(size_t)t] : 0; };
        for (int t = 4; t < n; ++t) { if (R(t) < 0.3f * top || t - last < gap) continue; bool peak = true; for (int j = -4; j <= 4; ++j) if (R(t + j) > R(t)) peak = false; if (!peak) continue; last = t; at[(size_t)t - 2] = std::min(1.f, 0.35f + 0.65f * R(t) / top); if (tune) { int z = 0; for (int j = 0; j < 4; ++j) z += up[(size_t)std::min(n - 1, t + j)]; note[(size_t)t - 2] = std::clamp((int)std::lround(7 * std::log2(std::max(1.0, z * 12.5 / 130))), 0, 40); } }
        float v = 0; for (int t = 0; t < n; ++t) { v = std::max(v * fall, at[(size_t)t]); h.curves[(size_t)(t * 5 + lane)] = (uint8_t)(v * 255); }
    };
    hits(lo, 0, 0.927f, 10, false); hits(hi, 1, 0.905f, 9, false); hits(mi, 3, 0.95f, 8, true);
    const float top = high(lo, 0.95f); float v = 0; int k = 0; for (int t = 0; t < n; ++t) { float e = std::min(1.f, lo[(size_t)t] / top); v += (e - v) * (e > v ? 0.5f : 0.14f); h.curves[(size_t)t * 5 + 2] = (uint8_t)(v * 255); if (note[(size_t)t] >= 0) k = note[(size_t)t]; h.curves[(size_t)t * 5 + 4] = (uint8_t)k; }
}

// Which notes sound in every two beats, then the five that fit together best. A song may borrow chords from another key, so what is heard
// here and in the bars around it counts for much more than the song as a whole.
static void chords(const Samples& s, const Track& t, Heard& h) {
    constexpr int kStep = 4, kLog = 13, kN = 1 << kLog; const double rate = (double)kPcm / kStep, spb = 60.0 / t.bpm * rate; const int64_t frames = (int64_t)s.size() / 2 / kStep; const int n = t.beats / 2; using Twelve = std::array<float, 12>; std::vector<Twelve> c((size_t)n, Twelve{}); Twelve all{};
    FFTSetup f = vDSP_create_fftsetup(kLog, kFFTRadix2); std::vector<float> win(kN), x(kN), re(kN / 2), im(kN / 2), p(kN / 2); vDSP_hann_window(win.data(), kN, vDSP_HANN_NORM); const int j0 = (int)(100 * kN / rate), j1 = (int)(1100 * kN / rate);
    for (int w = 0; w < n; ++w) { Twelve& o = c[(size_t)w]; for (int part = 0; part < 2; ++part) {
        const int64_t at = kLead / kStep + (int64_t)((w * 2 + 0.5 + part) * spb) - kN / 2; for (int i = 0; i < kN; ++i) { const int64_t j = at + i; float v = 0; if (j >= 0 && j < frames) for (int q = 0; q < kStep; ++q) v += (float)s[(size_t)(j * kStep + q) * 2] + (float)s[(size_t)(j * kStep + q) * 2 + 1]; x[(size_t)i] = v / 262144; }
        vDSP_vmul(x.data(), 1, win.data(), 1, x.data(), 1, kN); DSPSplitComplex z{re.data(), im.data()}; vDSP_ctoz((const DSPComplex*)x.data(), 2, &z, 1, kN / 2); vDSP_fft_zrip(f, &z, 1, kLog, kFFTDirection_Forward); z.imagp[0] = 0; vDSP_zvmags(&z, 1, p.data(), 1, kN / 2); float top = 1e-9f; for (int j = j0; j < j1; ++j) top = std::max(top, p[(size_t)j]);
        for (int j = j0; j < j1; ++j) { const float v = p[(size_t)j]; if (v < top * 1e-4f || v <= p[(size_t)j - 1] || v < p[(size_t)j + 1]) continue; const float a = std::log(p[(size_t)j - 1] + 1e-20f), b = std::log(v + 1e-20f), d = std::log(p[(size_t)j + 1] + 1e-20f), q = a - 2 * b + d, m = 12 * std::log2((float)((j + (q < 0 ? 0.5f * (a - d) / q : 0)) * rate / kN) / 440) + 69, off = m - std::round(m); o[(size_t)((int)std::lround(m) % 12)] += std::sqrt(std::sqrt(v)) * std::exp(-20 * off * off); } }
        float top = 1e-6f; for (float v : o) top = std::max(top, v); for (int i = 0; i < 12; ++i) { o[(size_t)i] /= top; all[(size_t)i] += o[(size_t)i] / (float)n; } }
    vDSP_destroy_fftsetup(f); h.chords.resize((size_t)n);
    for (int w = 0; w < n; ++w) { Twelve v{}, near{}; int k = 0; for (int q = std::max(0, w - 4); q <= std::min(n - 1, w + 4); ++q, ++k) for (int i = 0; i < 12; ++i) near[(size_t)i] += c[(size_t)q][(size_t)i]; for (int i = 0; i < 12; ++i) v[(size_t)i] = 0.45f * c[(size_t)w][(size_t)i] + 0.45f * near[(size_t)i] / (float)k + 0.15f * all[(size_t)i]; if (t.key) for (int i = 0; i < 12; ++i) if (!(t.key >> i & 1)) v[(size_t)i] = -1; std::vector<int> got; for (int pass = 0; pass < 2 && got.size() < 5; ++pass) { std::vector<int> o(12); for (int i = 0; i < 12; ++i) o[(size_t)i] = i; std::sort(o.begin(), o.end(), [&](int a, int b) { return v[(size_t)a] > v[(size_t)b]; });
            for (int q : o) { if (got.size() >= 5) break; if (v[(size_t)q] < 0) continue; bool tight = false; for (int g : got) { const int e = std::abs(g - q); tight |= e == 0 || (pass == 0 && (e == 1 || e == 11)); } if (!tight) got.push_back(q); } }
        std::sort(got.begin(), got.end()); for (int i = 0; i < 5; ++i) h.chords[(size_t)w][(size_t)i] = (uint8_t)got[(size_t)i]; }
}
// Sixteen bands from 45 to 11,000 vibrations a second, each measured against its own loudest moments, so that every one of them has something to show.
static void spectrum(const Samples& s, Heard& h) {
    constexpr int kN = 2048, kLog = 11, kStep = kHop * 2; const int n = (int)((s.size() / 2 - kLead) / kStep); if (n < 10) return; FFTSetup f = vDSP_create_fftsetup(kLog, kFFTRadix2); std::vector<float> win(kN), x(kN), re(kN / 2), im(kN / 2), p(kN / 2), e((size_t)n * kBands); vDSP_hann_window(win.data(), kN, vDSP_HANN_NORM); int edge[kBands + 1]; for (int i = 0; i <= kBands; ++i) edge[i] = std::max(i + 2, (int)std::lround(45 * std::pow(11000.0 / 45, (double)i / (int)kBands) * kN / kPcm)); const int64_t all = (int64_t)s.size() / 2;
    for (int t = 0; t < n; ++t) { const int64_t at = kLead + (int64_t)t * kStep - kN / 2; for (int i = 0; i < kN; ++i) { const int64_t j = at + i; x[(size_t)i] = j < 0 || j >= all ? 0 : (float)(s[(size_t)j * 2] + s[(size_t)j * 2 + 1]) / 65536; } vDSP_vmul(x.data(), 1, win.data(), 1, x.data(), 1, kN); DSPSplitComplex z{re.data(), im.data()}; vDSP_ctoz((const DSPComplex*)x.data(), 2, &z, 1, kN / 2); vDSP_fft_zrip(f, &z, 1, kLog, kFFTDirection_Forward); z.imagp[0] = 0; vDSP_zvmags(&z, 1, p.data(), 1, kN / 2);
        for (int b = 0; b < kBands; ++b) { float v = 0; for (int k = edge[b]; k < edge[b + 1]; ++k) v += p[(size_t)k]; e[(size_t)(t * kBands + b)] = 10 * std::log10(v + 1e-9f); } }
    vDSP_destroy_fftsetup(f); float loud = -99, top[kBands]; std::vector<float> o((size_t)n); for (int b = 0; b < kBands; ++b) { for (int t = 0; t < n; ++t) o[(size_t)t] = e[(size_t)(t * kBands + b)]; std::nth_element(o.begin(), o.begin() + n * 97 / 100, o.end()); top[b] = o[(size_t)(n * 97 / 100)]; loud = std::max(loud, top[b]); }
    h.bands.resize(e.size()); for (int b = 0; b < kBands; ++b) { const float t0 = std::max(top[b], loud - 48), span = b < 5 ? 22 : 26; for (int t = 0; t < n; ++t) { const float v = sat((e[(size_t)(t * kBands + b)] - t0 + span) / span); h.bands[(size_t)(t * kBands + b)] = (uint8_t)std::lround(255 * v * std::sqrt(v)); } }
}
Heard listen(const Samples& d, const Track& t) { Heard h; if (d.size() / 2 > (size_t)kPcm) { hear(d, h); chords(d, t, h); spectrum(d, h); } return h; }

} // namespace sol
