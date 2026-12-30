#include "rules.hpp"
#include <cstdio>

namespace sol {

const Theme& theme(int w) {
    static const Theme all[T_COUNT] = {
        {"Leviathan", "Something in the deep has noticed you.", "SEA", "TIDE", {"S", "O", "N", "A", "R"}, "bell", "bell", "maw", 5,
         {{"left orbit", {"left orbit"}}, {"left ramp", {"left ramp!"}}, {"flare", {"flare"}}, {"beast", {"tooth*", "beast", "maw"}}, {"bell", {"bell"}}, {"right ramp", {"right ramp!"}}, {"right orbit", {"right orbit"}}},
         {{"Siren", "Follow her light", Hunt::Rove, 0x63, nullptr, 4, 50, 0xFF6FD0, 400000, 3000000}, {"Ghost Ship", "Both ramps and both orbits", Hunt::All, 0x63, nullptr, 4, 55, 0x7CFFB8, 400000, 3000000}, {"Whirlpool", "Spin the right orbit", Hunt::Count, 0x40, "spinner", 45, 45, 0x4FA8FF, 25000, 3000000},
          {"The Nets", "Break the teeth", Hunt::Count, 0x08, "tooth", 5, 50, 0xFFC04A, 400000, 3000000}, {"St Elmo's Fire", "Any ramp, before it burns out", Hunt::Hurry, 0x22, nullptr, 3, 18, 0xB48CFF, 1500000, 3000000}, {"Black Smoker", "Bumpers", Hunt::Count, 0, "bumper", 18, 50, 0xFF5A3C, 60000, 3000000}},
         "Frenzy", "Three balls. Ramps and orbits are jackpots.", "The Deep Wakes", "Every shot, then the maw", 0x63, 0x63, 3, {"Beat a beast", "Start Frenzy", "Finish three dives", "A chain of four shots", "Wake the Leviathan"}, 0x19C8E8, 0xFFB45A, 0x02141F,
         "Ramps light a dive at the bell. SONAR lights a lock there; three locks start Frenzy. Break the teeth, strike the beast, then shoot the open maw."},
        {"Totality", "Every eclipse needs someone to be there.", "SUN", "STAR", {"moon 1", "moon 2", "moon 3"}, "singularity", "singularity", "corona", 3,
         {{"left orbit", {"left orbit"}}, {"left ramp", {"left ramp!"}}, {"flares", {"flare 1", "flare 2"}}, {"singularity", {"singularity"}}, {"corona", {"corona!"}}, {"right ramp", {"right ramp!"}}, {"right orbit", {"right orbit"}}},
         {{"Mercury", "Catch the light before it moves", Hunt::Rove, 0x63, nullptr, 4, 50, 0xE8D8C0, 400000, 3000000}, {"Venus", "Any ramp, before the clouds close", Hunt::Hurry, 0x22, nullptr, 3, 18, 0xFFD27A, 1500000, 3000000}, {"Mars", "Hit the flares", Hunt::Count, 0x04, "flare", 4, 50, 0xFF5A36, 400000, 3000000},
          {"Jupiter", "Bumpers", Hunt::Count, 0, "bumper", 18, 50, 0xFFA860, 60000, 3000000}, {"Saturn", "Ring it: both orbits and the corona", Hunt::All, 0x51, nullptr, 3, 60, 0xFFE6A0, 600000, 3000000}, {"Neptune", "Left ramp, right ramp, and again", Hunt::Order, 0x22, nullptr, 4, 55, 0x5A8CFF, 400000, 3000000}},
         "Eclipse", "Three balls. Ramps and orbits are jackpots.", "Totality", "Every shot, then the corona", 0x73, 0x63, 4, {"Finish a planet", "Loop the corona three times in a game", "Score a super jackpot", "A chain of five shots", "Reach totality"}, 0xFFB45A, 0x8C7CFF, 0x05040E,
         "Ramps light a planet at the singularity. The three moons light a lock there; three locks start Eclipse. The upper flipper sends the ball round the corona."},
        {"Grand Complication", "Twelve hours, and every one of them moves.", "XII", "GEAR", {"tick", "tock"}, "crown", "escapement", "crown", 2,
         {{"left orbit", {"left orbit"}}, {"mainspring", {"mainspring!"}}, {"escapement", {"escapement"}}, {"tourbillon", {"T", "I2", "M", "E"}}, {"repeater", {"repeater left", "repeater right"}}, {"crown", {"crown"}}, {"right orbit", {"right orbit"}}},
         {{"Chronograph", "Any lit shot stops the hand", Hunt::Hurry, 0x53, nullptr, 3, 18, 0xFF6A4A, 1500000, 3000000}, {"Minute Repeater", "Round the horseshoe", Hunt::Count, 0x10, "repeater", 3, 55, 0xFFD88A, 600000, 3000000}, {"Perpetual Calendar", "Up the mainspring: day, month, year", Hunt::Each, 0x02, "day|month|year", 3, 75, 0x8CD8FF, 600000, 4000000},
          {"Moonphase", "Up the mainspring, into the moon", Hunt::Count, 0x02, "moon", 1, 70, 0xC8D4FF, 1000000, 3000000}, {"Tourbillon", "Strike T I M E while it races", Hunt::Each, 0x08, "T|I2|M|E", 4, 55, 0x7CFFC8, 400000, 3000000}, {"Power Reserve", "Wind the spinner", Hunt::Count, 0x40, "spinner", 45, 45, 0xB8FF6A, 25000, 3000000}},
         "Escapement", "Three balls. Lit shots are jackpots.", "Midnight", "Every shot, then the crown", 0x53, 0x53, 5, {"Finish a complication", "Start Escapement", "Sink the moon twice in a game", "Eight times round the repeater", "Strike midnight"}, 0xFFC878, 0x6AD0FF, 0x0A0705,
         "The targets T I M E light a complication at the crown. Tick and tock light a lock at the escapement; three locks start the multiball. Everything you do moves the clock on; at twelve it is midnight."},
    }; return all[std::clamp(w, 0, T_COUNT - 1)];
}
const Table& table(int w) { static Table t[T_COUNT]; static bool on[T_COUNT]; if (!on[w]) { on[w] = true; t[w] = w == T_LEVIATHAN ? leviathan() : w == T_TOTALITY ? totality() : watch(); } return t[w]; }

static int rampsFor(int next) { return next == 0 ? 1 : next < 4 ? 2 : 3; }
std::string Rules::num(int64_t v) { std::string s = std::to_string(std::llabs(v)); for (int i = (int)s.size() - 3; i > 0; i -= 3) s.insert((size_t)i, "\u2009"); return v < 0 ? "-" + s : s; }
std::string Rules::big(int64_t v) { char b[32]; if (v >= 1000000) { snprintf(b, sizeof b, v % 1000000 ? "%.1f MILLION" : "%.0f MILLION", v / 1e6); return b; } return num(v); }

// ------------------------------------------------------------------------------------------------ starting
void Rules::rebind(Sim& sim) {
    sim_ = &sim; table_ = sim.table; th_ = &theme(s.which); shotOf_.assign(table_->parts.size(), -1); use_.assign(table_->lamps.size(), {});
    for (size_t i = 0; i < table_->parts.size(); ++i) for (int k = 0; k < 7; ++k) for (const char* q : th_->shots[k].parts) if (q) { const std::string p = q, &t = table_->parts[i].tag; if (p == t || (p.back() == '*' && t.rfind(p.substr(0, p.size() - 1), 0) == 0)) shotOf_[i] = (int8_t)k; }
    auto starts = [](const std::string& a, const char* b) { return a.rfind(b, 0) == 0; };
    for (size_t i = 0; i < use_.size(); ++i) { const std::string& t = table_->lamps[i].tag; Use& u = use_[i]; const int n = t.empty() || !isdigit(t.back()) ? 0 : t.back() - '0'; u.part = (int16_t)table_->find(t); if (starts(t, "arrow ")) u = {1, (int8_t)(t[6] - '0'), -1}; else if (starts(t, "lane ")) u = {2, (int8_t)(n - 1), -1}; else if (t == "left out" || t == "left in" || t == "right in" || t == "right out") u = {3, (int8_t)(t == "left out" ? 0 : t == "left in" ? 1 : t == "right in" ? 2 : 3), -1}; else if (starts(t, "mode ")) u = {5, (int8_t)n, -1}; else if (starts(t, "x")) u = {6, (int8_t)n, -1}; else if (t == "again") u.kind = 7; else if (t == "kick") u.kind = 8; else if (starts(t, "lock ")) u = {9, (int8_t)n, -1}; else if (starts(t, "feat ")) u = {10, (int8_t)n, -1}; else if (t == "wizard") u.kind = 11; else if (starts(t, "hour ")) u = {12, (int8_t)atoi(t.c_str() + 5), -1}; else { u.kind = 0; for (int k = 0; k < th_->nBank; ++k) if (t == th_->bank[k]) u = {4, (int8_t)k, u.part}; if (u.kind == 0 && u.part >= 0) u.kind = 13; } }
}
void Rules::look(Sim& sim, int w) { sim.open(table(w)); s = {}; s.which = (int8_t)w; rebind(sim); cues.clear(); msgs.clear(); const int m = part("maw"); if (m >= 0) sim.s.off[m] = 1; const int d = part("tourbillon"); if (d >= 0) sim.s.turn[d].w = 2.6f; }
void Rules::begin(Sim& sim, int w, How how, int players, int hard, int balls, uint64_t seed) {
    look(sim, w); s.how = how; s.players = (int8_t)std::clamp(players, 1, kWho); s.hard = (int8_t)hard; s.balls = (int8_t)(how == How::OneBall ? 1 : balls); s.seed = seed; rng_.reseed(seed); s.clock = 300; goals = 0; for (Player& p : s.p) p.kick = hard < 2; serveBall(true);
}
void Rules::serveBall(bool fresh) {
    Player& p = me(); if (fresh) { ++p.ball; p.bonus = 0; p.mult = 1; p.ramps = p.ramps; s.saveUsed = false; s.live = 0; s.warnings = 0; s.swing = 0; s.spinBonus = 1; s.combo = 0; s.lastShot = -1; s.mode = -1; s.multi = 0; s.jack = s.wiz = 0; s.superLit = false; s.tilt = false; sim_->s.dead = false; }
    s.phase = Phase::Ready; s.save = 0; s.serve = 0; s.launchIn = 0; s.quiet = 0; s.skill = true; s.lit = (int8_t)rng_.below(3); sim_->add(table_->shooter); raise(); cue(Do::Serve, p.ball); if (s.players > 1) say("PLAYER " + std::to_string(s.who + 1), "ball " + std::to_string(p.ball), Do::Serve, 2.2f);
}
bool Rules::plunge(float k) { if (s.phase != Phase::Ready || !sim_->inShooter()) return false; sim_->launch(mix(56, 146, sat(k)) + rng_.range(-1.5f, 1.5f)); s.phase = Phase::Live; s.save = s.how == How::Practice ? 1e9f : s.hard == 0 ? 18 : s.hard == 1 ? 11 : 6; cue(Do::Launch, 0, 0, table_->shooter); return true; }
void Rules::turnLanes(int way) { if (!playing()) return; Player& p = me(); auto spin = [&](uint8_t v, int n) { return (uint8_t)((way > 0 ? (v << 1 | v >> (n - 1)) : (v >> 1 | v << (n - 1))) & ((1 << n) - 1)); }; p.lanes = spin(p.lanes, 3); p.sides = spin(p.sides, 4); if (s.skill) s.lit = (int8_t)((s.lit + way + 3) % 3); }
void Rules::endGame() { s.phase = Phase::Over; for (Ball& b : sim_->s.ball) b.where = At::Gone; cue(Do::Over); }

void Rules::say(std::string b, std::string sm, Do art, float secs, int rank) { while (msgs.size() > 5) msgs.pop_back(); size_t at = msgs.empty() ? 0 : 1; while (at < msgs.size() && msgs[at].rank >= rank) ++at; if (!msgs.empty() && msgs[0].rank < rank) at = 0; msgs.insert(msgs.begin() + (ptrdiff_t)std::min(at, msgs.size()), {std::move(b), std::move(sm), art, secs, 0, rank}); if (at == 0 && msgs.size() > 1 && msgs[1].t > 0.8f) msgs.erase(msgs.begin() + 1); }
void Rules::score(int64_t v) { me().score += v; }
void Rules::goal(int i) { if (goals >> i & 1 || s.how == How::Practice) return; goals |= (uint8_t)(1 << i); cue(Do::Goal, i); }
// The teeth stand up again, unless a ball is in the way.
void Rules::raise() { Player& p = me(); p.drops = 0; for (size_t i = 0; i < table_->parts.size(); ++i) if (table_->parts[i].kind == Kind::Drop) sim_->s.off[i] = 0; const int m = part("maw"); if (m >= 0) { sim_->s.off[m] = 1; s.mawOpen = false; s.shut = 0; } }

// ------------------------------------------------------------------------------------------------ what was touched
void Rules::feed(const Ev& e) {
    if (e.kind == Kind::Drain) { if (s.phase == Phase::Live || s.phase == Phase::Ready) drained(); return; } if (s.phase != Phase::Live && s.phase != Phase::Ready) return; if (e.kind != Kind::Wall && e.kind != Kind::Flip && e.kind != Kind::Roll && e.kind != Kind::Land && !(e.kind == Kind::Spinner)) s.quiet = 0;
    if (e.kind == Kind::Hole) { if (s.tilt) { s.hold[e.ball] = 0.4f; return; } if (shotOf_[(size_t)e.part] >= 0) made(shotOf_[(size_t)e.part], e.at); onPart(table_->parts[(size_t)e.part].tag, e.at); swallow(e.ball, e.part); return; }
    if (s.tilt || e.part < 0) return; const Part& q = table_->parts[(size_t)e.part]; Player& p = me(); const int shot = shotOf_[(size_t)e.part];
    switch (e.kind) {
        case Kind::Bumper: score(1010 * p.mult); onPart(q.tag, e.at); break;
        case Kind::Sling: score(530); break;
        case Kind::Spinner: ++p.spins; score((int64_t)(1100 * s.spinBonus)); onPart(q.tag, e.at); break;
        case Kind::Target: case Kind::Body: case Kind::Drop: score(5000); cue(Do::Target, e.part, 0, e.at); if (shot >= 0) made(shot, e.at); for (int k = 0; k < th_->nBank; ++k) if (q.tag == th_->bank[k]) bankHit(k, e.at); onPart(q.tag, e.at); break;
        case Kind::Lane: {
            if (q.tag == "shooter lane") break; score(2500);
            if (q.tag.rfind("lane ", 0) == 0) { const int k = q.tag.back() - '1'; if (s.skill && s.phase == Phase::Live && !any()) { s.skill = false; if (k == s.lit) { const int64_t v = 500000 * (int64_t)(1 + p.ball); score(v); p.bonus += 5; cue(Do::Skill, k, v, e.at); say("SKILL SHOT", big(v), Do::Skill, 1.8f, 3); } } if (!(p.lanes >> k & 1)) { p.lanes |= (uint8_t)(1 << k); cue(Do::Lane, k, 0, e.at); if (p.lanes == 7) { p.lanes = 0; if (p.mult < 6) ++p.mult; else score(500000); cue(Do::Lanes, p.mult, 0, e.at); say("BONUS " + std::to_string(p.mult) + "X", std::string(th_->lanes) + " complete", Do::Lanes, 1.6f); } } break; }
            const int side = q.tag == "left out" ? 0 : q.tag == "left in" ? 1 : q.tag == "right in" ? 2 : q.tag == "right out" ? 3 : -1; if (side >= 0) { if (!(p.sides >> side & 1)) { p.sides |= (uint8_t)(1 << side); cue(Do::Lane, 3 + side, 0, e.at); if (p.sides == 15) { p.sides = 0; if (!p.kick) { p.kick = true; cue(Do::KickLit, 0, 0, e.at); say("KICKBACK LIT", "left outlane", Do::KickLit, 1.6f); } else { s.spinBonus += 4; score(250000); say("SPINNER UP", std::to_string((int)s.spinBonus) + " times", Do::Lanes, 1.4f); } } } if (side == 0 && p.kick && e.v < 0) { sim_->s.ball[e.ball].v = {rng_.range(-1, 2), 124}; p.kick = false; s.save = std::max(s.save, 2.5f); cue(Do::Kick, 0, 0, e.at); say("KICKBACK", "", Do::Kick, 1.1f, 2); } break; }
            if (shot >= 0 && e.v > 0) { made(shot, e.at); onPart(q.tag, e.at); } break; }
        case Kind::Made: if (shot >= 0) made(shot, e.at); onPart(q.tag, e.at); break;
        default: break;
    }
}

void Rules::bankHit(int i, V2 at) { Player& p = me(); if (p.bank >> i & 1) return; p.bank |= (uint8_t)(1 << i); score(20000); if (p.bank != (1 << th_->nBank) - 1) return; p.bank = 0; score(250000); cue(Do::Bank, 0, 250000, at); if (!p.lockLit && !any()) { p.lockLit = true; cue(Do::LockLit, 0, 0, at); say("LOCK IS LIT", std::string("shoot the ") + th_->lock, Do::LockLit, 1.8f, 2); } else { p.mystery = true; } }

// One of the seven shots has been made.
void Rules::made(int k, V2 at) {
    Player& p = me(); ++p.bonus; score(25000); cue(Do::Shot, k, 25000, at); const uint16_t bit = (uint16_t)(1 << k); if (s.phase == Phase::Live) s.skill = false;
    if (th_->flow & bit) {
        // Shots that flow into each other make a chain; the same one twice breaks it.
        s.combo = s.comboLeft > 0 && s.lastShot != k ? (int8_t)std::min(99, s.combo + 1) : 1; s.comboLeft = 5.5f; s.lastShot = (int8_t)k; if (s.combo >= 2) { const int64_t v = 100000LL * std::min<int>(s.combo, 10); score(v); ++p.combos; p.bestCombo = std::max<int16_t>(p.bestCombo, s.combo); cue(Do::Combo, s.combo, v, at); say(std::to_string(s.combo) + " IN A CHAIN", big(v), Do::Combo, 1.4f); if (s.combo >= (s.which == T_TOTALITY ? 5 : 4) && s.which != T_WATCH) goal(3); }
        const bool ramp = s.which != T_WATCH && (k == 1 || k == 5); if (ramp && !p.modeLit && s.mode < 0) { if (++p.ramps >= rampsFor(p.next)) { p.ramps = 0; p.modeLit = true; cue(Do::ModeLit, p.next, 0, at); say(s.which == T_TOTALITY ? "PLANET IS LIT" : "DIVE IS LIT", std::string("shoot the ") + th_->start, Do::ModeLit, 1.8f, 2); } else cue(Do::Lane, 1, 0, at); }
    }
    if (s.which == T_LEVIATHAN && k == 6) s.spinBonus = std::min(20.f, s.spinBonus + 0.5f);
    if (s.which == T_TOTALITY && k == 4) { ++p.loops; p.mystery = true; score(100000 * p.loops); cue(Do::FeatHit, p.loops, 100000 * p.loops, at); if (p.loops == 3) goal(1); say("CORONA " + std::to_string(p.loops), big(100000 * p.loops), Do::FeatHit, 1.4f); checkWizard(); }
    if (s.which == T_WATCH && k == 1 && ++p.springs <= 3) hour(1, at); if (s.which == T_WATCH && k == 4) { if (++p.repeats == 8) goal(3); if (p.repeats % 4 == 0) hour(1, at); }
    if (s.mode >= 0) { const Mode& m = th_->modes[s.mode]; if ((m.hunt == Hunt::Rove || m.hunt == Hunt::All || m.hunt == Hunt::Order || m.hunt == Hunt::Hurry) && (s.shots & bit)) { const bool last = s.modeN + 1 >= m.need; if (m.hunt == Hunt::Hurry) { const int64_t v = std::max<int64_t>(m.each / 5, (int64_t)(m.each * sat(s.rove / m.secs)) / 10000 * 10000); score(v); cue(Do::ModeStep, s.modeN + 1, v, at); if (!last) say(big(v), std::to_string(m.need - s.modeN - 1) + " to go", Do::ModeStep, 1.4f, 2); s.rove = m.secs; s.modeLeft = 999; ++s.modeN; if (last) winMode(at); } else { if (m.hunt == Hunt::All) s.shots &= (uint16_t)~bit; stepMode(at); if (s.mode >= 0 && (m.hunt == Hunt::Rove || m.hunt == Hunt::Order)) { std::vector<int> o; for (int i = 0; i < 7; ++i) if (m.shots >> i & 1 && i != k) o.push_back(i); s.shots = (uint16_t)(1 << o[(size_t)(m.hunt == Hunt::Order ? 0 : rng_.below((int)o.size()))]); s.rove = 0; } } } }
    if (any()) {
        if (s.multi == 2 && s.stage == 0 && (s.wiz & bit)) { s.wiz &= (uint16_t)~bit; const int64_t v = 1500000; score(v); cue(Do::WizardStep, 7 - __builtin_popcount(s.wiz), v, at); say(big(v), s.wiz ? std::to_string(__builtin_popcount(s.wiz)) + (s.wiz & (s.wiz - 1) ? " shots left" : " shot left") : std::string("now the ") + th_->super, Do::WizardStep, 1.6f, 4); if (!s.wiz) { s.stage = 1; s.superLit = true; if (s.which == T_LEVIATHAN) { for (size_t i = 0; i < table_->parts.size(); ++i) if (table_->parts[i].kind == Kind::Drop) sim_->s.off[i] = 1; sim_->s.off[part("maw")] = 0; s.mawOpen = true; } cue(Do::SuperLit, 1, 0, at); } }
        else if (s.superLit && k == th_->superShot) { const bool wiz = s.multi == 2; if (s.which == T_LEVIATHAN && !s.mawOpen) return; if (wiz) { const int64_t v = 25000000; score(v); ++p.wizards; s.multi = 1; s.jack = th_->jacks; s.jackN = 0; p.played = p.won = 0; p.feats = 0; p.hours = p.springs = p.moonHours = 0; p.multiHad = false; p.wizardLit = false; p.loops = 0; cue(Do::WizardWon, 0, v, at); say(th_->wizard, big(v), Do::WizardWon, 5, 6); goal(4); } else { const int64_t v = 3000000 * (int64_t)(1 + p.supers); ++p.supers; score(v); s.jack = th_->jacks; s.jackN = 0; if (s.which == T_TOTALITY) goal(2); cue(Do::Super, p.supers, v, at); say("SUPER JACKPOT", big(v), Do::Super, 2.6f, 5); } s.superLit = false; if (s.which == T_LEVIATHAN) s.shut = 1.5f; }
        else if (s.multi == 1 && (s.jack & bit)) { s.jack &= (uint16_t)~bit; jackpot(at); }
    }
}
void Rules::jackpot(V2 at) { ++s.jackN; const int64_t v = 750000 + 250000LL * (s.jackN - 1) + 250000LL * me().supers; score(v); cue(Do::Jackpot, s.jackN, v, at); say("JACKPOT", big(v), Do::Jackpot, 1.6f, 4); if (!s.jack) { s.superLit = true; if (s.which == T_LEVIATHAN) { for (size_t i = 0; i < table_->parts.size(); ++i) if (table_->parts[i].kind == Kind::Drop) sim_->s.off[i] = 1; sim_->s.off[part("maw")] = 0; s.mawOpen = true; } cue(Do::SuperLit, 0, 0, at); say("SUPER IS LIT", std::string("shoot the ") + th_->super, Do::SuperLit, 1.8f, 4); } }

// Something with a name of its own: what some modes count, and what each table keeps for itself.
void Rules::onPart(const std::string& tag, V2 at) {
    Player& p = me(); if (s.which == T_LEVIATHAN) {
        if (tag.rfind("tooth", 0) == 0) { p.drops |= (uint8_t)(1 << (tag.back() - '1')); if (p.drops == 7) { score(100000); cue(Do::Drops, 0, 100000, at); s.shut = s.mode == 3 ? 2 : s.hard == 2 ? 20 : 45; if (p.hits >= p.feats && !any()) { sim_->s.off[part("maw")] = 0; s.mawOpen = true; } say(s.mawOpen ? "THE MAW IS OPEN" : "THE BEAST IS BARE", s.mawOpen ? "shoot it" : "strike it", Do::Drops, 1.8f, 2); } }
        if (tag == "beast") featHit(at, false); if (tag == "maw" && !any()) featHit(at, true); if (tag == "flare") { p.mystery = true; for (int k = 0; k < 5; ++k) if (!(p.bank >> k & 1)) { bankHit(k, at); break; } }
    }
    if (s.which == T_WATCH) {
        static const char* time[4] = {"T", "I2", "M", "E"}; for (int k = 0; k < 4; ++k) if (tag == time[k] && !p.modeLit && s.mode < 0) { p.drops |= (uint8_t)(1 << k); if (p.drops == 15) { p.drops = 0; p.modeLit = true; score(100000); cue(Do::ModeLit, p.next, 0, at); say("CROWN IS LIT", th_->modes[p.next % 6].name, Do::ModeLit, 1.8f, 2); } }
        if (tag == "wind") p.mystery = true; if (tag == "moon") { ++p.moons; score(500000); if (p.moons == 2) goal(2); cue(Do::FeatHit, p.moons, 500000, at); say("MOON", big(500000), Do::FeatHit, 1.6f); if (++p.moonHours <= 1) hour(1, at); } if (tag == "day" || tag == "month" || tag == "year") score(10000);
    }
    if (s.mode < 0) return; const Mode& m = th_->modes[s.mode]; if (!m.part) return;
    if (m.hunt == Hunt::Count && tag.rfind(m.part, 0) == 0) stepMode(at);
    if (m.hunt == Hunt::Each) { int k = 0; std::string all = m.part, one; for (size_t i = 0; i <= all.size(); ++i) if (i == all.size() || all[i] == '|') { if (one == tag && !(s.wiz >> (8 + k) & 1)) { s.wiz |= (uint16_t)(1 << (8 + k)); stepMode(at); return; } ++k; one.clear(); } else one += all[i]; }
}
void Rules::featHit(V2 at, bool maw) {
    static const char* beast[] = {"SCYLLA", "CHARYBDIS", "THE KRAKEN"}; Player& p = me(); const std::string name = beast[p.feats % 3];
    if (!maw) { ++p.hits; const int left = p.feats - p.hits; const int64_t v = 150000 * (int64_t)p.hits; score(v); cue(Do::FeatHit, p.hits, v, at); if (left <= 0) { sim_->s.off[part("maw")] = 0; s.mawOpen = true; say(name + " REELS", "shoot the maw", Do::FeatHit, 1.8f, 3); } else say(name + " IS STRUCK", std::to_string(left) + " more", Do::FeatHit, 1.6f, 3); return; }
    ++p.feats; p.hits = 0; const int64_t v = 2000000 * (int64_t)p.feats; score(v); p.bonus += 10; cue(Do::Feat, p.feats, v, at); say(name + " IS BEATEN", big(v), Do::Feat, 3.2f, 5); goal(0); s.shut = 2.5f; if (p.feats == 2) lightExtra(at); checkWizard();
}
void Rules::hour(int n, V2 at) { Player& p = me(); if (p.wizardLit || s.multi == 2) return; p.hours = (int8_t)std::min(12, p.hours + n); cue(Do::FeatHit, p.hours, 0, at); if (p.hours >= 12) checkWizard(); }
void Rules::lightExtra(V2 at) { Player& p = me(); if (p.extraGiven || s.how != How::Classic) return; p.extraGiven = p.extraLit = true; cue(Do::ExtraLit, 0, 0, at); say("EXTRA BALL LIT", std::string("shoot the ") + th_->start, Do::ExtraLit, 2, 3); }

int Rules::wizardParts(std::array<std::pair<std::string, bool>, 4>& o) const {
    const Player& p = me(); const int n = __builtin_popcount(p.played); auto of = [](int a, int b) { return std::to_string(std::min(a, b)) + " of " + std::to_string(b); };
    if (s.which == T_LEVIATHAN) { o[0] = {"Beasts  " + of(p.feats, 3), p.feats >= 3}; o[1] = {"Dives  " + of(n, 3), n >= 3}; o[2] = {"Frenzy", p.multiHad}; return 3; }
    if (s.which == T_TOTALITY) { o[0] = {"Planets  " + of(n, 4), n >= 4}; o[1] = {"Corona loops  " + of(p.loops, 3), p.loops >= 3}; o[2] = {"Eclipse", p.multiHad}; return 3; }
    o[0] = {"The clock  " + of(p.hours, 12), p.hours >= 12}; return 1;
}
void Rules::checkWizard() { Player& p = me(); if (p.wizardLit || s.multi == 2) return; std::array<std::pair<std::string, bool>, 4> o; const int n = wizardParts(o); for (int i = 0; i < n; ++i) if (!o[(size_t)i].second) return; p.wizardLit = true; cue(Do::WizardLit); say(th_->wizard, std::string("shoot the ") + th_->start, Do::WizardLit, 3, 5); }

// ------------------------------------------------------------------------------------------------ modes
void Rules::startMode(V2 at) {
    Player& p = me(); int k = p.next % 6; for (int i = 0; i < 6 && (p.played >> k & 1) && p.played != 63; ++i) k = (k + 1) % 6; const Mode& m = th_->modes[k]; p.modeLit = false; p.played |= (uint8_t)(1 << k); p.next = (int8_t)((k + 1) % 6); s.mode = (int8_t)k; s.modeN = 0; s.wiz &= 0x7F; s.modeLeft = m.hunt == Hunt::Hurry ? 999 : m.secs * (s.hard == 0 ? 1.5f : s.hard == 1 ? 1 : 0.8f); s.rove = m.hunt == Hunt::Hurry ? m.secs * (s.hard == 0 ? 1.3f : 1) : 0;
    s.shots = m.shots; if (m.hunt == Hunt::Rove) { std::vector<int> o; for (int i = 0; i < 7; ++i) if (m.shots >> i & 1) o.push_back(i); s.shots = (uint16_t)(1 << o[(size_t)rng_.below((int)o.size())]); } else if (m.hunt == Hunt::Order) s.shots = (uint16_t)(m.shots & -m.shots);
    const int d = part("tourbillon"); if (d >= 0 && k == 4) sim_->s.turn[d].w = 7; p.bonus += 3; cue(Do::ModeOn, k, 0, at); say(m.name, m.line, Do::ModeOn, 2.8f, 4); if (s.which == T_WATCH) hour(2, at); checkWizard();
}
void Rules::stepMode(V2 at) { const Mode& m = th_->modes[s.mode]; ++s.modeN; score(m.each); if (s.modeN >= m.need) { winMode(at); return; } if (m.need <= 10) { cue(Do::ModeStep, s.modeN, m.each, at); say(big(m.each), std::to_string(m.need - s.modeN) + " to go", Do::ModeStep, 1.2f, 2); } else if (s.modeN % 10 == 0) cue(Do::ModeStep, s.modeN, m.each, at); }
void Rules::winMode(V2 at) { Player& p = me(); const Mode& m = th_->modes[s.mode]; const int64_t v = m.win + 1000000LL * __builtin_popcount(p.won); p.won |= (uint8_t)(1 << s.mode); score(v); p.bonus += 10; cue(Do::ModeWon, s.mode, v, at); say(std::string(m.name) + " DONE", big(v), Do::ModeWon, 2.8f, 5); endMode(true); const int n = __builtin_popcount(p.won); if (s.which != T_LEVIATHAN && n >= 1) goal(0); if (s.which == T_LEVIATHAN && n >= 3) goal(2); if (n == 2) lightExtra(at); if (s.which == T_WATCH) hour(1, at); }
void Rules::endMode(bool won) { if (!won) { cue(Do::ModeLost, s.mode); say("TIME IS UP", th_->modes[s.mode].name, Do::ModeLost, 1.6f, 2); } s.mode = -1; s.shots = 0; s.wiz &= 0x7F; const int d = part("tourbillon"); if (d >= 0) sim_->s.turn[d].w = 2.6f; }

void Rules::startMulti(V2 at) { Player& p = me(); p.locks = 0; p.lockLit = false; ++p.multis; p.multiHad = true; s.multi = 1; s.multiAt = s.time; s.jack = th_->jacks; s.jackN = 0; s.superLit = false; s.serve = 2; s.serveIn = 2.4f; s.save = std::max(s.save, s.hard == 0 ? 26.f : s.hard == 1 ? 18.f : 12.f); p.bonus += 10; cue(Do::Multi, p.multis, 0, at); say(th_->multi, "multiball", Do::Multi, 3.4f, 5); if (s.which == T_LEVIATHAN || s.which == T_WATCH) goal(1); if (s.which == T_WATCH) hour(2, at); checkWizard(); }
void Rules::startWizard(V2 at) { Player& p = me(); if (s.mode >= 0) endMode(true); p.wizardLit = false; p.modeLit = false; s.multi = 2; s.multiAt = s.time; s.stage = 0; s.wiz = 0x7F; s.jack = 0; s.superLit = false; s.serve = 3; s.serveIn = 3.6f; s.save = std::max(s.save, s.hard == 0 ? 60.f : s.hard == 1 ? 40.f : 25.f); if (s.which == T_LEVIATHAN) raise(); cue(Do::Wizard, 0, 0, at); say(th_->wizard, th_->wizardLine, Do::Wizard, 4.6f, 6); }

// A hole has the ball. What is waiting there is given in order; the ball comes out again when the show is over.
void Rules::swallow(int ball, int q) {
    const std::string& tag = table_->parts[(size_t)q].tag; const V2 at = table_->parts[(size_t)q].at; Player& p = me(); float wait = 0.7f; const bool start = tag == th_->start, lock = tag == th_->lock; cue(Do::Swallow, q, 0, at);
    if (start && p.wizardLit && s.multi != 2) { startWizard(at); wait = 4.6f; }
    else if (start && p.extraLit) { p.extraLit = false; ++p.extra; cue(Do::Extra, 0, 0, at); say("EXTRA BALL", "", Do::Extra, 2.4f, 5); wait = 1.8f; }
    else if (start && p.modeLit && s.mode < 0 && s.multi != 2) { startMode(at); wait = 2.6f; }
    else if (lock && p.lockLit && !any()) { ++p.locks; score(100000); if (p.locks >= 3) { startMulti(at); wait = 3.2f; } else { if (p.multis > 0) p.lockLit = false; cue(Do::Lock, p.locks, 100000, at); say("BALL " + std::to_string(p.locks) + " LOCKED", std::to_string(3 - p.locks) + " more for " + th_->multi, Do::Lock, 2, 3); wait = 1.6f; } }
    else if (start && p.mystery) { p.mystery = false; static const char* what[] = {"500 THOUSAND", "BONUS UP", "SPINNER TIMES 10", "BALL SAVE", "LOCK IS LIT", "KICKBACK LIT", "1 MILLION", "BIG BONUS"}; int k = rng_.below(8); if (k == 4 && (p.lockLit || any())) k = 0; if (k == 5 && p.kick) k = 6; if (k == 1 && p.mult >= 6) k = 7; switch (k) { case 0: score(500000); break; case 1: ++p.mult; break; case 2: s.spinBonus = std::max(s.spinBonus, 10.f); break; case 3: s.save = std::max(s.save, 15.f); s.saveUsed = false; break; case 4: p.lockLit = true; break; case 5: p.kick = true; break; case 6: score(1000000); break; default: p.bonus += 30; break; } cue(Do::Mystery, k, 0, at); say(what[k], "mystery", Do::Mystery, 2, 3); wait = 1.8f; }
    else if (tag == "maw") wait = 1.4f; else if (tag == "moon") wait = 1.2f; s.hold[ball] = wait;
}

// ------------------------------------------------------------------------------------------------ losing balls
void Rules::drained() {
    const bool cycle = s.how == How::Practice || (s.how == How::FiveMinutes && s.clock > 0); if (s.tilt) { if (sim_->count() > 0) return; if (!cycle) { ballOver(); return; } s.tilt = false; sim_->s.dead = false; s.warnings = 0; s.swing = 0; cue(Do::Drain); ++s.serve; s.serveIn = 0.9f; return; }        // against the clock, a tilt costs time and no more
    const int left = sim_->count() + s.serve;
    if (s.how == How::Practice ? left == 0 || (any() && s.time - s.multiAt < 20) : s.save > -1.2f && s.how != How::FiveMinutes && (any() || !s.saveUsed)) { if (!any() && s.how != How::Practice) { s.saveUsed = true; s.save = -9; } ++s.serve; s.serveIn = std::max(s.serveIn, 0.35f); if (any() && s.how == How::Practice && left == 0) { s.multi = 0; s.jack = 0; s.wiz &= 0xFF00; s.superLit = false; cue(Do::MultiEnd); } if (!any()) { cue(Do::Save); say(s.how == How::Practice ? "AGAIN" : "BALL SAVED", "", Do::Save, 1.6f, 3); } return; }
    if (left > 0) { if (any() && left == 1) { const bool wiz = s.multi == 2; s.multi = 0; s.jack = 0; s.wiz &= 0xFF00; s.superLit = false; s.stage = 0; if (s.which == T_LEVIATHAN) s.shut = 0.6f; cue(Do::MultiEnd, wiz); } return; }
    if (cycle) { cue(Do::Drain); if (any()) { s.multi = 0; s.jack = 0; s.superLit = false; cue(Do::MultiEnd); } ++s.serve; s.serveIn = 0.5f; return; } ballOver();
}
void Rules::ballOver() {
    Player& p = me(); if (s.mode >= 0) endMode(true); if (any()) { cue(Do::MultiEnd); } s.multi = 0; s.jack = s.wiz = 0; s.superLit = false; s.serve = 0; cue(Do::Drain); s.phase = Phase::Bonus; s.bonusT = 0; s.bonusShown = s.tilt ? 0 : p.bonus * 10000LL * p.mult; msgs.clear(); if (s.bonusShown) { say("BONUS " + num(p.bonus * 10000LL), p.mult > 1 ? "times " + std::to_string(p.mult) : "", Do::Bonus, 2.4f, 6); cue(Do::Bonus, p.mult, s.bonusShown); }
}
void Rules::nudged(float k) {
    if (s.phase != Phase::Live || s.tilt) return; s.swing += k; const float most = s.hard == 0 ? 2.6f : s.hard == 1 ? 2.0f : 1.5f; if (s.swing < most) return; s.swing = most * 0.45f; ++s.warnings; if (s.warnings > (s.hard == 0 ? 3 : 2) - (s.hard == 2 ? 1 : 0) && s.how != How::Practice) { s.tilt = true; sim_->s.dead = true; for (Flip& f : sim_->s.flip) f.on = false; s.serve = 0; if (s.mode >= 0) endMode(true); s.multi = 0; s.jack = s.wiz = 0; s.superLit = false; msgs.clear(); cue(Do::Tilt); say("TILT", "", Do::Tilt, 3, 9); } else { cue(Do::Warn, s.warnings); say("CAREFUL", s.warnings > 1 ? "last warning" : "the table noticed", Do::Warn, 1.4f, 7); }
}

// ------------------------------------------------------------------------------------------------ time
void Rules::tick(float dt) {
    if (!sim_) return; s.time += dt; if (!msgs.empty()) { msgs[0].t += dt; if (msgs[0].t > (msgs.size() > 1 ? std::min(msgs[0].secs, std::max(0.9f, msgs[0].secs * 0.7f)) : msgs[0].secs)) msgs.pop_front(); } if (s.phase == Phase::Idle || s.phase == Phase::Over) return; Player& p = me();
    if (s.phase == Phase::Bonus) {
        s.bonusT += dt; if (s.bonusShown && s.bonusT > 1.2f) { score(s.bonusShown); s.bonusShown = 0; cue(Do::BonusEnd); } if (s.bonusT < (s.tilt ? 1.2f : 2.6f)) return; p.sides = p.sides; const bool last = p.ball >= s.balls || s.how == How::FiveMinutes;
        if (p.extra > 0) { --p.extra; --p.ball; say("SHOOT AGAIN", "", Do::Extra, 2, 4); serveBall(true); return; } if (last && s.who + 1 >= s.players) { bool more = false; for (int i = 0; i < s.players; ++i) more |= s.p[i].ball < s.balls; if (!more || s.how == How::FiveMinutes) { endGame(); return; } } s.who = (int8_t)((s.who + 1) % s.players); serveBall(true); return;
    }
    s.swing = std::max(0.f, s.swing - dt * 0.55f); const bool ready = s.phase == Phase::Ready;
    for (int i = 0; i < kBalls; ++i) { const Ball& b = sim_->s.ball[i]; if (b.where != At::Held) continue; s.hold[i] -= dt; if (s.hold[i] <= 0 && b.rest > 0.25f) { const Part& q = table_->parts[(size_t)b.on]; sim_->eject(i, {q.kick.x + rng_.range(-1.6f, 1.6f), q.kick.y * rng_.range(0.95f, 1.05f)}); cue(Do::Spit, b.on, 0, q.at); } }
    if (s.serve > 0 && !ready) { s.serveIn -= dt; int i; if (s.launchIn > 0) { s.launchIn -= dt; if (s.launchIn <= 0) { if (sim_->inShooter(&i)) { sim_->launch(rng_.range(100, 142)); cue(Do::Launch, 1, 0, table_->shooter); --s.serve; s.serveIn = 0.75f; } else s.launchIn = 0.3f; } } else if (s.serveIn <= 0) { if (sim_->inShooter() || sim_->add(table_->shooter)) s.launchIn = 0.35f; else s.serveIn = 0.5f; } }
    if (ready) return; bool busy = false; for (const Ball& b : sim_->s.ball) busy |= b.where == At::Field || b.where == At::Strip || b.where == At::Rail; if (!busy) { s.quiet = 0; return; } int inLane; const bool waiting = sim_->inShooter(&inLane) && sim_->free() == 1;
    // A ball that rolls back down the shooter lane can be launched again.
    if (waiting && s.serve == 0) { s.phase = Phase::Ready; return; }
    s.live += dt; s.quiet += dt; if (s.save > -5) s.save -= dt; if (s.comboLeft > 0) { s.comboLeft -= dt; if (s.comboLeft <= 0) { s.combo = 0; s.lastShot = -1; } } if (s.skill && s.live > 12) s.skill = false;
    if (s.how == How::FiveMinutes) { const float was = s.clock; s.clock -= dt; for (float at : {60.f, 30.f, 10.f}) if (was > at && s.clock <= at) say(std::to_string((int)at) + " SECONDS", "", Do::Warn, 1.4f, 3); if (s.clock <= 0) { s.clock = 0; for (Ball& b : sim_->s.ball) b.where = At::Gone; ballOver(); return; } }
    if (s.mode >= 0) { const Mode& m = th_->modes[s.mode]; if (m.hunt == Hunt::Hurry) { s.rove -= dt; if (s.rove <= 0) endMode(false); } else { s.modeLeft -= dt; if (m.hunt == Hunt::Rove) { s.rove += dt; if (s.rove > (s.which == T_TOTALITY ? 6.f : 10.f)) { std::vector<int> o; for (int i = 0; i < 7; ++i) if (m.shots >> i & 1 && !(s.shots >> i & 1)) o.push_back(i); s.shots = (uint16_t)(1 << o[(size_t)rng_.below((int)o.size())]); s.rove = 0; } } if (s.modeLeft <= 0) endMode(false); } }
    if (s.shut > 0) { s.shut -= dt; if (s.shut <= 0) { bool near = false; const int m = part("maw"); if (m >= 0) for (const Ball& b : sim_->s.ball) near |= b.where != At::Gone && len(b.p - table_->parts[(size_t)m].at) < 3.2f; if (near) s.shut = 0.3f; else if (!s.superLit) raise(); } }
    // In a multiball the singularity breathes: it draws the balls in, and lets them go again.
    if (const int g = part("pull"); g >= 0) { s.tug += dt; float want = 0; if (any()) { const float t = std::fmod(s.tug, 11.f); want = t > 8 && t < 9.1f ? 0.85f : t >= 9.1f && t < 9.35f ? -0.8f : 0; } sim_->s.pull[g] = approach(sim_->s.pull[g], want, 14, dt); }
    // Nothing has been touched for a long time: shake the table a little, and in the end bring another ball.
    if (s.quiet > 9 && !sim_->s.flip[0].on && !sim_->s.flip[1].on) { if (std::fmod(s.quiet, 1.5f) < dt) sim_->nudge({rng_.range(-9, 9), 9}); if (s.quiet > 18) { for (Ball& b : sim_->s.ball) if (b.where != At::Gone && b.where != At::Held) { b.where = At::Gone; ++s.serve; } s.serveIn = 0.4f; s.quiet = 0; } }
}

// ------------------------------------------------------------------------------------------------ what the lamps show
Glow Rules::lamp(int i) const {
    const Use& u = use_[(size_t)i]; const Player& p = me(); const float t = (float)std::fmod(s.time, 1000.0); const Lamp& l = table_->lamps[(size_t)i]; auto blink = [&](float hz, float ph = 0) { return 0.12f + 0.88f * smooth(0.5f + 1.1f * std::sin((t * hz + ph) * kTau)); }; auto on = [&](bool b, uint32_t c) { return Glow{b ? 1.f : 0.f, c}; }; if (!playing() || s.tilt) return {0, l.col};
    switch (u.kind) {
        case 1: {        // an arrow shows every reason to shoot there, one after another
            uint32_t c[6]; int n = 0; const uint16_t bit = (uint16_t)(1 << u.n); const char* first = th_->shots[u.n].parts[0]; const bool start = !std::strcmp(first, th_->start), lock = !std::strcmp(first, th_->lock); if (s.superLit && u.n == th_->superShot) c[n++] = 0xFFFFFF; if (s.multi == 2 && s.wiz & bit) c[n++] = 0xFF3A6E; if (s.multi == 1 && s.jack & bit) c[n++] = 0xFF4A2A; if (s.mode >= 0 && s.shots & bit) c[n++] = th_->modes[s.mode].col; if (start && p.wizardLit) c[n++] = 0xFFFFFF; if (start && p.extraLit) c[n++] = 0xFF9A2E; if (start && p.modeLit && s.mode < 0) c[n++] = th_->modes[p.next % 6].col; if (lock && p.lockLit && !any()) c[n++] = 0x4CFF7A; if (start && p.mystery && n < 6) c[n++] = 0xC07CFF;
            if (n) return {blink(n > 1 ? 1.6f : 2.2f), c[(int)(t * 1.1f) % n]}; if (s.comboLeft > 0 && th_->flow & bit && s.lastShot != u.n) return {0.35f + 0.5f * blink(3), 0x8CEBFF}; if (s.which != T_WATCH && (u.n == 1 || u.n == 5) && !p.modeLit && s.mode < 0 && !any()) return {0.55f, l.col}; if (s.which == T_LEVIATHAN && u.n == 3) return {s.mawOpen ? blink(2.6f) : 0.5f, s.mawOpen ? 0xFF3A2Au : l.col}; if (s.which == T_WATCH && u.n == 3 && !p.modeLit && s.mode < 0) return {0.5f, l.col}; return {0.05f, l.col}; }
        case 2: { const bool got = p.lanes >> u.n & 1; if (s.skill && (s.phase == Phase::Ready || s.live < 6) && !any()) return {u.n == s.lit ? blink(2.6f) : got ? 0.6f : 0.05f, l.col}; return on(got, l.col); }
        case 3: return on(p.sides >> u.n & 1, l.col);
        case 4: { const bool got = p.bank >> u.n & 1; return got ? Glow{1, l.col} : Glow{p.lockLit || any() ? 0.06f : 0.18f + 0.3f * blink(0.8f, u.n * 0.13f), l.col}; }
        case 5: { const bool now = s.mode == u.n, won = p.won >> u.n & 1, had = p.played >> u.n & 1; const uint32_t c = th_->modes[u.n].col; if (now) return {blink(2.4f), c}; if (won) return {1, c}; if (had) return {0.28f, c}; if (p.modeLit && u.n == p.next % 6) return {blink(1.2f), c}; return {0.04f, c}; }
        case 6: return on(p.mult >= u.n, l.col);
        case 7: { const bool sv = s.phase == Phase::Live && s.save > 0 && s.how != How::Practice; return {sv ? (s.save < 4 ? blink(3.2f) : blink(1.4f)) : p.extra > 0 ? 1.f : s.how == How::Practice ? 0.6f : 0.f, l.col}; }
        case 8: return on(p.kick, l.col);
        case 9: return p.locks >= u.n ? Glow{1, l.col} : Glow{p.lockLit && p.locks + 1 == u.n ? blink(1.5f) : 0.04f, l.col};
        case 10: { if (s.which == T_LEVIATHAN) return p.feats >= u.n ? Glow{1, l.col} : Glow{p.feats + 1 == u.n && p.hits ? blink(1.5f) : 0.05f, l.col}; if (s.which == T_TOTALITY) return on(p.loops >= u.n, l.col); return on(p.moons >= u.n, l.col); }
        case 11: return {p.wizardLit || s.multi == 2 ? blink(1.8f) : 0.05f, l.col};
        case 12: return u.n == p.hours + 1 && !p.wizardLit ? Glow{0.10f + 0.25f * blink(0.9f), l.col} : on(p.hours >= u.n, l.col);
        case 13: { const Part& q = table_->parts[(size_t)u.part]; const bool counts = s.mode >= 0 && th_->modes[s.mode].part && std::string(th_->modes[s.mode].part).find(q.tag) != std::string::npos; if (counts) return {blink(2.4f), th_->modes[s.mode].col}; if (q.kind == Kind::Drop) return {sim_->s.off[u.part] ? 0.06f : 0.7f, l.col}; if (s.which == T_WATCH && !p.modeLit && s.mode < 0 && (q.tag == "T" || q.tag == "I2" || q.tag == "M" || q.tag == "E")) { const int k = q.tag == "T" ? 0 : q.tag == "I2" ? 1 : q.tag == "M" ? 2 : 3; return p.drops >> k & 1 ? Glow{1, l.col} : Glow{0.16f + 0.3f * blink(0.8f, k * 0.15f), l.col}; } return {0.30f, l.col}; }
        default: return {0.25f, l.col};
    }
}
float Rules::modeShare() const { if (s.mode < 0) return -1; const Mode& m = th_->modes[s.mode]; return m.hunt == Hunt::Hurry ? sat(s.rove / m.secs) : sat(s.modeLeft / (m.secs * (s.hard == 0 ? 1.5f : s.hard == 1 ? 1 : 0.8f))); }
std::string Rules::modeLine() const { if (s.mode < 0) return ""; const Mode& m = th_->modes[s.mode]; if (m.hunt == Hunt::Hurry) return big(std::max<int64_t>(m.each / 5, (int64_t)(m.each * sat(s.rove / m.secs)) / 10000 * 10000)); return std::to_string(s.modeN) + " of " + std::to_string(m.need); }
// One line for a player who does not know the table: the most useful thing to do now.
std::string Rules::next() const {
    if (!playing()) return ""; const Player& p = me(); const std::string start = th_->start, lock = th_->lock; if (s.tilt) return "Tilt. This ball is over."; if (s.phase == Phase::Bonus) return ""; if (s.phase == Phase::Ready) return "Launch it into the lane that blinks";
    if (s.superLit) return "Super jackpot: shoot the " + std::string(th_->super); if (s.multi == 2) return std::string(th_->wizardLine); if (s.mode >= 0) return std::string(th_->modes[s.mode].name) + ": " + th_->modes[s.mode].line; if (s.multi == 1) return "Jackpots are lit on every red arrow";
    if (p.wizardLit) return "Shoot the " + start + ". Everything has led here."; if (p.extraLit) return "Extra ball: shoot the " + start; if (p.modeLit) return "Shoot the " + start + " for " + th_->modes[p.next % 6].name; if (p.lockLit) return "Shoot the " + lock + " to lock ball " + std::to_string(p.locks + 1); if (s.mawOpen) return "Shoot the open maw";
    if (s.which == T_LEVIATHAN) { if (p.drops == 7) return "Strike the beast behind the teeth"; if ((int)(s.time / 9) % 2) return "Break the three teeth in the middle"; } if (s.which == T_WATCH) return (int)(s.time / 9) % 2 ? "Strike tick and tock on the left for a lock" : "Strike T I M E behind the turning disc"; const int need = rampsFor(p.next) - p.ramps; if (s.which == T_TOTALITY && (int)(s.time / 9) % 2) return "Strike the three moons on the left for a lock"; return need == 1 ? "One more ramp lights the " + start : std::to_string(need) + " ramps light the " + start;
}

} // namespace sol
