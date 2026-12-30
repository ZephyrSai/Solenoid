// Solenoid - what the lamps mean: balls, saves, locks, multiballs, modes and wizards. The machine in sim.hpp only says what was touched; this decides what it is worth.
#pragma once
#include "tables.hpp"
#include <deque>

namespace sol {

enum class How : uint8_t { Classic, OneBall, FiveMinutes, Practice };
enum class Hunt : uint8_t { Rove, All, Order, Count, Each, Hurry };      // one lit shot that moves | every lit shot once | in turn | so many of one thing | each named thing once | before the value runs out
struct Shot { const char* name; const char* parts[4]; };
struct Mode { const char *name, *line; Hunt hunt; uint16_t shots; const char* part; int need; float secs; uint32_t col; int64_t each, win; };
struct Theme {
    const char *name, *line, *lanes, *sides, *bank[5], *start, *lock, *super; int nBank; Shot shots[7]; Mode modes[6]; const char *multi, *multiLine, *wizard, *wizardLine; uint16_t flow, jacks; int superShot; const char* goals[5]; uint32_t hue, hue2, deep; const char* story;
};
const Theme& theme(int table);

enum class Do : uint8_t { Serve, Launch, Skill, Lane, Lanes, Target, Bank, Drops, Shot, Combo, ModeLit, ModeOn, ModeStep, ModeWon, ModeLost, LockLit, Lock, Multi, MultiEnd, Jackpot, SuperLit, Super, FeatHit, Feat, ExtraLit, Extra, Save, Kick, KickLit, Mystery, Drain, Bonus, BonusEnd, Warn, Tilt, WizardLit, Wizard, WizardStep, WizardWon, Goal, Over, Swallow, Spit, Count };
struct Cue { Do what; int n = 0; int64_t points = 0; V2 at; };
struct Msg { std::string big, small; Do art; float secs, t = 0; int rank = 0; };        // for the display; a higher rank pushes a lower one aside
struct Glow { float v = 0; uint32_t col = 0; };

class Rules {
public:
    static constexpr int kWho = 4;
    struct Player {
        int64_t score = 0, bonus = 0; int8_t ball = 0, extra = 0, mult = 1, locks = 0, ramps = 0, next = 0, multis = 0, wizards = 0, feats = 0, hits = 0, moons = 0, hours = 0, loops = 0, springs = 0, moonHours = 0; uint8_t bank = 0, lanes = 0, sides = 0, played = 0, won = 0, drops = 0;
        bool lockLit = false, modeLit = false, wizardLit = false, extraLit = false, extraGiven = false, mystery = false, kick = true, multiHad = false; int16_t combos = 0, bestCombo = 0, spins = 0, repeats = 0; int32_t supers = 0;
    };
    enum class Phase : uint8_t { Idle, Ready, Live, Bonus, Over };
    struct State {
        Player p[kWho]; int8_t players = 1, who = 0, which = 0, hard = 1; How how = How::Classic; Phase phase = Phase::Idle; bool tilt = false, saveUsed = false, skill = false, mawOpen = false, superLit = false; int8_t serve = 0, warnings = 0, mode = -1, modeN = 0, multi = 0, jackN = 0, stage = 0, lit = 0, combo = 0, lastShot = -1, balls = 3; uint16_t shots = 0, jack = 0, wiz = 0;
        float save = 0, serveIn = 0, launchIn = 0, modeLeft = 0, comboLeft = 0, swing = 0, bonusT = 0, live = 0, quiet = 0, clock = 0, spinBonus = 1, rove = 0, shut = 0, tug = 0, hold[kBalls]{}, spoke = 0; int64_t bonusShown = 0; uint64_t seed = 1; double time = 0, multiAt = 0;
    } s;

    void begin(Sim& sim, int table, How how, int players, int hard, int balls, uint64_t seed);
    void look(Sim& sim, int table);                                  // only the table, nobody playing
    void feed(const Ev& e); void tick(float dt); bool plunge(float strength); void turnLanes(int way); void nudged(float strength); void endGame();
    Glow lamp(int i) const; std::string next() const; std::string modeLine() const; float modeShare() const; const Theme& th() const { return *th_; }
    std::vector<Cue> cues; std::deque<Msg> msgs; uint8_t goals = 0;      // goals: what has been reached in this game, one bit each
    Player& me() { return s.p[s.who]; } const Player& me() const { return s.p[s.who]; } bool playing() const { return s.phase != Phase::Idle && s.phase != Phase::Over; } int wizardParts(std::array<std::pair<std::string, bool>, 4>& out) const; void rebind(Sim& sim);
    static std::string num(int64_t v); static std::string big(int64_t v);
private:
    struct Use { uint8_t kind = 0; int8_t n = 0; int16_t part = -1; };
    void serveBall(bool fresh); void made(int shot, V2 at); void onPart(const std::string& tag, V2 at); void startMode(V2 at); void stepMode(V2 at); void winMode(V2 at); void endMode(bool won); void startMulti(V2 at); void startWizard(V2 at); void jackpot(V2 at); void lightNext(); void swallow(int ball, int part); void score(int64_t v); void cue(Do d, int n = 0, int64_t pts = 0, V2 at = {9.35f, 20}) { cues.push_back({d, n, pts, at}); } void say(std::string big, std::string small, Do art, float secs = 2, int rank = 1); void goal(int i); void drained(); void ballOver(); void featHit(V2 at, bool maw); void raise(); void hour(int n, V2 at); void checkWizard(); void lightExtra(V2 at); void bankHit(int i, V2 at);
    int part(const char* tag) const { return table_->find(tag); } bool any() const { return s.multi > 0; }
    Sim* sim_ = nullptr; const Table* table_ = nullptr; const Theme* th_ = nullptr; std::vector<int8_t> shotOf_; std::vector<Use> use_; Rng rng_;
};

} // namespace sol
