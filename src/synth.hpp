// Solenoid - plays the tracks, and makes every sound of the machine. The machine is one wooden box: whatever strikes it rings the same few
// tones, and those are always tones of the chord the song is playing. On top of that come the notes a shot plays, on instruments that suit the song.
#pragma once
#include "tracks.hpp"

namespace sol {

constexpr int kRate = 48000, kBlk = 32;                      // sound is worked out in blocks of 32 samples
using Pcm = std::shared_ptr<const Samples>; using Ears = std::shared_ptr<const Heard>;

// The machine first, then what the rules make of it, then the menus.
enum class Say : uint8_t { FlipUp, FlipDown, Bumper, Sling, Target, Drop, Spinner, Lane, Gate, Wall, Clack, Land, Hole, Kick, Launch, Drain, Nudge, Raise,
    Shot, Combo, Lanes, Skill, Lock, Lit, ModeOn, ModeStep, ModeWon, ModeLost, Multi, Jackpot, SuperLit, Super, FeatHit, Feat, Extra, Save, Tick, Goal, Warn, Tilt, Wizard, WizardWon, Over, Best, Move, Pick, Back, Count };
struct Note { Say what; int degree = 0; float strength = 1, pan = 0; int count = 0; };
struct Roll { float wood = 0, wire = 0, pan = 0, pull = 0; };        // balls rolling on the table and on wires, how loud and where; and how hard the magnet pulls

struct Deck {                                                // one track being played
    const Track* track = nullptr; Pcm pcm; Ears ears; Route road; float gain = 0, goal = 0, slope = 1; double beat = 0;
    void start(const Track* t, Pcm p, Ears e, Leg l, double b) { track = t; road = {l, {}, false}; beat = b; per_ = 60.0 / t->bpm * kPcm; put(std::move(p), std::move(e)); }
    void put(Pcm p, Ears e) { pcm = std::move(p); ears = std::move(e); since_ = 1 << 30; in_ = 0; if (pcm) pos_ = kLead + road.where(beat) * per_; }
    void seek(double b) { beat = b; if (pcm) hop(kLead + road.where(b) * per_); }
    void render(float* L, float* R, float rate);
private:
    // Every jump blends over 15 thousandths of a second. When the song itself moves on, what was playing also rings out for most of a second, so no voice or echo is cut short.
    void hop(double to, bool ring = false) { old_ = pos_; since_ = 0; ring_ = ring; pos_ = to; }
    double per_ = 1, pos_ = 0, old_ = 0; int since_ = 1 << 30; bool ring_ = false; float in_ = 0;
};

class Synth {
public:
    Synth();
    void music(const Track* t, Pcm pcm, Ears ears, Leg leg, double beat, float fade); void leg(Leg l) { Deck& d = deck_[cur_]; if (next_.on) next_.leg = l; else { d.road.next = l; d.road.more = true; } }
    void give(const Track* t, const Pcm& p, const Ears& e) { if (next_.on && next_.track == t) next_.pcm = p, next_.ears = e; for (Deck& d : deck_) if (d.track == t) { if (!d.pcm) d.put(p, e); else if (e) d.ears = e; } }
    void say(const Note& n); void render(float* stereo, int frames);      // frames: a multiple of kBlk
    std::shared_ptr<const std::vector<float>> notes;        // the recorded instruments
    float musicGain = 0.7f, soundGain = 0.8f, open = 1, speed = 1; Roll roll; int world = 0; bool playing = false, braking = false, inTime = true, calls = true; float ease = 0.0008f;
    double beat() const { return next_.on ? next_.beat : deck_[cur_].beat; } void seek(double b) { if (next_.on) next_.beat = b; else deck_[cur_].seek(b); } float bpm() const { const Track* t = next_.on ? next_.track : deck_[cur_].track; return t ? t->bpm : 120; } bool waiting() const { return next_.on; }
private:
    enum class Tone : uint8_t { Kalimba, KalimbaHigh, Harp, Marimba, Vibes, Glock, Glass, Frame, Drum, Wood, Log, Thump, Air, Click, Steel, Knock, Night, None };      // up to Log: real instruments, recorded
    struct Shot { Tone tone = Tone::None; float f = 440, amp = 0, pan = 0, send = 0.3f, t = 0, len = 1; int wait = 0; float ph[4]{}, lp = 0, bp = 0; double at = 0; bool melodic = false; };
    Shot& shot(Tone t, float f, float amp, int wait, float len, float send, float pan); const std::array<uint8_t, 5>& chord(int wait) const; float pitch(int degree, int wait) const; float near(float f) const; int untilGrid(double grid) const; void tone(Shot& s, float& l, float& r, float& wl, float& wr); float noise() { ns_ ^= ns_ << 13; ns_ ^= ns_ >> 17; ns_ ^= ns_ << 5; return (float)(int32_t)ns_ * 4.656612e-10f; } float vary(float k) { return 1 + k * noise(); }
    void knock(float amp) { shot(Tone::Knock, 0, amp, 0, 0.002f, 0, 0); } void click(float f, float amp, float len, float pan) { shot(Tone::Click, f * vary(0.05f), amp, 0, len, 0.06f, pan); } void steel(float f, float amp, float len, float pan) { shot(Tone::Steel, near(f), amp, 0, len, 0.14f, pan); }
    void tune(int d, float amp, float len, float pan, bool high = false); void run(int from, int many, int step, float amp, double gap, int wait, float len, bool high = false); void pad(int from, float amp, float len, int wait); void push(float k) { push_ = std::max(push_, k); }
    Deck deck_[2]; int cur_ = 0; struct { bool on = false; const Track* track = nullptr; Pcm pcm; Ears ears; Leg leg; float fade = 1; double beat = 0; } next_;
    std::array<Shot, 56> shots_; uint32_t ns_ = 0x2545F491; float lp_[4]{}, open_ = 1, mg_ = 0, brake_ = 1, oldRate_ = 1, duck_ = 0, push_ = 0, hum_ = 0, drone_[3]{}; int chain_ = 0, spins_ = 0; int64_t now_ = 0, chainAt_ = 0, spinAt_ = 0, saidAt_[(int)Say::Count]{};
    struct Bar { float y1 = 0, y2 = 0, f = 100, c = 0, r = 0, g = 0; } box_[4]; float hitBox_ = 0; struct { float wood = 0, wire = 0, pan = 0, lp = 0, bp = 0, lp2 = 0; Bar ring[2]; } roll_;
    // The room: two echoes that bounce from side to side in time, then eight mirrors that feed each other.
    static constexpr int kLen[8] = {1433, 1601, 1867, 2053, 2251, 2399, 2617, 2797}; std::vector<float> room_[8], echo_[2]; int at_[8]{}, eat_ = 0; float damp_[8]{}, elp_[2]{};
};

} // namespace sol
