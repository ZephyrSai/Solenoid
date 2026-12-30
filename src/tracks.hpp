// Solenoid - the music: which tracks there are, which part of a track plays when, and what is heard in it at any beat
// (bass, drums, melody and the notes of the chord), so the picture and the player's own sounds follow the song.
#pragma once
#include "core.hpp"
#include "shared.h"
#include <sys/mman.h>

namespace sol {

constexpr int kPcm = 44100, kHop = 441, kLead = 1323;        // the files' own rate; 100 looks a second; the little that is kept before the first beat
struct Track { const char* id; float bpm; int beats; int every; const char *title, *by, *page; uint16_t key = 0; int8_t low[2] = {-1, -1}; std::string file() const { return std::string("/") + id + ".m4a"; } };      // every: beats from one main beat to the next, so it never swells more than about twice a second. key: the only notes the song has, one bit each from C (0: whatever is heard). low: the two notes its bass rests on, the second whenever the chord holds it
const std::vector<Track>& tracks(); const Track* track(const std::string& id);

// Songs are big and come and go, so their memory comes straight from the system and goes straight back; the usual place keeps what is freed for later.
#if __cpp_exceptions
[[noreturn]] inline void noRoom() { throw std::bad_alloc(); }
#else
[[noreturn]] inline void noRoom() { __builtin_trap(); }
#endif
template <class T> struct Whole { using value_type = T; Whole() = default; template <class U> Whole(const Whole<U>&) {} T* allocate(size_t n) { void* p = mmap(nullptr, n * sizeof(T), PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0); if (p == MAP_FAILED) noRoom(); return (T*)p; } void deallocate(T* p, size_t n) { munmap(p, n * sizeof(T)); } bool operator==(const Whole&) const { return true; } };
using Samples = std::vector<int16_t, Whole<int16_t>>;                        // left and right in turn; the first beat is kLead frames in
struct Heard { std::vector<uint8_t> curves, bands; std::vector<std::array<uint8_t, 5>> chords; };      // curves: bass hits, drum hits, how much bass, melody hits, how high; bands: sixteen of them, fifty times a second; chords: five notes for every two beats
Heard listen(const Samples& d, const Track& t); size_t firstBeat(const Samples& d);
bool readTrack(const std::string& file, Samples& out);       // unpacks a file from its first beat; nothing is played
bool readNotes(const std::string& folder, std::vector<float>& out);        // the recorded instruments, one after another

// Where in the track we are. A leg starts at a beat of the run, at some place in the track, and goes round between two others.
// The next leg takes over on a beat that is agreed in advance, so the picture and the sound turn the corner together.
struct Leg { double at = -1e18, from = 0, lo = 0, hi = 1; double where(double b) const { double p = from + (b - at); return p < hi ? std::max(p, 0.0) : lo + std::fmod(p - lo, hi - lo); } };
struct Route { Leg now, next; bool more = false; double where(double b) { if (more && b >= next.at) { now = next; more = false; } return now.where(b); } double peek(double b) const { return more && b >= next.at ? next.where(b) : now.where(b); } };

// The main beat as one soft swell: it rises before the beat, is fullest on it, and has sunk away before the next one.
struct Pulse {
    float beat = 0, bass = 0, drum = 0, lead = 0, body = 0; int note = 0; float now[S_ALL]{};
    static float swell(double x) { return x <= 0 ? 0 : x >= 1 ? 1 : (float)(0.5 - 0.5 * std::cos(M_PI * x)); }
    void read(const Track& t, const Heard* h, double at, float dt); void write(Small out[kPast][20], float k) const;
private:
    static constexpr int kKeep = 128; float kept_[kKeep][S_ALL]{}; double clock_ = 0; int64_t top_ = 0;      // the last two seconds, sixty times a second
};

} // namespace sol
