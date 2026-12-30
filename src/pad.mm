#import "pad.hpp"
#import <CoreHaptics/CoreHaptics.h>
#import <QuartzCore/QuartzCore.h>
using namespace sol;

namespace sol {
uint32_t readPad(GCExtendedGamepad* g, bool play, uint32_t was, int swap) {
    if (!g) return 0; const bool other = (swap & (play ? 1 : 2)) != 0, A = (other ? g.buttonB : g.buttonA).pressed, B = (other ? g.buttonA : g.buttonB).pressed; uint32_t b = 0; auto on = [&](Key k, bool v) { if (v) b |= 1u << (int)k; }; auto had = [&](Key k) { return (was >> (int)k & 1) != 0; }; const float x = g.leftThumbstick.xAxis.value, y = g.leftThumbstick.yAxis.value; GCControllerDirectionPad* d = g.dpad;
    // Sticks and triggers let go later than they take hold, so nothing flutters. A trigger takes hold early: a flipper must not wait for the end of its travel.
    if (play) {
        on(Key::FlipL, g.leftTrigger.value > (had(Key::FlipL) ? 0.14f : 0.24f) || g.leftShoulder.pressed || d.left.pressed); on(Key::FlipR, g.rightTrigger.value > (had(Key::FlipR) ? 0.14f : 0.24f) || g.rightShoulder.pressed || B); on(Key::Launch, A);
        on(Key::NudgeL, x < (had(Key::NudgeL) ? -0.40f : -0.72f)); on(Key::NudgeR, x > (had(Key::NudgeR) ? 0.40f : 0.72f)); on(Key::NudgeU, d.up.pressed || y > (had(Key::NudgeU) ? 0.40f : 0.72f)); on(Key::View, g.buttonX.pressed); on(Key::Back, g.buttonMenu.pressed);
    } else { const bool l = d.left.pressed || x < (had(Key::Left) ? -0.35f : -0.55f), r = d.right.pressed || x > (had(Key::Right) ? 0.35f : 0.55f); on(Key::Left, l && !r); on(Key::Right, r && !l); on(Key::Up, d.up.pressed || y > (had(Key::Up) ? 0.4f : 0.6f)); on(Key::Down, d.down.pressed || y < (had(Key::Down) ? -0.4f : -0.6f)); on(Key::Ok, A); on(Key::Back, B || g.buttonMenu.pressed); }
    return b;
}
// A button that opened or closed a screen, or that has just changed its meaning, does nothing more until it is let go.
bool feedPad(Game& game, GCExtendedGamepad* g, uint32_t& was, double now) {
    const bool play = game.screen == Screen::Play; const int swap = game.set.swap; if (play) game.pull(std::max(0.f, -g.rightThumbstick.yAxis.value)); const uint32_t b = readPad(g, play, was, swap), d = b ^ was; if (!d) return false; was = b;
    for (int i = 0; i < (int)Key::Count; ++i) if (d >> i & 1) { game.key((Key)i, b >> i & 1, now); if ((game.screen == Screen::Play) != play || game.set.swap != swap) { was = readPad(g, game.screen == Screen::Play, 0, game.set.swap); break; } }
    return (b & d) != 0;
}
int padKind(GCController* c) { if (!c) return 0; NSString* n = c.productCategory ?: @""; return [n containsString:@"Dual"] || [n containsString:@"PlayStation"] ? 2 : 1; }
}

@implementation Rumble { CHHapticEngine* _e; __weak GCController* _c; double _last; float _lastK; bool _dead; }
- (void)play:(const Shake&)s on:(GCController*)c {
    if (!c.haptics) return; if (c != _c) { [self rest]; _c = c; _dead = false; } if (_dead) return; const double now = CACurrentMediaTime(); if (now - _last < 0.035 && s.strength <= _lastK) return; _last = now; _lastK = s.strength; NSError* err = nil;
    if (!_e) { _e = [c.haptics createEngineWithLocality:GCHapticsLocalityDefault]; _e.playsHapticsOnly = YES; _e.autoShutdownEnabled = YES; if (!_e || ![_e startAndReturnError:&err]) { _dead = true; _e = nil; return; } }
    CHHapticEventParameter *a = [[CHHapticEventParameter alloc] initWithParameterID:CHHapticEventParameterIDHapticIntensity value:std::min(1.f, s.strength)], *b = [[CHHapticEventParameter alloc] initWithParameterID:CHHapticEventParameterIDHapticSharpness value:s.sharp]; CHHapticEvent* ev = s.seconds > 0 ? [[CHHapticEvent alloc] initWithEventType:CHHapticEventTypeHapticContinuous parameters:@[a, b] relativeTime:0 duration:s.seconds] : [[CHHapticEvent alloc] initWithEventType:CHHapticEventTypeHapticTransient parameters:@[a, b] relativeTime:0];
    CHHapticPattern* p = [[CHHapticPattern alloc] initWithEvents:@[ev] parameters:@[] error:&err]; id<CHHapticPatternPlayer> pl = p ? [_e createPlayerWithPattern:p error:&err] : nil; if (![pl startAtTime:0 error:&err]) { [_e startAndReturnError:nil]; }
}
- (void)rest { [_e stopWithCompletionHandler:nil]; _e = nil; }
@end
