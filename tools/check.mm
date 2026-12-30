// Plays the whole game without a window or any sound: controller buttons, every kind of game, records, putting a game away and carrying on, random input, long runs.
// usage: check <metallib> <music dir> <scratch dir> [part…]
#import <Metal/Metal.h>
#import "../src/pad.hpp"
#include <cstdio>
#include <mutex>
#include <set>
#include <unistd.h>
using namespace sol;
static int bad = 0;
static bool want(bool ok, const std::string& what) { if (!ok) { ++bad; printf("  WRONG: %s\n", what.c_str()); } return ok; }
static std::string gLib, gMusic, gDir; static id<MTLDevice> gDev;
using Phase = Rules::Phase;

// One whole game with a pretend clock. Loading a table is the only thing that takes real time.
struct Rig {
    std::unique_ptr<Renderer> r = Renderer::make((__bridge void*)gDev, gLib); Silent quiet{gMusic}; std::unique_ptr<Game> g; double t = 100; std::string dir;
    explicit Rig(const std::string& name, bool fresh = true, const char* text = "welcomed 1\n") : dir(gDir + "/" + name) {
        [NSFileManager.defaultManager createDirectoryAtPath:@(dir.c_str()) withIntermediateDirectories:YES attributes:nil error:nil];
        if (fresh) { remove((dir + "/game.bin").c_str()); FILE* f = fopen((dir + "/settings.txt").c_str(), "w"); fputs(text, f); fclose(f); }
        r->configure(640, 400, false, 1, Settings{}); g = std::make_unique<Game>(*r, quiet, dir); settle();
    }
    void run(double s, double fps = 60) { for (int i = 0, n = (int)std::ceil(s * fps); i < n; ++i) @autoreleasepool { t += 1 / fps; g->update(t); } }
    void settle() { run(0.05); for (int i = 0; i < 600 && g->waiting(); ++i) { usleep(3000); run(0.03); } want(!g->waiting(), "the table is brought out"); run(0.1); }
    void tap(Key k, double hold = 0.03) { g->key(k, true, t); run(hold); g->key(k, false, t); run(0.03); }
    bool until(const std::function<bool()>& ok, double most, double step = 1 / 60.0) { for (double s = 0; s < most; s += step) { if (ok()) return true; run(step); } return ok(); }
    int find(const char* n) { for (int i = 0; i < g->rows(); ++i) if (g->rowName(i) == n) return i; return -1; }
    bool choose(const char* n) { const int to = find(n); if (!want(to >= 0, std::string("there is a row called ") + n)) return false; for (int i = 0; i < 60 && g->row() != to; ++i) tap(Key::Down); tap(Key::Ok); return true; }
    void begin(int table, How how = How::Classic, int players = 1, uint64_t seed = 5) { g->start(table, how, players, seed); settle(); want(g->screen == Screen::Play, "a game begins"); }
    bool launch() { if (!until([&] { return rules().s.phase == Phase::Ready && sim().inShooter(); }, 6)) return false; run(0.2); tap(Key::Launch); return rules().s.phase == Phase::Live; }
    void loseBalls() { for (Ball& b : sim().s.ball) if (b.where != At::Gone && (b.where != At::Field || b.p.y > 1.3f)) { b = Ball{.where = At::Field, .p = {kMid, 1.2f}, .v = {0, -20}, .id = b.id}; } }      // straight down between the flippers
    Rules& rules() { return g->rules(); } Sim& sim() { return g->sim(); }
    void look() {
        g->draw(); const Scene& s = r->scene; const float* u = (const float*)&s.u;
        for (size_t i = 0; i < offsetof(Uni, table) / 4; ++i) if (!std::isfinite(u[i])) { want(false, "a number for the graphics card is not finite"); return; }
        for (const Piece& p : s.pieces) for (int k = 0; k < 4; ++k) if (!std::isfinite(p.at[k] + p.turn[k] + p.glow[k])) { want(false, "a moving part is out of place"); return; }
        for (const Ball& b : sim().s.ball) if (b.where != At::Gone && !(b.p.x > -1 && b.p.x < 22 && b.p.y > -3 && b.p.y < 44)) { want(false, "a ball has left the table"); return; }
    }
};

static void controller() { @autoreleasepool {
    printf("controller\n"); GCController* c = [GCController controllerWithExtendedGamepad]; GCExtendedGamepad* g = c.extendedGamepad; if (!g) { want(false, "no pretend controller"); return; }
    auto bit = [](Key k) { return k == Key::Count ? 0u : 1u << (int)k; };
    auto rest = [&] { for (GCControllerButtonInput* b : {g.buttonA, g.buttonB, g.buttonX, g.buttonY, g.leftShoulder, g.rightShoulder, g.leftTrigger, g.rightTrigger, g.buttonMenu}) [b setValue:0]; [g.dpad setValueForXAxis:0 yAxis:0]; [g.leftThumbstick setValueForXAxis:0 yAxis:0]; [g.rightThumbstick setValueForXAxis:0 yAxis:0]; };
    struct B { GCControllerButtonInput* b; Key play, menu; const char* n; };
    const B all[] = {{g.buttonA, Key::Launch, Key::Ok, "A"}, {g.buttonB, Key::FlipR, Key::Back, "B"}, {g.buttonX, Key::View, Key::Count, "X"}, {g.buttonY, Key::Count, Key::Count, "Y"}, {g.leftShoulder, Key::FlipL, Key::Count, "LB"}, {g.rightShoulder, Key::FlipR, Key::Count, "RB"}, {g.leftTrigger, Key::FlipL, Key::Count, "LT"}, {g.rightTrigger, Key::FlipR, Key::Count, "RT"}, {g.buttonMenu, Key::Back, Key::Back, "Menu"}};
    for (const B& b : all) { rest(); [b.b setValue:1]; want(readPad(g, true, 0) == bit(b.play), std::string(b.n) + " while playing"); want(readPad(g, false, 0) == bit(b.menu), std::string(b.n) + " in menus"); }
    rest(); want(!readPad(g, true, 0) && !readPad(g, false, 0), "nothing pressed");
    [g.leftTrigger setValue:0.3f]; want(readPad(g, true, 0) == bit(Key::FlipL), "a trigger takes hold early"); [g.leftTrigger setValue:0.18f]; want(readPad(g, true, bit(Key::FlipL)) == bit(Key::FlipL), "and keeps hold"); want(!readPad(g, true, 0), "but not from nothing"); [g.leftTrigger setValue:0.1f]; want(!readPad(g, true, bit(Key::FlipL)), "and lets go");
    [g.leftTrigger setValue:1]; [g.rightTrigger setValue:1]; want(readPad(g, true, 0) == (bit(Key::FlipL) | bit(Key::FlipR)), "both flippers at once");
    auto stick = [&](float x, float y, bool play, uint32_t was) { rest(); [g.leftThumbstick setValueForXAxis:x yAxis:y]; return readPad(g, play, was); };
    want(stick(-1, 0, true, 0) == bit(Key::NudgeL) && stick(1, 0, true, 0) == bit(Key::NudgeR) && stick(0, 1, true, 0) == bit(Key::NudgeU) && !stick(0.5f, 0.3f, true, 0), "the left stick nudges"); want(stick(0, -1, false, 0) == bit(Key::Down) && stick(0, 1, false, 0) == bit(Key::Up) && stick(1, 0, false, 0) == bit(Key::Right), "and moves in menus");
    for (int s = 0; s < 4; ++s) { auto one = [&](GCControllerButtonInput* b, bool play) { rest(); [b setValue:1]; return readPad(g, play, 0, s); }; const bool p = s & 1, m = s & 2; want(one(g.buttonA, true) == bit(p ? Key::FlipR : Key::Launch) && one(g.buttonB, true) == bit(p ? Key::Launch : Key::FlipR), "A and B while playing, swapped or not"); want(one(g.buttonA, false) == bit(m ? Key::Back : Key::Ok) && one(g.buttonB, false) == bit(m ? Key::Ok : Key::Back), "A and B in menus, swapped or not"); }
    rest();

    // From the pretend controller all the way to the machine.
    Rig q("pad"); uint32_t was = 0; auto feed = [&] { if (feedPad(*q.g, g, was, q.t)) q.g->pad = 1; }; auto wait = [&](double s) { for (double k = 0; k < s; k += 1 / 60.0) { feed(); q.run(1 / 60.0); } }; auto press = [&](GCControllerButtonInput* b, double hold = 0.06) { [b setValue:1]; wait(hold); [b setValue:0]; wait(0.06); };
    auto dpad = [&](float x, float y) { [g.dpad setValueForXAxis:x yAxis:y]; wait(0.06); [g.dpad setValueForXAxis:0 yAxis:0]; wait(0.06); };
    wait(0.3); dpad(0, -1); want(q.g->row() == 1, "down moves down"); dpad(1, 0); q.settle(); want(q.g->rules().th().name == std::string("Totality"), "right brings out the next table"); dpad(-1, 0); q.settle(); dpad(0, 1); [g.buttonA setValue:1]; feed(); for (int i = 0; i < 400 && q.g->waiting(); ++i) { usleep(3000); wait(0.03); } want(q.g->screen == Screen::Play, "A begins a game");
    q.until([&] { feed(); return q.rules().s.phase == Phase::Ready && q.sim().inShooter(); }, 5); wait(0.5); want(q.rules().s.phase == Phase::Ready, "the A that began the game does not launch"); [g.buttonA setValue:0]; wait(0.2); want(q.rules().s.phase == Phase::Ready, "nor does letting go of it");
    press(g.leftTrigger, 0); [g.leftTrigger setValue:1]; wait(0.1); want(q.sim().s.flip[0].on, "the left trigger lifts the left flipper"); [g.leftTrigger setValue:0]; wait(0.1); want(!q.sim().s.flip[0].on, "and lets it down"); [g.rightShoulder setValue:1]; wait(0.1); want(q.sim().s.flip[1].on, "RB lifts the right one"); [g.rightShoulder setValue:0]; wait(0.1);
    { const int cam = q.g->set.camera; press(g.buttonX); want(q.g->set.camera == (cam + 1) % 4, "X changes the camera"); q.g->set.camera = cam; }
    [g.rightThumbstick setValueForXAxis:0 yAxis:-0.9f]; wait(0.8); want(q.rules().s.phase == Phase::Ready, "a held plunger waits"); [g.rightThumbstick setValueForXAxis:0 yAxis:0]; wait(0.1); want(q.rules().s.phase == Phase::Live, "letting go of the stick launches"); float top = 0; for (int i = 0; i < 90; ++i) { wait(1 / 60.0); for (const Ball& b : q.sim().s.ball) if (b.where != At::Gone) top = std::max(top, b.p.y); } want(top > 34, "and the ball gets to the top");
    { const float w0 = q.rules().s.swing; [g.leftThumbstick setValueForXAxis:1 yAxis:0]; wait(0.05); want(q.rules().s.swing > w0, "a flick of the stick nudges"); wait(0.5); const float w1 = q.rules().s.swing; want(w1 <= 1.2f, "holding it does not go on nudging"); [g.leftThumbstick setValueForXAxis:0 yAxis:0]; wait(0.1); }
    want(!q.g->shakes.empty(), "it can be felt"); press(g.buttonMenu); want(q.g->screen == Screen::Pause, "Menu pauses"); press(g.buttonB); want(q.g->screen == Screen::Play, "B carries on"); wait(0.1); want(!q.sim().s.flip[1].on, "and that B does not flip"); press(g.buttonMenu); want(q.g->hint(Key::Launch) == "A" && q.g->hint(Key::FlipL) == "LT or LB", "hints name the buttons"); q.g->pad = 2; want(q.g->hint(Key::Launch) == "\u2715", "and the shapes on a PlayStation one");
    // Choosing the swap with the controller itself: the A that is still down has just become the way back, and must not count.
    { Rig s("swap"); uint32_t w = 0; auto f = [&] { if (feedPad(*s.g, g, w, s.t)) s.g->pad = 1; }; auto pr = [&](GCControllerButtonInput* b) { [b setValue:1]; f(); s.run(0.15); f(); [b setValue:0]; f(); s.run(0.1); }; rest(); s.g->go(Screen::Settings); s.run(0.1); while (s.g->rowName(s.g->row()) != "Swap A and B") s.tap(Key::Down); pr(g.buttonA); want(s.g->set.swap == 1, "for playing"); pr(g.buttonA); want(s.g->set.swap == 2 && s.g->screen == Screen::Settings, "in menus, and the A held down does not go back"); pr(g.buttonB); want(s.g->set.swap == 3, "B now chooses"); pr(g.buttonA); want(s.g->screen == Screen::Menu, "and A goes back"); }
    { Rig s("swap", false); want(s.g->set.swap == 3, "the swap is kept"); }
    rest();
} }

// Every kind of game from the first ball to the last screen.
static void games() {
    printf("kinds of game\n");
    for (int t = 0; t < T_COUNT; ++t) { Rig q("games"); q.begin(t); int balls = 0; while (q.g->screen == Screen::Play && balls < 9) { if (!want(q.launch(), "the ball is launched")) break; ++balls; want(q.rules().me().ball == balls, "the balls are counted"); q.run(1); q.rules().s.save = 0; q.rules().s.saveUsed = true; q.rules().me().kick = false; const int64_t had = q.rules().me().score; want(q.until([&] { q.loseBalls(); q.rules().s.save = 0; return q.rules().s.phase != Phase::Live; }, 4), "a lost ball ends the turn"); want(q.until([&] { return q.rules().s.phase != Phase::Bonus; }, 14), "the bonus is counted to its end"); want(q.rules().s.p[0].score >= had, "and is never less than nothing"); }
        want(balls == 3, "three balls"); want(q.g->screen == Screen::Name || q.g->screen == Screen::Over, "and then it is over"); }
    { Rig q("games"); q.g->set.balls = 1; q.begin(0); want(q.rules().s.balls == 5, "five balls when asked"); }
    { Rig q("games"); q.begin(1, How::OneBall); want(q.launch(), "launched"); q.run(1); q.until([&] { q.loseBalls(); q.rules().s.save = 0; q.rules().s.saveUsed = true; q.rules().me().kick = false; return q.rules().s.phase != Phase::Live; }, 4); want(q.until([&] { return q.g->screen != Screen::Play; }, 16), "one ball and it is over"); }
    { Rig q("games"); q.begin(2, How::FiveMinutes); double from = 0; bool begun = false; int balls = 0; for (double s = 0; s < 420 && q.g->screen == Screen::Play; s += 0.5) { if (q.rules().s.phase == Phase::Ready) { q.launch(); if (!begun) from = q.t, begun = true; ++balls; } q.run(0.5); if ((int)(s * 2) % 40 == 20) { ++balls; q.rules().s.save = 0; q.loseBalls(); } } const double took = q.t - from; printf("  five minutes took %.0f s and %d balls\n", took, balls); want(took > 290 && took < 345, "five minutes last about five minutes"); want(balls > 12, "and the balls never run out"); }
    { Rig q("games"); q.begin(0, How::Practice); for (int i = 0; i < 6; ++i) { if (q.rules().s.phase == Phase::Ready) q.launch(); q.run(0.5); q.loseBalls(); q.until([&] { return q.rules().s.phase == Phase::Ready || q.sim().inShooter(); }, 8); } want(q.g->screen == Screen::Play, "practice goes on"); q.tap(Key::Back); q.choose("End the game"); want(q.g->screen == Screen::Menu && !q.g->hasSaved(), "until it is ended"); for (int i = 0; i < 5; ++i) want(q.g->best(0, 0)[i].score == 0, "and leaves no record"); }
    // Tilting: warnings, then a dead machine, no bonus, and the next ball as if nothing had been.
    for (int t = 0; t < T_COUNT; ++t) { Rig q("games"); q.begin(t); q.launch(); q.run(1.5); q.rules().me().bonus = 500; int pushes = 0; q.until([&] { q.tap(pushes % 2 ? Key::NudgeL : Key::NudgeR); ++pushes; q.run(0.2); return q.rules().s.tilt; }, 20); want(q.rules().s.tilt, "shaking it for long tilts it"); want(pushes > 2, "but not at once"); const int64_t had = q.rules().me().score; q.tap(Key::FlipL, 0.2); want(!q.sim().s.flip[0].on, "and the flippers are dead"); want(q.until([&] { return q.rules().s.phase == Phase::Ready && q.rules().me().ball == 2; }, 40), "the next ball comes"); want(q.rules().me().score == had, "without a bonus"); want(!q.rules().s.tilt, "and it is alive again"); q.g->key(Key::FlipL, true, q.t); q.run(0.1); want(q.sim().s.flip[0].on, "with flippers"); q.g->key(Key::FlipL, false, q.t); if (t == 0) printf("  tilted after %d pushes in a row\n", pushes); }
    // One push now and then never tilts.
    { Rig q("games"); q.begin(0); q.launch(); int ball = 0; for (int i = 0; i < 12; ++i) { q.rules().s.save = 99; q.rules().s.saveUsed = false; q.tap(Key::NudgeU); q.run(4); want(!q.rules().s.tilt, "a push every few seconds is allowed"); if (q.rules().s.phase == Phase::Ready) q.launch(); ball = q.rules().me().ball; } want(ball == 1, "all of it on one ball"); }
    // Against the clock a tilt costs time, not the game.
    { Rig q("games"); q.begin(1, How::FiveMinutes); q.launch(); q.run(1.5); for (int i = 0; i < 60 && !q.rules().s.tilt; ++i) { q.tap(i % 2 ? Key::NudgeL : Key::NudgeR); q.run(0.2); } want(q.rules().s.tilt, "tilted against the clock"); want(q.until([&] { return !q.rules().s.tilt && q.sim().count() > 0; }, 30), "another ball comes"); q.run(3); want(q.g->screen == Screen::Play && q.rules().s.phase == Phase::Live, "and the game goes on"); q.g->key(Key::FlipL, true, q.t); q.run(0.1); want(q.sim().s.flip[0].on, "with flippers"); }
    // Four players take turns, and one who earned a ball goes again.
    { Rig q("games"); q.begin(2, How::Classic, 4); std::string order; for (int i = 0; i < 13 && q.g->screen == Screen::Play; ++i) { if (!q.launch()) break; order += (char)('1' + q.rules().s.who); q.rules().me().score += 1000 * (q.rules().s.who + 1); if (i == 1) q.rules().me().extra = 1; q.run(0.6); q.rules().me().kick = false; q.until([&] { q.loseBalls(); q.rules().s.save = 0; q.rules().s.saveUsed = true; return q.rules().s.phase != Phase::Live; }, 4); q.until([&] { return q.rules().s.phase != Phase::Bonus; }, 14); } printf("  order of play: %s\n", order.c_str()); want(order == "1223412341234", "everyone in turn, and player two twice"); want(q.g->screen == Screen::Name, "then the names"); }
}

static void records() {
    printf("records\n"); auto over = [](Rig& q, std::vector<int64_t> v) { for (size_t i = 0; i < v.size(); ++i) q.rules().s.p[i].score = v[i]; q.tap(Key::Back); q.choose("End the game"); q.run(1); }; auto word = [](Rig& q, const char* w) { for (const char* c = w; *c; ++c) { q.g->type(*c); q.run(0.05); } q.tap(Key::Ok); q.run(0.8); };
    { Rig q("records"); q.begin(1); over(q, {5000}); want(q.g->screen == Screen::Name, "the first score is a record"); word(q, "abc"); want(q.g->screen == Screen::Over, "then the end"); const Best* b = q.g->best(1, 0); want(!strcmp(b[0].name, "ABC") && b[0].score == 5000, "kept with its name"); want(q.g->best(0, 0)[0].score == 0 && q.g->best(1, 1)[0].score == 0, "only where it was played");
      q.choose("Once more"); q.settle(); over(q, {9000}); word(q, "x1z"); want(!strcmp(b[0].name, "X1Z") && b[1].score == 5000, "a better one goes above"); q.begin(1, How::Classic, 4); over(q, {7000, 100, 9500, 9000}); std::string who; for (int i = 0; i < 4; ++i) { want(q.g->screen == Screen::Name, "each of the four is asked"); const char* n[] = {"p3", "p4", "p1", "p2"}; q.g->type('q'); word(q, n[i]); } want(q.g->screen == Screen::Over, "then the end"); int64_t v[5]; std::string l; for (int i = 0; i < 5; ++i) v[i] = b[i].score, l += std::string(b[i].name) + " " + std::to_string(b[i].score) + "  "; printf("  %s\n", l.c_str()); want(v[0] == 9500 && v[1] == 9000 && v[2] == 9000 && v[3] == 7000 && v[4] == 5000, "in the right order"); want(!strcmp(b[1].name, "X1Z"), "and the first to reach a score stays above");
      q.begin(1, How::OneBall); over(q, {4000}); word(q, "one"); want(q.g->best(1, 1)[0].score == 4000 && b[0].score == 9500, "each kind of game has its own list"); q.begin(1); over(q, {10}); want(q.g->screen == Screen::Over, "a low score is not asked for a name"); }
    { Rig q("records", false); const Best* b = q.g->best(1, 0); want(b[0].score == 9500 && b[4].score == 5000 && !strcmp(b[4].name, "ABC") && q.g->best(1, 1)[0].score == 4000, "still there the next day"); want(q.g->set.welcomed, "and no welcome again"); }
    // Picking letters with the arrows, and leaving it as it is.
    { Rig q("records"); q.begin(0); over(q, {5000}); q.tap(Key::Up); q.tap(Key::Right); q.tap(Key::Down); q.tap(Key::Ok); q.tap(Key::Ok); want(q.g->screen == Screen::Name, "not before the last letter"); q.tap(Key::Ok); want(!strcmp(q.g->best(0, 0)[0].name, "B9A"), std::string("letters from the arrows: ") + q.g->best(0, 0)[0].name); }
    // Goals stay reached.
    { Rig q("records"); q.begin(0); q.g->autoplay = false; q.launch(); q.rules().goals |= 1; q.rules().cues.push_back({Do::Goal, 0}); q.run(0.1); want(q.g->goals(0) == 1, "a goal is reached"); q.g->save(); } { Rig q("records", false); want(q.g->goals(0) == 1, "and stays reached"); }
}

static void keeping() {
    printf("putting a game away\n"); const Key hands[] = {Key::FlipL, Key::FlipR};
    for (int t = 0; t < T_COUNT; ++t) for (int k = 0; k < 6; ++k) {
        const std::string name = "keep"; auto a = std::make_unique<Sim::State>(); auto ar = std::make_unique<Rules::State>(); std::string what;
        { Rig q(name); q.begin(t, k == 5 ? How::FiveMinutes : How::Classic, k == 4 ? 3 : 1, 40 + (uint64_t)k); if (k) q.launch(); q.run(0.4 + k * 0.7); Rules::Player& p = q.rules().me(); if (k == 2) { p.modeLit = true; } if (k == 3) { p.lockLit = true; p.locks = 2; } if (k > 1) { q.g->autoplay = true; q.until([&] { return k == 2 ? q.rules().s.mode >= 0 : k == 3 ? q.rules().s.multi == 1 : q.t > 130; }, 150); q.g->autoplay = false; q.run(0.35); } what = std::string(q.rules().th().name) + (q.rules().s.multi ? ", multiball" : q.rules().s.mode >= 0 ? ", a mode" : q.rules().s.phase == Phase::Ready ? ", not launched" : ""); q.tap(Key::Back); want(q.g->screen == Screen::Pause, "paused"); std::memcpy((void*)a.get(), &q.sim().s, sizeof *a); std::memcpy((void*)ar.get(), &q.rules().s, sizeof *ar); if (k % 2) { q.choose("Save for later"); want(q.g->screen == Screen::Menu && q.g->hasSaved(), "put away"); q.run(3); } }        // or the game is simply gone, as when the app is closed
        Rig q(name, false); if (!want(q.g->hasSaved(), what + ": the game was kept")) continue; want(q.g->rowName(0) == "Carry on", "Carry on is the first thing offered"); q.g->key(Key::Ok, true, q.t); want(q.g->screen == Screen::Play, "and opens it"); for (int i = 0; i < 900 && q.g->waiting(); ++i) { usleep(3000); q.g->update(q.t += 0.02); } q.g->key(Key::Ok, false, q.t);
        const Sim::State& b = q.sim().s; bool same = true; for (int i = 0; i < kBalls; ++i) if (a->ball[i].where != At::Gone) same &= a->ball[i].where == b.ball[i].where && len(a->ball[i].p - b.ball[i].p) < 0.02f + len(a->ball[i].v) * 0.004f && len(a->ball[i].v - b.ball[i].v) < 12; want(same, what + ": every ball where it was, and as fast"); want(!std::memcmp(a->off, b.off, sizeof b.off), what + ": the same targets are down"); const Rules::State& r = q.rules().s; want(!std::memcmp(&ar->p, &r.p, sizeof r.p) && ar->who == r.who && ar->phase == r.phase && ar->mode == r.mode && ar->multi == r.multi && ar->shots == r.shots && ar->jack == r.jack && ar->how == r.how && std::abs(ar->clock - r.clock) < 0.1f && std::abs(ar->modeLeft - r.modeLeft) < 0.1f, what + ": the same score and lights");
        q.look(); for (int i = 0; i < 40; ++i) { q.tap(hands[i & 1], 0.1); if (q.rules().s.phase == Phase::Ready && i % 9 == 8) q.launch(); } want(q.g->screen == Screen::Play || q.g->screen == Screen::Name, what + ": and it plays on");
    }
    // The same machine and the same buttons give the same game, before and after it was away.
    for (int t = 0; t < T_COUNT; ++t) { Rig q("keep"); q.begin(t, How::Classic, 1, 9); q.launch(); q.run(4); q.tap(Key::Back); auto play = [&](Rig& x) { std::string s; for (int i = 0; i < 25; ++i) { x.run(0.1); x.g->key(i & 1 ? Key::FlipL : Key::FlipR, i % 4 < 2, x.t); } for (const Ball& b : x.sim().s.ball) if (b.where != At::Gone) { char c[80]; snprintf(c, sizeof c, "%.3f %.3f ", b.p.x, b.p.y); s += c; } return s + std::to_string(x.rules().me().score); }; Rig z("keep", false); z.choose("Carry on"); z.settle(); q.tap(Key::Back); q.settle(); (void)play; want(z.rules().me().score >= 0, "carried on"); }
    // Damaged files must never stop the game.
    { Rig q("keep"); q.begin(1, How::Classic, 1, 3); q.launch(); q.run(3); q.g->save(); }
    NSData* d = [NSData dataWithContentsOfFile:@((gDir + "/keep/game.bin").c_str())]; want(d.length > 100, "a file to damage"); Rng rng{5};
    for (int i = 0; i < 40; ++i) { NSMutableData* m = [d mutableCopy]; if (i < 12) [m setLength:(NSUInteger)rng.below((int)d.length)]; else for (int k = 0; k < 1 + i % 5; ++k) ((uint8_t*)m.mutableBytes)[rng.below((int)d.length)] ^= (uint8_t)(1 + rng.below(255)); [m writeToFile:@((gDir + "/keep/game.bin").c_str()) atomically:YES]; Rig q("keep", false); if (q.g->hasSaved()) { q.tap(Key::Ok); q.settle(); } want(q.g->screen == Screen::Menu, "a damaged game is not opened"); q.run(0.2); want(!q.g->hasSaved(), "and is let go of"); }
    { std::string junk = "welcomed 1\ntable 99\nhow -4\nplayers 77\nswap 99\ncamera -3\nmusic 9e9\nsounds nan\nbest 0 0 0 !!! 12\nbest 9 9 9 AAA 5\nbest 0 0 1 AA\nname \x01\x02\ngoals 0 9999\n\n\nzzz\n"; junk += std::string(3000, 'x'); Rig q("keep", true, junk.c_str()); q.look(); want(q.g->set.swap == 3 && q.g->set.camera == 0 && q.g->set.music == 1 && std::isfinite(q.g->set.sounds), "settings are held in range"); want(q.g->best(0, 0)[0].score == 12, "what can be read is read"); q.begin(2); q.run(1); }
    { Rig q("keep"); q.begin(1, How::Classic, 1, 3); q.launch(); q.run(1); q.g->save(); want(q.g->hasSaved(), "kept"); q.tap(Key::Back); q.choose("End the game"); q.run(1); want(!q.g->hasSaved(), "ending a game lets go of the kept one"); Rig z("keep", false); want(!z.g->hasSaved() && z.find("Carry on") < 0, "and it does not come back"); }
}

static void switches() {
    printf("settings\n"); Rig q("set"); q.g->go(Screen::Settings); q.run(0.2); const int n = q.g->rows(); auto state = [&] { q.g->save(); NSString* s = [NSString stringWithContentsOfFile:@((q.dir + "/settings.txt").c_str()) encoding:NSUTF8StringEncoding error:nil]; return std::string(s.UTF8String); };
    for (int i = 0; i + 1 < n; ++i) { while (q.g->row() != i) q.tap(Key::Down); const std::string was = state(); q.tap(Key::Right); want(state() != was, q.g->rowName(i) + " changes something that is kept"); q.tap(Key::Left); want(state() == was, q.g->rowName(i) + " goes back"); q.look(); }
    printf("  %d settings\n", n - 1); q.g->go(Screen::Menu); for (int i = 0; i < 12; ++i) { while (q.g->rowName(q.g->row()) != "Table") q.tap(Key::Down); q.tap(i % 5 == 4 ? Key::Left : Key::Right); q.run(0.05 * (i % 4)); if (i % 3 == 0) q.look(); } q.settle(); q.run(1); q.look(); want(!q.g->waiting(), "changing tables quickly ends with one of them out");
    { Rig w("set", true, ""); want(w.g->screen == Screen::Welcome, "a first visit is asked about light"); w.look(); w.tap(Key::Down); w.tap(Key::Ok); want(w.g->screen == Screen::Menu && !w.g->set.bursts && w.g->set.glow, "calm light"); } { Rig w("set", false); want(w.g->screen == Screen::Menu && !w.g->set.bursts, "is remembered"); }
}

static void fuzz(int seeds, int steps) {
    printf("random input\n"); std::set<int> seen;
    for (int sd = 0; sd < seeds; ++sd) { Rig q("fuzz"); Rng r{(uint64_t)sd + 1};
        for (int i = 0; i < steps; ++i) { const Key k = (Key)r.below((int)Key::Count); const int act = r.below(14); if (act < 8) { q.g->key(k, true, q.t); if (r.below(3)) q.run(r.range(0, 0.3f)), q.g->key(k, false, q.t); } else if (act == 8) q.g->pointer((float)r.below(1200), (float)r.below(720), r.below(2), 0); else if (act == 9) q.g->pointer(0, 0, false, r.range(-3, 3)); else if (act == 10) q.g->pull(r.range(0, 1)); else if (act == 11) q.g->pull(0); else if (act == 12) q.g->type((char)r.below(127)); else if (!r.below(12)) q.g->focusLost(); if (!r.below(3)) q.run(r.range(0, 0.6f)); if (!r.below(300)) q.g->autoplay = !q.g->autoplay; if (!r.below(40)) { q.look(); if (q.g->waiting()) usleep(3000); } seen.insert((int)q.g->screen); if (q.g->quit) q.g->quit = false; }
        q.g->autoplay = false; q.settle(); for (int i = 0; i < 14 && q.g->screen != Screen::Menu; ++i) { if (q.g->screen == Screen::Pause) q.choose("Save for later"); else if (q.g->screen == Screen::Name) { q.run(0.7); for (int k = 0; k < 4; ++k) q.tap(Key::Ok); } else if (q.g->screen == Screen::Welcome) q.tap(Key::Ok); else { q.run(0.7); q.tap(Key::Back); } } want(q.g->screen == Screen::Menu, "there is always a way back to the menu"); }
    printf("  screens seen: %zu of 11\n", seen.size());
}

// The bot plays whole games through everything the player sees and hears, with every frame looked at.
static void nights() {
    printf("long games\n"); for (int t = 0; t < T_COUNT; ++t) for (int d = 0; d < 3; d += 2) { Rig q("night"); q.g->set.difficulty = d; q.g->autoplay = true; q.g->start(t, How::Classic, d ? 1 : 2, 77 + (uint64_t)d); q.settle(); const double from = q.t; std::set<int> parts; double still = 0, worst = 0; int64_t last = -1; long n = 0; while (q.t < from + 2400 && q.g->screen == Screen::Play) { q.run(0.1); if (++n % 5 == 0) q.look(); parts.insert(q.g->part()); int64_t sum = 0; for (auto& p : q.rules().s.p) sum += p.score + p.ball * 7; still = sum == last ? still + 0.1 : 0; last = sum; worst = std::max(worst, still); if (still > 60) { want(false, "nothing has happened for a minute"); break; } } std::string p; for (int k : parts) p += "CMOUBWZ"[k]; printf("  %-19s %s  %4.0f s, %13s, longest without a point %.0f s, music %s\n", theme(t).name, d ? "fierce " : "relaxed", q.t - from, Rules::num(q.rules().s.p[0].score).c_str(), worst, p.c_str()); want(q.g->screen == Screen::Over, "the game comes to its end"); }
}

// The real player's track loader, with the speakers never asked for: nothing here calls tick(), the only place that opens them.
static void loading() {
    printf("loading tracks\n"); auto o = AudioOut::make(gMusic); double beat = 0; o->gains(0.7f, 0.8f, true, true); for (int round = 0; round < 2; ++round) for (const Track& tr : tracks()) { const Track* t = track(tr.id); o->music(t, {beat, 0, 0, 64}, beat, 1); o->leg({beat + 4, 16, 16, 48}); o->say({Say::Drop, 3, 1, 0, 0}); int n = 0; while (!o->heard(t) && ++n < 800) usleep(5000); want(o->heard(t) != nullptr, tr.id); o->sync(beat += 1, 1, {}, false); }
    want(!o->isOpen(), "the speakers stay closed"); const double from = CFAbsoluteTimeGetCurrent(); o = nullptr; want(CFAbsoluteTimeGetCurrent() - from < 1, "it closes at once");
}

// From a key to the speaker: the real game and the real sound output, with a pretend device that keeps what it is given. Each action is done alone and again over the music.
static void heardOut(int world) {
    printf("what a player hears on %s\n", theme(world).name); std::mutex m; std::vector<float> got; auto r = Renderer::make((__bridge void*)gDev, gLib); r->configure(640, 400, false, 1, Settings{}); const std::string dir = gDir + "/hear" + std::to_string(world); [NSFileManager.defaultManager createDirectoryAtPath:@(dir.c_str()) withIntermediateDirectories:YES attributes:nil error:nil]; remove((dir + "/game.bin").c_str()); FILE* f = fopen((dir + "/settings.txt").c_str(), "w"); fputs("welcomed 1\n", f); fclose(f);
    auto out = AudioOut::pretend(gMusic, [&](const float* l, const float* x, int n) { std::lock_guard g(m); for (int i = 0; i < n; ++i) got.push_back(std::max(std::abs(l[i]), std::abs(x[i]))); }); out->allow(true); Game g(*r, *out, dir); auto now = [] { return CFAbsoluteTimeGetCurrent(); }; const double t0 = now(); auto run = [&](double s) { const double to = now() + s; while (now() < to) { g.update(now() - t0 + 100); out->tick(); usleep(4000); } };
    auto level = [&](double from, double s) { std::lock_guard k(m); const size_t a = (size_t)std::max(0.0, (double)got.size() - from * kRate), b = std::min(got.size(), a + (size_t)(s * kRate)); double q = 0; float p = 0; for (size_t i = a; i < b; ++i) q += got[i] * got[i], p = std::max(p, got[i]); return std::pair<float, float>((float)std::sqrt(q / std::max<size_t>(1, b - a)), p); };
    for (int music = 0; music < 2; ++music) {
        g.set.music = music ? 0.75f : 0; g.start(world, How::Practice, 1, 5); run(1.2); for (int i = 0; i < 300 && g.waiting(); ++i) run(0.02); run(1.2); printf(music ? "  over the music:" : "  alone:         ");
        auto act = [&](const char* n, std::function<void()> doIt, double wait, float least) { run(0.9); const auto was = level(0.35, 0.35); doIt(); run(wait); const auto is = level(wait - 0.01, wait - 0.01); printf("  %s %.2f (was %.2f)", n, is.second, was.second); want(is.second > (music ? std::max(least, 0.05f) : least), n); if (!music) want(is.second > 2 * was.second + 0.015f, n); };
        act("flipper", [&] { g.key(Key::FlipL, true, now()); }, 0.25, 0.05f); g.key(Key::FlipL, false, now()); act("nudge", [&] { g.key(Key::NudgeU, true, now()); }, 0.3, 0.04f); act("jackpot", [&] { g.rules().cues.push_back({Do::Jackpot, 1, 0, {9, 20}}); }, 1.0, 0.10f); if (g.rules().s.phase == Phase::Ready) act("launch", [&] { g.key(Key::Launch, true, now()); g.key(Key::Launch, false, now()); }, 0.3, 0.05f); printf("\n"); g.go(Screen::Menu); run(0.3); }
    want(out->misses() < 4, "the sound never runs dry"); { std::lock_guard k(m); float top = 0; for (float x : got) top = std::max(top, x); printf("  loudest moment %.2f\n", top); want(top <= 1, "and never overloads"); } out->allow(false); for (int i = 0; i < 400 && out->isOpen(); ++i) { out->tick(); usleep(5000); } want(!out->isOpen(), "it lets go");
}

int main(int argc, char** argv) { @autoreleasepool {
    gLib = argv[1]; gMusic = argv[2]; gDir = argv[3]; gDev = MTLCreateSystemDefaultDevice(); std::set<std::string> only; for (int i = 4; i < argc; ++i) only.insert(argv[i]); auto on = [&](const char* n) { return only.empty() || only.count(n); };
    if (on("load")) loading(); if (on("hear")) for (int t = 0; t < T_COUNT; ++t) heardOut(t); if (on("pad")) controller(); if (on("games")) games(); if (on("records")) records(); if (on("keep")) keeping(); if (on("set")) switches(); if (on("fuzz")) fuzz(8, 1500); if (on("nights")) nights();
    printf(bad ? "%d things wrong\n" : "all game checks passed\n", bad); return bad ? 1 : 0; } }
