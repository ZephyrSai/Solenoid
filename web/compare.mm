// Plays a short busy piece of every song into memory with the Mac's sound engine and writes it down, so that web/compare-sound.mjs can hold the browser's
// against it. Nothing is ever played aloud.  usage: compare <music folder> <out folder>
#import <Foundation/Foundation.h>
#include "../src/audio.hpp"
#include <cstdio>
using namespace sol;
template <class V> static void save(const std::string& p, const V& v) { FILE* f = fopen(p.c_str(), "wb"); fwrite(v.data(), sizeof v[0], v.size(), f); fclose(f); }
int main(int, char** a) { @autoreleasepool {
    const std::string in = a[1], out = a[2]; auto notes = std::make_shared<std::vector<float>>(); if (!readNotes(in, *notes)) return 1; save(out + "/notes.f32", *notes);
    for (int w = 0; w < 4; ++w) {
        const Track* t = &tracks()[(size_t)w]; auto pcm = std::make_shared<Samples>(); if (!readTrack(in + t->file(), *pcm)) return 1; save(out + "/" + t->id + ".pcm", *pcm); auto ears = std::make_shared<Heard>(listen(*pcm, *t));
        Synth s; s.notes = notes; s.world = w; s.musicGain = 0.7f; s.soundGain = 0.8f; s.music(t, pcm, ears, {0, 32, 32, 96}, 0, 0.5f); s.leg({16, 64, 64, 96}); const int n = kRate * 24 / 256 * 256, gap = kRate * 2 / 5 / 256 * 256; std::vector<float> o((size_t)n * 2); int k = 0;
        for (int i = 0; i < n; i += 256) { if (i % gap == 0 && k < (int)Say::Count) { s.say({(Say)k, k * 3 % 10, 0.4f + 0.2f * (k % 4), (k % 5 - 2) * 0.2f, 1 + k % 4}); ++k; } const double x = (double)i / kRate; s.playing = true; s.open = x > 8 && x < 11 ? 0.4f : 1; s.roll = {x > 2 ? 0.5f : 0, x > 5 && x < 9 ? 0.6f : 0, 0.2f, x > 13 && x < 15 ? 1.f : 0}; s.braking = x > 21; s.render(o.data() + i * 2, 256); }
        save(out + "/" + t->id + ".f32", o);
    } return 0;
} }
