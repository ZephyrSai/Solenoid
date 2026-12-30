// Solenoid - unpacks a track. Nothing here opens the speakers.
#import <AudioToolbox/AudioToolbox.h>
#import <Foundation/Foundation.h>
#include "audio.hpp"
#include <malloc/malloc.h>

namespace sol {

bool readTrack(const std::string& file, Samples& pcm) {
    ExtAudioFileRef f = nullptr; if (ExtAudioFileOpenURL((__bridge CFURLRef)[NSURL fileURLWithPath:@(file.c_str())], &f)) return false; pcm.clear();
    AudioStreamBasicDescription d{kPcm, kAudioFormatLinearPCM, kAudioFormatFlagsNativeEndian | kAudioFormatFlagIsSignedInteger | kAudioFormatFlagIsPacked, 4, 1, 4, 2, 16, 0}; SInt64 total = 0; UInt32 z = sizeof total; ExtAudioFileGetProperty(f, kExtAudioFileProperty_FileLengthFrames, &z, &total); pcm.reserve((size_t)(std::max<SInt64>(total, 0) + 4096) * 2);
    if (!ExtAudioFileSetProperty(f, kExtAudioFileProperty_ClientDataFormat, sizeof d, &d)) while (true) { const size_t at = pcm.size(); pcm.resize(at + 32768 * 2); AudioBufferList b{1, {{2, 32768 * 4, pcm.data() + at}}}; UInt32 n = 32768; if (ExtAudioFileRead(f, &n, &b)) n = 0; pcm.resize(at + n * 2); if (!n) break; }
    ExtAudioFileDispose(f); const size_t first = firstBeat(pcm); if (pcm.size() / 2 <= first + kPcm) return false; pcm.erase(pcm.begin(), pcm.begin() + (ptrdiff_t)((first - kLead) * 2)); return true;
}
bool readNotes(const std::string& folder, std::vector<float>& out) { Samples s; if (!readTrack(folder + "/notes.m4a", s)) return false; out.resize(s.size() / 2 - kLead); for (size_t i = 0; i < out.size(); ++i) out[i] = (float)s[(i + kLead) * 2] / 32768; return true; }
const Heard* Silent::heard(const Track* t) { for (auto& [k, h] : have_) if (k == t) return h.get(); Samples s; auto h = std::make_unique<Heard>(); if (readTrack(folder_ + t->file(), s)) *h = listen(s, *t); s = {}; malloc_zone_pressure_relief(nullptr, 0); have_.emplace_back(t, std::move(h)); return have_.back().second.get(); }

} // namespace sol
