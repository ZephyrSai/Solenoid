// Solenoid - the game talks to a Sound. The plain one is silent, and is what every test uses. AudioOut::make opens the real one.
#pragma once
#include "synth.hpp"

namespace sol {

struct Sound {
    virtual ~Sound() = default;
    virtual void music(const Track*, Leg, double /*beat*/, float /*fade*/) {} virtual void leg(Leg) {} virtual void stop() {}
    virtual void sync(double /*beat*/, float /*open*/, const Roll&, bool /*dying*/) {} virtual void say(const Note&) {} virtual void world(int) {} virtual void gains(float, float, bool /*in time*/, bool /*shots play notes*/) {}
    virtual const Heard* heard(const Track*) { return nullptr; }
};
struct Silent : Sound {        // makes no sound, but still knows what is in the tracks, so that the picture moves as it would
    explicit Silent(std::string folder) : folder_(std::move(folder)) {} const Heard* heard(const Track* t) override; std::function<void(const Note&)> onNote; void say(const Note& n) override { if (onNote) onNote(n); }
private: std::string folder_; std::vector<std::pair<const Track*, std::unique_ptr<Heard>>> have_;
};
struct AudioOut : Sound {
    static std::unique_ptr<AudioOut> make(const std::string& folder);
#ifdef SOL_TEST
    static std::unique_ptr<AudioOut> pretend(const std::string& folder, std::function<void(const float*, const float*, int)> into);      // plays into memory, never to the speakers
#endif
    virtual void allow(bool on) = 0;        // false while the window is in the background
    virtual void tick() = 0;                // once a frame, from the main thread
    virtual bool isOpen() const = 0; virtual uint32_t misses() const = 0;
};

} // namespace sol
