// Solenoid for the browser - the words. The Mac draws them on glass itself; here they are handed to the page, which has its own letters, scrolls, and fits any screen.
#include "page.hpp"
#include <cstdio>

#define OUT(name) extern "C" __attribute__((export_name(#name)))
namespace sol {
void Game::drawHud() {} void Game::drawMenu() {} void Game::lens(float, float, float, float, float) {}
namespace {
struct Json { std::string s; void key(const char* k) { if (s.back() != '{') s += ','; s += '"'; s += k; s += "\":"; } void str(const std::string& v) { s += '"'; for (char c : v) { if (c == '"' || c == '\\') s += '\\'; s += c; } s += '"'; } void put(const char* k, const std::string& v) { key(k); str(v); } void put(const char* k, int v) { key(k); s += std::to_string(v); } void list(const char* k, int n, const std::function<void(int)>& f) { key(k); s += '['; for (int i = 0; i < n; ++i) { if (i) s += ','; f(i); } s += ']'; } void row(std::initializer_list<std::string> v) { s += '['; bool first = true; for (const std::string& q : v) { if (!first) s += ','; first = false; str(q); } s += ']'; } };
std::string lastMenu, lastHud, shownMenu, shownHud;
std::string hex(uint32_t v) { char b[8]; for (int i = 0; i < 6; ++i) b[i] = "0123456789abcdef"[v >> (20 - i * 4) & 15]; return "#" + std::string(b, 6); }
}
void Page::again() { lastMenu.clear(); lastHud.clear(); G->rowsFor(); }
std::string Page::menu(const Game& g) {
    Json j{"{"}; const Theme& th = theme(g.table_); j.put("s", (int)g.screen); if (g.screen == Screen::Play) return j.s + "}"; j.put("at", g.at_); j.put("pad", g.pad); j.put("swap", g.set.swap); j.put("t", g.table_); j.put("how", kHow[g.how_]);
    j.list("rows", (int)g.rows_.size(), [&](int i) { const Game::Row& r = g.rows_[(size_t)i]; j.row({r.name, r.value, r.group ? r.group : "", r.change ? "1" : ""}); });
    auto goals = [&](int t) { j.put("bits", g.goals_[t]); j.list("goals", 5, [&](int i) { j.str(theme(t).goals[i]); }); };
    switch (g.screen) {
        case Screen::Menu: j.put("name", th.name); j.put("line", th.line); j.put("detail", std::string(kHow[g.how_]) + ": " + (g.how_ == 0 ? std::string(g.set.balls ? "five balls, " : "three balls, ") + (g.set.difficulty == 0 ? "relaxed" : g.set.difficulty == 1 ? "normal" : "fierce") : std::string(kHowLine[g.how_]))); j.put("bits", g.goals_[g.table_]); j.put("best", g.how_ < 3 && g.best_[g.table_][g.how_][0].score ? Rules::num(g.best_[g.table_][g.how_][0].score) : ""); if (g.track_) j.put("song", std::string(g.track_->title) + "  \u00B7  " + g.track_->by); break;
        case Screen::Pause: j.put("name", theme(g.shown_).name); j.put("detail", kHow[(int)g.rules_.s.how]); break;
        case Screen::Name: if (!g.ask_.empty()) { const int who = g.ask_.front(), k = g.rank(g.rules_.s.p[who].score); j.put("rank", k); j.put("who", g.rules_.s.players > 1 ? who + 1 : 0); j.put("name", theme(g.shown_).name); j.put("score", Rules::num(g.rules_.s.p[who].score)); j.put("letters", g.name_); j.put("pos", g.pos_); } break;
        case Screen::Over: {
            const Rules::State& s = g.rules_.s; j.put("name", theme(g.shown_).name); j.put("detail", kHow[(int)s.how]); std::vector<int> o; for (int i = 0; i < s.players; ++i) o.push_back(i); std::stable_sort(o.begin(), o.end(), [&](int a, int b) { return s.p[a].score > s.p[b].score; }); j.list("who", s.players, [&](int i) { const int q = o[(size_t)i]; j.row({std::to_string(q + 1), Rules::num(s.p[q].score), std::to_string(g.newRank_[q])}); });
            const Rules::Player& p = s.p[0]; if (s.players == 1) j.list("facts", 5, [&](int i) { const int v[5] = {p.multis, p.supers, p.bestCombo, p.spins, p.wizards}; const char* n[5] = {"Multiballs", "Super jackpots", "Longest chain", "Spins", "Wizards"}; j.row({n[i], std::to_string(v[i])}); }); goals(g.shown_); j.put("before", g.before_); break; }
        case Screen::Records: { const int h = std::min(g.how_, 2); j.list("best", 5, [&](int i) { const Best& b = g.best_[g.table_][h][i]; j.row({b.score ? b.name : "", b.score ? Rules::num(b.score) : ""}); }); goals(g.table_); break; }
        case Screen::Guide: {
            j.put("name", th.name); j.put("line", th.line); j.put("story", th.story); j.list("modes", 6, [&](int i) { const Mode& m = th.modes[i]; j.row({hex(m.col), m.name, m.line}); }); const char* need = g.table_ == T_LEVIATHAN ? "Opens after three beasts, three dives and Frenzy" : g.table_ == T_TOTALITY ? "Opens after four planets, three corona loops and Eclipse" : "Opens when the clock has gone round to twelve";
            j.list("great", 3, [&](int i) { if (i == 0) j.row({hex(th.hue), th.multi, th.multiLine}); else if (i == 1) j.row({hex(th.hue2), th.wizard, th.wizardLine}); else j.row({"", "", need}); }); goals(g.table_); break; }
        case Screen::Credits: j.list("songs", (int)tracks().size(), [&](int i) { const Track& t = tracks()[(size_t)i]; const char* where = "Menus and wizards"; for (int k = 0; k < T_COUNT; ++k) if (!std::strcmp(kSong[k].id, t.id)) where = theme(k).name; j.row({t.title, where, t.by, t.page}); }); break;
        default: break;
    } return j.s + "}";
}
std::string Page::hud(const Game& g) {
    Json j{"{"}; const bool on = g.screen == Screen::Play && !g.demo_ && g.wait_ == Game::Wait::No; j.put("on", on); if (!g.stats.empty()) j.put("stats", g.stats); if (!on) return j.s + "}"; const Rules& R = g.rules_; const Rules::State& s = R.s;
    if (g.set.hints && !s.tilt) { j.put("next", R.next()); std::array<std::pair<std::string, bool>, 4> o; const int n = R.wizardParts(o); if (s.phase == Rules::Phase::Live || s.phase == Rules::Phase::Ready) j.list("deep", n, [&](int i) { j.str(o[(size_t)i].first); }); }
    if (s.players > 1) { j.put("who", s.who); j.list("all", s.players, [&](int i) { j.str(Rules::num(s.p[i].score)); }); } if (s.how == How::FiveMinutes && s.players == 1) j.put("clock", (int)std::ceil(s.clock)); if (s.phase == Rules::Phase::Ready) j.put("ready", 1); if (g.launched_ < 1 && !g.autoplay && s.phase == Rules::Phase::Ready && g.set.hints) j.put("first", 1); j.put("pad", g.pad);
    if (!R.msgs.empty() && R.msgs[0].art != Do::Bonus && (R.msgs[0].rank >= 4 || R.msgs[0].art == Do::SuperLit) && R.msgs[0].secs - R.msgs[0].t > 0.3f) { const Msg& m = R.msgs[0]; j.put("big", m.big); j.put("small", m.small); } if (g.view_ < 1.6f) j.put("view", kView[g.set.camera]); return j.s + "}";
}
void Page::pick(Game& g, int i, int way) { if (i < 0 || i >= (int)g.rows_.size() || g.screen == Screen::Play || g.screen == Screen::Name) return; g.at_ = i; const Key k = g.rows_[(size_t)i].go ? Key::Ok : way < 0 ? Key::Left : Key::Right; g.key(k, true, g.now_); g.key(k, false, g.now_); }
void Page::aim(Game& g, int i) { if (i < 0 || i >= (int)g.rows_.size() || i == g.at_ || g.screen == Screen::Play || g.screen == Screen::Name) return; g.at_ = i; g.say(Say::Move, (int)g.rows_.size() - i); }
// A finger that pulls the plunger down by hand takes over from the one that fills up by itself.
void Page::drag(Game& g, float v) { if (v > 0.12f) g.pulling_ = false; g.pull(v); }
void Page::letter(Game& g, int i, int way) { if (g.screen != Screen::Name || g.open_ < 0.4f) return; g.pos_ = i; g.key(way > 0 ? Key::Up : Key::Down, true, g.now_); g.heldKey_ = 0; }
void Page::done(Game& g) { if (g.screen == Screen::Name && g.open_ > 0.6f && !g.ask_.empty()) g.named(); }
void Page::about(const Game& g, float* o) { const Rules::State& s = g.rules_.s; o[0] = smooth(g.hud_ * 1.2f - 0.1f); o[1] = g.pull_; o[2] = smooth(g.open_ / 0.35f); o[3] = s.phase == Rules::Phase::Ready; o[4] = g.fade_; o[5] = g.shown_ >= 0; o[6] = g.demo_; o[7] = (float)g.sim_.count(); }
} // namespace sol
using namespace sol;

OUT(menu) const char* menu() { std::string s = Page::menu(*G); if (s == lastMenu) return nullptr; lastMenu = s; return lastMenu.c_str(); }
OUT(hud) const char* hud() { std::string s = Page::hud(*G); if (s == lastHud) return nullptr; lastHud = s; return lastHud.c_str(); }
OUT(pick) void pick(int i, int way) { Page::pick(*G, i, way); } OUT(aim) void aim(int i) { Page::aim(*G, i); } OUT(drag) void drag(float v) { Page::drag(*G, v); } OUT(letter) void letter(int i, int way) { Page::letter(*G, i, way); } OUT(done) void done() { Page::done(*G); }
OUT(about) const float* about() { static float o[8]; Page::about(*G, o); return o; }
OUT(stats) void stats(const char* s) { G->stats = s; }
OUT(option) float option(const char* name, float v, int write) { Settings& s = G->set; struct { const char* n; bool* b; int* i; float* f; } all[] = {{"stats", &s.stats}, {"scale", nullptr, &s.scale}, {"smoothing", &s.smoothing}, {"glow", &s.glow}, {"mirror", &s.mirror}, {"rumble", &s.rumble}, {"camera", nullptr, &s.camera}, {"difficulty", nullptr, &s.difficulty}, {"welcomed", &s.welcomed}, {"pulse", &s.pulse}, {"music", nullptr, nullptr, &s.music}, {"sounds", nullptr, nullptr, &s.sounds}, {"world", &s.world}}; for (auto& q : all) if (!std::strcmp(q.n, name)) { if (write) { if (q.b) *q.b = v != 0; if (q.i) *q.i = (int)v; if (q.f) *q.f = v; } return q.b ? (float)*q.b : q.i ? (float)*q.i : *q.f; } return -1; }
// For tests, and for the pictures and film of the browser version: starts a game that plays itself, or one that waits for a player.
OUT(play) void play(int table, int how, int players, int seed, int itself) { G->set.welcomed = true; G->autoplay = itself != 0; G->start(table, (How)how, players, (uint64_t)seed); } OUT(fingers) void fingers(int on) { G->fingers = on != 0; Page::again(); } OUT(goto) void goTo(int s) { G->go((Screen)s); } OUT(score) double score() { return (double)G->rules().me().score; }
#ifdef LAB        // only in the test build: brings the loudest moments at once, for measuring the light. Tells: 1 a ball is in play, 2 a mode, 4 multiball, 8 the wizard
OUT(lab) int lab(int what) {
    Rules& R = G->rules(); switch (what) { case 1: R.me().modeLit = true; break; case 2: R.me().lockLit = true; R.me().locks = 2; break; case 3: if (R.s.multi == 1) R.s.multi = 0; R.me().wizardLit = true; break; case 4: R.cues.push_back({Do::Jackpot, 1, 0, {9, 22}}); break; case 5: R.cues.push_back({Do::Super, 1, 0, {9, 28}}); break; case 6: R.cues.push_back({Do::WizardWon, 1, 0, {9, 20}}); break; case 7: R.cues.push_back({Do::Tilt, 1, 0, {9, 20}}); break; case 8: Game::calm(G->set, true); G->set.difficulty = 0; break; case 9: Game::calm(G->set, false); G->set.difficulty = 0; break; }
    return (R.s.phase == Rules::Phase::Live) | (R.s.mode >= 0) << 1 | (R.s.multi == 1) << 2 | (R.s.multi == 2) << 3;
}
#endif
