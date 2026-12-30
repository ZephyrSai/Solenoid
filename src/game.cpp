#include "game.hpp"
#include <cstdio>
#include <sys/stat.h>

namespace sol {

Game::Game(Renderer& r, Sound& s, std::string folder) : r_(r), snd_(s), folder_(std::move(folder)) { load(); go(set.welcomed ? Screen::Menu : Screen::Welcome); r_.load(table_); }

// ------------------------------------------------------------------------------------------------ keeping things
void Game::calm(Settings& s, bool on) { s.pulse = s.split = s.shake = s.bursts = s.shows = !on; }
struct Put { const char* k; bool* b = nullptr; int* i = nullptr; float* f = nullptr; int most = 1; };
static std::vector<Put> fields(Settings& s) { return {{"difficulty", nullptr, &s.difficulty, nullptr, 2}, {"balls", nullptr, &s.balls, nullptr, 1}, {"camera", nullptr, &s.camera, nullptr, 3}, {"swap", nullptr, &s.swap, nullptr, 3}, {"fps", nullptr, &s.fps, nullptr, 2}, {"scale", nullptr, &s.scale, nullptr, 2}, {"rumble", &s.rumble}, {"hints", &s.hints}, {"intime", &s.inTime}, {"calls", &s.calls}, {"pulse", &s.pulse}, {"glow", &s.glow}, {"mirror", &s.mirror}, {"shadows", &s.shadows}, {"world", &s.world}, {"bursts", &s.bursts}, {"shows", &s.shows}, {"shake", &s.shake}, {"split", &s.split}, {"hdr", &s.hdr}, {"smoothing", &s.smoothing}, {"stats", &s.stats}, {"music", nullptr, nullptr, &s.music}, {"sounds", nullptr, nullptr, &s.sounds}, {"welcomed", &s.welcomed}}; }
static bool write(const std::string& path, const void* d, size_t n) { const std::string t = path + ".new"; FILE* f = fopen(t.c_str(), "wb"); if (!f) return false; const bool ok = fwrite(d, 1, n, f) == n; return (fclose(f) == 0) && ok && !rename(t.c_str(), path.c_str()); }
static std::vector<uint8_t> readAll(const std::string& path) { std::vector<uint8_t> o; if (FILE* f = fopen(path.c_str(), "rb")) { uint8_t b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0 && o.size() < 1 << 20) o.insert(o.end(), b, b + n); fclose(f); } return o; }
void Game::load() {
    mkdir(folder_.c_str(), 0755); const auto raw = readAll(folder_ + "/settings.txt"); const std::string all(raw.begin(), raw.end()); auto fs = fields(set);
    for (size_t at = 0; at < all.size();) {
        const size_t e = std::min(all.find('\n', at), all.size()); const std::string line = all.substr(at, e - at); at = e + 1; char k[32], n[8]; double v; int t, h, i; long long sc;
        if (sscanf(line.c_str(), "best %d %d %d %3s %lld", &t, &h, &i, n, &sc) == 5) { if (t >= 0 && t < T_COUNT && h >= 0 && h < 3 && i >= 0 && i < 5 && sc > 0) { Best& b = best_[t][h][i]; for (int q = 0; q < 3; ++q) b.name[q] = std::isalnum((unsigned char)n[q]) ? n[q] : 'A'; b.score = sc; } continue; }
        if (sscanf(line.c_str(), "name %3s", n) == 1) { for (int q = 0; q < 3; ++q) if (std::isalnum((unsigned char)n[q])) name_[q] = n[q]; else break; continue; } if (sscanf(line.c_str(), "goals %d %d", &t, &i) == 2) { if (t >= 0 && t < T_COUNT) goals_[t] = i & 31; continue; }
        if (sscanf(line.c_str(), "%31s %lf", k, &v) != 2 || !std::isfinite(v)) continue; v = std::clamp(v, -1e6, 1e6); for (auto& p : fs) if (!std::strcmp(p.k, k)) { if (p.b) *p.b = v != 0; if (p.i) *p.i = std::clamp((int)v, 0, p.most); if (p.f) *p.f = clampf((float)v, 0, 1); } if (!std::strcmp(k, "table")) table_ = std::clamp((int)v, 0, T_COUNT - 1); if (!std::strcmp(k, "how")) how_ = std::clamp((int)v, 0, 3); if (!std::strcmp(k, "players")) players_ = std::clamp((int)v, 1, Rules::kWho);
    }
    for (auto& t : best_) for (auto& h : t) std::stable_sort(h, h + 5, [](const Best& a, const Best& b) { return a.score > b.score; }); saved_ = readAll(folder_ + "/game.bin"); if (saved_.size() < 64) saved_.clear();
}
void Game::save() {
    std::string o; char b[96]; for (auto& p : fields(set)) { snprintf(b, sizeof b, "%s %g\n", p.k, p.b ? (double)*p.b : p.i ? (double)*p.i : (double)*p.f); o += b; } snprintf(b, sizeof b, "table %d\nhow %d\nplayers %d\nname %s\n", table_, how_, players_, name_); o += b; for (int t = 0; t < T_COUNT; ++t) { snprintf(b, sizeof b, "goals %d %d\n", t, goals_[t]); o += b; for (int h = 0; h < 3; ++h) for (int i = 0; i < 5; ++i) if (best_[t][h][i].score > 0) { snprintf(b, sizeof b, "best %d %d %d %s %lld\n", t, h, i, best_[t][h][i].name, (long long)best_[t][h][i].score); o += b; } } write(folder_ + "/settings.txt", o.data(), o.size());
    if (playing() && wait_ == Wait::No && !demo_ && !autoplay && rules_.playing()) put();
}
// A game that is put away: the machine and the rules exactly as they were, even with a ball in the air.
struct Kept { char mark[8]; uint32_t size, shape; int32_t goals, before; Sim::State sim; Rules::State rules; uint64_t sum; }; static_assert(std::is_trivially_copyable_v<Sim::State> && std::is_trivially_copyable_v<Rules::State>);
static uint64_t sumOf(const void* d, size_t n) { uint64_t h = 1469598103934665603ull; const uint8_t* p = (const uint8_t*)d; for (size_t i = 0; i < n; ++i) h = (h ^ p[i]) * 1099511628211ull; return h; }
static uint32_t shapeOf(const Table& t) { std::vector<float> f; for (const sol::Part& p : t.parts) { f.push_back((float)p.kind); f.push_back(p.at.x); f.push_back(p.at.y); f.push_back(p.size); } for (const Edge& e : t.cols) { f.push_back(e.a.x); f.push_back(e.a.y); f.push_back(e.b.x); f.push_back(e.b.y); } f.push_back((float)t.lamps.size()); f.push_back((float)t.strips.size()); return (uint32_t)sumOf(f.data(), f.size() * sizeof(float)); }        // a game only fits the table it was played on
void Game::put() { auto k = std::make_unique<Kept>(); std::memset((void*)k.get(), 0, sizeof(Kept)); std::memcpy(k->mark, "SOLENOID", 8); k->size = sizeof(Kept); k->shape = shapeOf(*sim_.table); k->goals = rules_.goals; k->before = before_; std::memcpy((void*)&k->sim, &sim_.s, sizeof(Sim::State)); std::memcpy((void*)&k->rules, &rules_.s, sizeof(Rules::State)); k->sum = sumOf(k.get(), offsetof(Kept, sum)); saved_.assign((uint8_t*)k.get(), (uint8_t*)k.get() + sizeof(Kept)); write(folder_ + "/game.bin", saved_.data(), saved_.size()); }
bool Game::take() {
    auto k = std::make_unique<Kept>(); auto bad = [this] { saved_.clear(); remove((folder_ + "/game.bin").c_str()); return false; }; if (saved_.size() != sizeof(Kept)) return bad(); std::memcpy((void*)k.get(), saved_.data(), sizeof(Kept)); if (std::memcmp(k->mark, "SOLENOID", 8) || k->size != sizeof(Kept) || k->sum != sumOf(k.get(), offsetof(Kept, sum)) || k->rules.which < 0 || k->rules.which >= T_COUNT || k->shape != shapeOf(table(k->rules.which))) return bad();
    if (wait_ != Wait::Kept) { table_ = k->rules.which; wait_ = Wait::Kept; go(Screen::Play); return true; }        // first the table is brought out, then the game is put back on it
    rules_.look(sim_, table_); std::memcpy((void*)&sim_.s, &k->sim, sizeof(Sim::State)); std::memcpy((void*)&rules_.s, &k->rules, sizeof(Rules::State)); rules_.rebind(sim_); rules_.goals = (uint8_t)k->goals; before_ = k->before; rules_.cues.clear(); rules_.msgs.clear(); for (Flip& f : sim_.s.flip) f.on = false; sim_.events.clear(); how_ = (int)rules_.s.how; players_ = rules_.s.players; open(); return true;
}

// ------------------------------------------------------------------------------------------------ a game
void Game::show(int t) { mesh_ = r_.use(t); if (!mesh_) return; shown_ = t; stage_.open(t, mesh_); if (wait_ == Wait::No) demo(); }
void Game::demo() { demo_ = true; launched_ = 9; rules_.begin(sim_, shown_, How::Practice, 1, 0, 3, seed_ = rng_.next()); rules_.cues.clear(); bot_ = {}; bot_.rng.reseed(rng_.next()); bot_.want(*sim_.table, {}); ready_ = 0; ease_ = 1; }
void Game::start(int t, How how, int players, uint64_t seed) { table_ = std::clamp(t, 0, T_COUNT - 1); how_ = (int)how; players_ = std::clamp(players, 1, Rules::kWho); seed_ = seed; wait_ = Wait::New; go(Screen::Play); r_.load(table_); }
// Everything a game needs that is not part of the game.
void Game::open() { wait_ = Wait::No; demo_ = false; pull_ = peak_ = 0; pulling_ = stick_ = false; letGo(); ready_ = 0; tilt_ = 0; tick_ = 0; launched_ = 0; mainAt_ = -1; ease_ = rules_.s.phase == Rules::Phase::Live ? 0 : 1; for (int i = 0; i < kParts; ++i) off_[i] = sim_.s.off[i]; for (int& r : newRank_) r = 0; ask_.clear(); if (autoplay) { bot_ = {}; bot_.rng.reseed(seed_); bot_.want(*sim_.table, {}); } snd_.world(table_); }
void Game::letGo() { for (int i = 0; i < 2; ++i) { hands_[i] = false; if (sim_.table) sim_.button(i, false); } pulling_ = false; stick_ = false; pull_ = 0; }
void Game::flip(int side, bool on) { if (hands_[side] == on) return; hands_[side] = on; const bool dead = sim_.s.dead; sim_.button(side, on); if (dead) return; if (on) { rules_.turnLanes(side ? 1 : -1); shake(0.28f, 0.85f, 0); } say(on ? Say::FlipUp : Say::FlipDown, 0, 1, side ? 0.34f : -0.34f); }
void Game::fire(float k) { pull_ = 0; pulling_ = false; if (rules_.s.phase != Rules::Phase::Ready) return; shot_ = k; if (rules_.plunge(k)) ++launched_; }
void Game::pull(float v) { if (screen != Screen::Play || wait_ != Wait::No || autoplay) { stick_ = false; return; } if (v > 0.12f) { stick_ = true; pull_ = v; peak_ = std::max(v, peak_); } else if (stick_) { stick_ = false; if (peak_ > 0.15f) fire(peak_); pull_ = peak_ = 0; } }
void Game::nudge(V2 way) { if (now_ - nudgeAt_ < 0.20 || rules_.s.phase == Rules::Phase::Bonus) return; nudgeAt_ = now_; sim_.nudge(way); rules_.nudged(1); say(Say::Nudge, 0, 1, way.x * 0.015f); shake(0.55f, 0.25f, 0.06f); }
int Game::rank(int64_t v) const { if (how_ > 2 || v <= 0) return 0; for (int i = 0; i < 5; ++i) if (v > best_[table_][how_][i].score) return i + 1; return 0; }
void Game::finish() { saved_.clear(); remove((folder_ + "/game.bin").c_str()); ask_.clear(); letGo(); if (!autoplay) for (int i = 0; i < rules_.s.players; ++i) if (rank(rules_.s.p[i].score)) ask_.push_back(i); std::stable_sort(ask_.begin(), ask_.end(), [this](int a, int b) { return rules_.s.p[a].score > rules_.s.p[b].score; }); pos_ = 0; go(ask_.empty() ? Screen::Over : Screen::Name); if (!ask_.empty()) say(Say::Best); }
void Game::named() {
    const int who = ask_.front(); ask_.erase(ask_.begin()); const int64_t v = rules_.s.p[who].score; if (const int k = rank(v)) { Best* b = best_[table_][how_]; for (int i = 4; i >= k; --i) b[i] = b[i - 1]; std::memcpy(b[k - 1].name, name_, 4); b[k - 1].score = v; for (int& r : newRank_) if (r >= k && ++r > 5) r = 0; newRank_[who] = k; } pos_ = 0; open_ = 0; say(Say::Pick); if (ask_.empty()) go(Screen::Over); save();
}

// One slice of time for the machine and what it leads to. Short slices, so that the rules answer a ball before it has moved on.
void Game::run(float dt) {
    if (demo_ || autoplay) { if (rules_.s.phase == Rules::Phase::Ready && sim_.inShooter()) { ready_ += dt; if (ready_ > 0.7f) { ready_ = 0; shot_ = rng_.range(0.35f, 1); rules_.plunge(shot_); } } else ready_ = 0; bot_.play(sim_, dt); }
    sim_.run(dt); std::vector<Ev> ev; ev.swap(sim_.events); for (const Ev& e : ev) { rules_.feed(e); stage_.touch(e, sim_, set); if (!demo_) hear(e); } sim_.events = std::move(ev); sim_.events.clear(); rules_.tick(dt);
    if (rules_.cues.empty()) return; std::vector<Cue> c; c.swap(rules_.cues); for (const Cue& q : c) { stage_.cue(q, rules_, set); if (!demo_ && q.what == Do::Goal && !(goals_[table_] >> q.n & 1)) { goals_[table_] |= 1 << q.n; rules_.msgs.push_back({"GOAL REACHED", upper(rules_.th().goals[q.n]), Do::Goal, 2.6f, 0, 3}); } } if (demo_) return; hear(c); for (const Cue& q : c) if (q.what == Do::Over) { finish(); return; }
}

// ------------------------------------------------------------------------------------------------ what is heard and felt
static float panOf(V2 at) { return clampf((at.x - kMid) / 11, -1, 1) * 0.55f; }
void Game::hear(const Ev& e) {
    const float p = panOf(e.at), v = std::abs(e.v), hit = sat(0.25f + v / 110);
    switch (e.kind) {
        case Kind::Bumper: say(Say::Bumper, e.part, 0.75f + 0.25f * hit, p); shake(0.42f, 0.6f, 0); break; case Kind::Sling: say(Say::Sling, 0, 0.75f + 0.25f * hit, p); shake(0.34f, 0.7f, 0); break; case Kind::Target: say(Say::Target, e.part, hit, p); shake(0.22f, 0.9f, 0); break; case Kind::Body: say(Say::Target, e.part, hit, p); shake(0.5f, 0.3f, 0.08f); break; case Kind::Drop: say(Say::Drop, e.part, std::max(0.6f, hit), p); shake(0.32f, 0.5f, 0); break;
        case Kind::Spinner: say(Say::Spinner, 0, sat(v / 90), p); break; case Kind::Lane: { const std::string& t = sim_.table->parts[(size_t)e.part].tag; if (t.rfind("lane ", 0) == 0) say(Say::Lane, t.back() - '1', 0.8f, p); else if (t.find(" in") != std::string::npos || t.find(" out") != std::string::npos) say(Say::Lane, p < 0 ? 0 : 3, 0.55f, p); else say(Say::Gate, 0, 0.6f, p); break; }
        case Kind::Gate: say(Say::Gate, 0, sat(0.3f + v / 80), p); break; case Kind::Enter: if (v > 12) say(Say::Wall, 0, sat(v / 160), p, 4); break; case Kind::Fall: case Kind::Land: if (v > 8) say(Say::Land, 0, sat(0.2f + v / 90), p); break; case Kind::Clack: say(Say::Clack, 0, sat(v / 60), p); break; case Kind::Drain: say(Say::Land, 0, 0.5f, p); break;
        case Kind::Wall: { if (v < 14) break; const int m = e.mat == Mat::Steel ? 0 : e.mat == Mat::Wood ? 1 : e.mat == Mat::Rubber || e.mat == Mat::Post ? 2 : 4; say(Say::Wall, 0, sat(v / 130), p, m); break; } case Kind::Flip: if (e.ball >= 0 && v > 16) say(Say::Wall, 0, sat(v / 170), p, 2); break; default: break;
    }
}
// Several things can be reached with one shot. Each has its knock, but only the greatest of them plays its notes.
void Game::hear(const std::vector<Cue>& all) {
    struct Tune { Say s; int degree; float k, pan; int count, rank; } top{Say::Count, 0, 0, 0, 0, -1}; auto tune = [&](Say s, int rank, const Cue& c, float k = 1, int degree = 0) { if (rank > top.rank) top = {s, degree, k, panOf(c.at), c.n, rank}; };
    for (const Cue& c : all) switch (c.what) {
        case Do::Serve: say(Say::Kick, 0, 0.35f, 0.6f); break; case Do::Launch: say(Say::Launch, 0, c.n ? 0.6f : shot_, 0.6f); shake(0.3f + 0.4f * shot_, 0.3f, 0.12f); break; case Do::Skill: tune(Say::Skill, 6, c); break; case Do::Lanes: case Do::Mystery: tune(Say::Lanes, 3, c); break; case Do::Bank: case Do::Drops: tune(Say::Lanes, 3, c, 0.8f); break; case Do::Shot: tune(Say::Shot, 1, c, 1, c.n); break; case Do::Combo: tune(Say::Combo, 2, c); break;
        case Do::ModeLit: case Do::LockLit: case Do::KickLit: case Do::ExtraLit: tune(Say::Lit, 4, c); break; case Do::WizardLit: tune(Say::SuperLit, 7, c); break; case Do::ModeOn: tune(Say::ModeOn, 8, c); shake(0.5f, 0.2f, 0.25f); break; case Do::ModeStep: case Do::WizardStep: tune(Say::ModeStep, 5, c); break; case Do::ModeWon: tune(Say::ModeWon, 9, c); shake(0.7f, 0.3f, 0.35f); break; case Do::ModeLost: tune(Say::ModeLost, 2, c); break;
        case Do::Lock: tune(Say::Lock, 7, c); shake(0.5f, 0.3f, 0.15f); break; case Do::Multi: tune(Say::Multi, 12, c); shake(1, 0.2f, 0.7f); break; case Do::MultiEnd: tune(Say::ModeLost, 1, c, 0.6f); break; case Do::Jackpot: tune(Say::Jackpot, 10, c); shake(0.8f, 0.4f, 0.3f); break; case Do::SuperLit: tune(Say::SuperLit, 6, c); break; case Do::Super: tune(Say::Super, 13, c); shake(1, 0.3f, 0.6f); break; case Do::FeatHit: tune(Say::FeatHit, 5, c); shake(0.5f, 0.3f, 0.1f); break; case Do::Feat: tune(Say::Feat, 11, c); shake(0.9f, 0.2f, 0.5f); break;
        case Do::Extra: tune(Say::Extra, 12, c); shake(1, 1, 0); break; case Do::Save: tune(Say::Save, 4, c); break; case Do::Kick: say(Say::Kick, 0, 1, panOf(c.at)); tune(Say::Save, 4, c); shake(0.6f, 0.7f, 0); break; case Do::Drain: say(Say::Drain, 0, 1, 0, rules_.s.phase == Rules::Phase::Bonus && !rules_.s.tilt); shake(0.5f, 0.1f, 0.25f); break; case Do::BonusEnd: tune(Say::Lanes, 3, c, 0.7f); break; case Do::Warn: say(Say::Warn); shake(0.7f, 0.2f, 0.2f); break; case Do::Tilt: say(Say::Tilt); shake(1, 0.1f, 0.6f); break;
        case Do::Wizard: tune(Say::Wizard, 14, c); shake(1, 0.2f, 0.9f); break; case Do::WizardWon: tune(Say::WizardWon, 15, c); shake(1, 0.3f, 0.9f); break; case Do::Goal: tune(Say::Goal, 6, c); break; case Do::Over: tune(Say::Over, 16, c); break; case Do::Swallow: say(Say::Hole, 0, 0.9f, panOf(c.at)); shake(0.35f, 0.3f, 0); break; case Do::Spit: say(Say::Kick, 0, 0.8f, panOf(c.at)); shake(0.4f, 0.6f, 0); break; default: break;
    }
    if (top.rank >= 0) say(top.s, top.degree, top.k, top.pan, top.count);
}

// ------------------------------------------------------------------------------------------------ music
void Game::music(const Track* t, double from, double lo, double hi, float fade) { beat_ = std::ceil(beat_); track_ = t; road_ = {{beat_, from, lo, hi}, {}, false}; snd_.music(t, road_.now, beat_, fade); }
Part_ Game::wanted() const { if (!playing() || wait_ != Wait::No) return Part_::Menu; const Rules::State& s = rules_.s; switch (s.phase) { case Rules::Phase::Bonus: return Part_::Bonus; case Rules::Phase::Live: return s.multi == 2 ? Part_::Wizard : s.multi ? Part_::Multi : s.mode >= 0 ? Part_::Mode : Part_::Main; default: return Part_::Calm; } }
// Another part of the same song comes in on the first beat of a bar; the main part goes on where it was left. A wizard has a song of its own.
void Game::turnTo(Part_ p) {
    if (p == part_ && track_) return; const Track* menu = track("convergence"); if (part_ == Part_::Main && track_) { const Song& q = kSong[shown_]; mainAt_ = std::floor((road_.peek(beat_) - q.part[1][0]) / 16) * 16 + q.part[1][0]; } const bool had = track_ != nullptr; part_ = p;
    if (p == Part_::Menu) { if (track_ != menu || road_.now.lo > 1) music(menu, 0, 0, 64, had ? 2.4f : 3.0f); snd_.world(3); return; } if (p == Part_::Wizard) { music(menu, 160, 160, 320, 1.4f); snd_.world(3); return; }
    const Song& q = kSong[table_]; const Track* t = track(q.id); const double lo = q.part[(int)p][0], hi = q.part[(int)p][1], from = p == Part_::Main && mainAt_ >= lo && mainAt_ < hi ? mainAt_ : lo; if (track_ != t) { music(t, from, lo, hi, 2.0f); snd_.world(table_); return; } const Leg& on = road_.more ? road_.next : road_.now; if (on.lo == lo && on.hi == hi) return;
    const double unit = t->bpm > 130 ? 4 : 2, start = road_.now.at, soon = beat_ + 0.30 * t->bpm / 60; road_.next = {start + std::ceil((soon - start) / unit) * unit, from, lo, hi}; road_.more = true; snd_.leg(road_.next);
}

// ------------------------------------------------------------------------------------------------ every frame
void Game::update(double now) {
    if (last_ == 0) last_ = now; float dt = dt_ = (float)std::clamp(now - last_, 0.0, 0.1); last_ = now; now_ = now; const bool inPlay = playing();
    // Another table: the light goes down, the tables change places, the light comes up.
    const bool change = shown_ != table_; if (change) { r_.load(table_); if ((fade_ < 0.03f || shown_ < 0) && r_.ready(table_)) { show(table_); fade_ = 0; } } fade_ = approach(fade_, change ? 0 : 1, change ? 11 : 3.2f, dt);
    if (wait_ != Wait::No && shown_ == table_) { if (wait_ == Wait::New) { rules_.begin(sim_, table_, (How)how_, players_, set.difficulty, set.balls ? 5 : 3, seed_); before_ = goals_[table_]; open(); } else if (!take()) { wait_ = Wait::No; demo(); go(Screen::Menu); } }
    const bool live = screen == Screen::Play && wait_ == Wait::No && !demo_; if ((live || (demo_ && !inPlay)) && shown_ >= 0 && wait_ == Wait::No) {
        ease_ = std::min(1.f, ease_ + dt / 1.3f); const float k = demo_ || rules_.s.phase != Rules::Phase::Live ? 1 : mix(0.10f, 1, smooth(ease_)); const int n = std::max(1, (int)std::ceil(dt * 120 - 0.01f)); for (int i = 0; i < n && (demo_ || screen == Screen::Play); ++i) run(dt * k / n);
        if (live) { bool up = false; for (size_t i = 0; i < sim_.table->parts.size(); ++i) { up |= off_[i] && !sim_.s.off[i] && sim_.table->parts[i].kind == Kind::Drop; off_[i] = sim_.s.off[i]; } if (up) say(Say::Raise); if (rules_.s.phase == Rules::Phase::Bonus && rules_.s.bonusShown > 0) { tick_ -= dt; if (tick_ <= 0) { tick_ = 0.085f; say(Say::Tick, ticks_++, 0.9f); } } else ticks_ = 0; }
        if (pulling_) pull_ = std::min(1.f, pull_ + dt / 1.15f); if (stick_) peak_ = approach(peak_, pull_, 7, dt); if (rules_.s.phase != Rules::Phase::Ready) { pull_ = 0; pulling_ = false; }
    }
    tilt_ = rules_.s.tilt && inPlay ? tilt_ + dt : 0; view_ += dt; open_ += dt; hud_ = approach(hud_, inPlay && screen == Screen::Play ? 1 : 0, 5, dt); turn_ += dt;
    // Balls that roll
    roll_ = {}; if (live) { float w = 0, px = 0; for (const Ball& b : sim_.s.ball) { if (b.where == At::Gone || b.where == At::Held) continue; if (b.where == At::Rail) { roll_.wire = std::max(roll_.wire, sat(std::abs(b.vz) / 60)); continue; } if (b.z > 0.05f && b.where == At::Field && b.layer == 0) continue; const float k = sat(len(b.v) / 85); roll_.wood = std::max(roll_.wood, k); w += k; px += k * panOf(b.p); } if (w > 0) roll_.pan = px / w; for (size_t i = 0; i < sim_.table->parts.size(); ++i) roll_.pull = std::max(roll_.pull, sat(sim_.s.pull[i])); }
    // The clock of the song, and what is heard in it now
    if (shown_ >= 0 || !inPlay) turnTo(wanted()); if (track_) { beat_ += dt * track_->bpm / 60.0; pulse_.read(*track_, snd_.heard(track_), road_.where(beat_), dt); const bool brake = rules_.s.tilt && inPlay && tilt_ < 1.5f; snd_.sync(beat_, held() ? 0.40f : rules_.s.tilt && inPlay ? 0.34f : inPlay ? 1.f : 0.88f, roll_, brake); } snd_.gains(set.music, set.sounds, set.inTime, set.calls);
    { mu_.beat = (float)std::fmod(beat_, 61440.0); mu_.pulse = pulse_.beat; mu_.bass = pulse_.bass; mu_.drum = pulse_.drum; mu_.body = pulse_.body; mu_.lead = pulse_.lead; mu_.dt = dt; pulse_.write(mu_.song, set.pulse ? 1 : 0.35f); mu_.aspect = r_.width() / 720; }
    stage_.menu = !inPlay; stage_.menuTurn = 0.10f + 0.42f * std::sin(turn_ * 0.055f); stage_.aside = screen == Screen::Menu || screen == Screen::Guide ? 9.0f : 0; stage_.plunge = pull_; const float dim = (held() ? 0.62f : screen == Screen::Name || screen == Screen::Over ? 0.7f : 1) * fade_; stage_.dim = approach(stage_.dim, dim, change ? 30 : 7, dt); if (shown_ >= 0) stage_.step(held() ? dt * 0.25f : dt, sim_, rules_, set, mu_);
    { Look l; l.attract = demo_ || !inPlay; l.plunge = pull_; l.beat = beat_; l.pulse = set.pulse ? pulse_.beat : 0; l.moving = !held(); if (how_ < 3 && shown_ >= 0) l.best = best_[shown_][how_]; l.how = kHow[how_]; if (shown_ >= 0 && board_.step(dt, rules_, l)) r_.dots(board_.px(), Board::W, Board::H); }
    if (heldKey_ && screen != Screen::Play && now_ - heldAt_ > 0.42) { heldAt_ = now_ - 0.32; const int k = heldKey_; key((Key)(k - 1), true, now_); }        // a direction that is held in a menu repeats
}

void Game::draw() { r_.begin(); if (shown_ >= 0) stage_.fill(r_, sim_, rules_, set); r_.scene.u.dt = dt_; drawHud(); drawMenu(); }

// ------------------------------------------------------------------------------------------------ words
std::string Game::hint(Key k) const {
    if (pad) { const bool ps = pad == 2; const std::string A = ps ? "\u2715" : "A", B = ps ? "\u25CB" : "B"; const bool t = set.swap & 1, m = set.swap & 2; switch (k) { case Key::FlipL: return ps ? "L2 or L1" : "LT or LB"; case Key::FlipR: return ps ? "R2 or R1" : "RT or RB"; case Key::Launch: return t ? B : A; case Key::NudgeU: return "Left stick"; case Key::View: return ps ? "\u25A1" : "X"; case Key::Ok: return m ? B : A; case Key::Back: return m ? A : B; default: return ""; } }
    switch (k) { case Key::FlipL: return "\u2190"; case Key::FlipR: return "\u2192"; case Key::Launch: return "Space"; case Key::NudgeU: return "A, W or D"; case Key::View: return "C"; case Key::Ok: return "Return"; case Key::Back: return "Esc"; default: return ""; }
}
// ------------------------------------------------------------------------------------------------ menus
void Game::go(Screen s) {
    if (s != screen) { if (s == Screen::Settings || s == Screen::Help || s == Screen::Credits || s == Screen::Guide || s == Screen::Records) from_ = screen; else from_ = Screen::Menu; } if (screen == Screen::Play && s != Screen::Play) letGo(); const Screen was = screen; screen = s; at_ = 0; scroll_ = 0; slide_ = 0; open_ = 0; heldKey_ = 0; if (s == Screen::Play && was == Screen::Pause) ease_ = 0; if ((s == Screen::Menu || s == Screen::Records) && !demo_ && shown_ >= 0 && wait_ == Wait::No) demo(); rowsFor();
}
void Game::rowsFor() {
    rows_.clear(); auto one = [&](const char* n, std::function<void()> f) { rows_.push_back({n, "", {}, std::move(f)}); }; auto to = [&](const char* n, Screen s) { one(n, [this, s] { say(Say::Pick); go(s); }); }; auto back = [this] { say(Say::Back); save(); go(from_ == Screen::Pause ? Screen::Pause : Screen::Menu); }; auto again = [this] { say(Say::Pick); start(table_, (How)how_, players_, (uint64_t)(now_ * 1e6) ^ rng_.next()); };
    auto pickTable = [this](int d) { table_ = (table_ + d + T_COUNT) % T_COUNT; };
    switch (screen) {
        case Screen::Welcome: one("Full light", [this] { calm(set, false); set.welcomed = true; say(Say::Pick); go(Screen::Menu); save(); }); one("Calm light", [this] { calm(set, true); set.welcomed = true; say(Say::Pick); go(Screen::Menu); save(); }); break;
        case Screen::Menu: if (!saved_.empty()) one("Carry on", [this] { say(Say::Pick); if (!take()) { rowsFor(); at_ = 0; } }); one("Play", again); rows_.push_back({"Table", theme(table_).name, pickTable, {}}); rows_.push_back({"Game", kHow[how_], [this](int d) { how_ = (how_ + d + 4) % 4; }, {}}); rows_.push_back({"Players", std::to_string(players_), [this](int d) { players_ = (players_ - 1 + d + Rules::kWho) % Rules::kWho + 1; }, {}}); to("Table guide", Screen::Guide); to("Records", Screen::Records); to("Settings", Screen::Settings); to("How to play", Screen::Help); to("Credits", Screen::Credits); if (!kWeb) one("Quit", [this] { save(); quit = true; }); break;
        case Screen::Guide: if (from_ != Screen::Pause) rows_.push_back({"Table", theme(table_).name, pickTable, {}}); one("Back", back); break;
        case Screen::Records: rows_.push_back({"Table", theme(table_).name, pickTable, {}}); rows_.push_back({"Game", kHow[std::min(how_, 2)], [this](int d) { how_ = (std::min(how_, 2) + d + 3) % 3; }, {}}); one("Back", back); break;
        case Screen::Pause: one("Resume", [this] { say(Say::Pick); go(Screen::Play); }); one("Save for later", [this] { say(Say::Back); put(); save(); go(Screen::Menu); }); to("Table guide", Screen::Guide); to("Settings", Screen::Settings); to("How to play", Screen::Help); one("End the game", [this] { say(Say::Back); if (rules_.s.how == How::Practice) { saved_.clear(); remove((folder_ + "/game.bin").c_str()); go(Screen::Menu); return; } rules_.endGame(); rules_.cues.clear(); if (rules_.s.players) say(Say::Over); finish(); }); break;
        case Screen::Name: one("Done", [this] { named(); }); break; case Screen::Over: one("Once more", again); to("Records", Screen::Records); one("Main menu", [this] { say(Say::Back); go(Screen::Menu); }); break;
        case Screen::Settings: {
            const char* g = nullptr; auto yes = [&](const char* n, bool* b) { rows_.push_back({n, *b ? "On" : "Off", [this, b](int) { *b = !*b; settingsChanged = true; }, {}, g}); g = nullptr; }; auto pick = [&](const char* n, int* v, std::vector<const char*> o) { const int c = (int)o.size(); rows_.push_back({n, o[(size_t)std::clamp(*v, 0, c - 1)], [this, v, c](int d) { *v = (*v + d + c) % c; settingsChanged = true; }, {}, g}); g = nullptr; }; auto level = [&](const char* n, float* f) { rows_.push_back({n, std::to_string((int)std::lround(*f * 100)) + "%", [f](int d) { *f = clampf(std::round(*f * 10 + d) / 10, 0, 1); }, {}, g}); g = nullptr; };
            g = "Play"; pick("Difficulty of a new game", &set.difficulty, {"Relaxed", "Normal", "Fierce"}); pick("Balls in a game", &set.balls, {"Three", "Five"}); pick("Camera", &set.camera, {kView[0], kView[1], kView[2], kView[3]}); yes("Say what to shoot next", &set.hints); yes(fingers && !pad ? "Vibration" : "Controller rumble", &set.rumble); if (!fingers || pad) pick(pad == 2 ? "Swap \u2715 and \u25CB" : "Swap A and B", &set.swap, {"Off", "While playing", "In menus", "Everywhere"});
            g = "Sound"; level("Music", &set.music); level("The machine", &set.sounds); yes("Shots play notes with the song", &set.calls); yes("Those notes wait for the beat", &set.inTime);
            g = "Light"; yes("Move with the music", &set.pulse); yes("Glow", &set.glow); yes("Reflections in the table", &set.mirror); yes("Shadows", &set.shadows); yes("Living world around the table", &set.world); yes("Sparks and trails", &set.bursts); yes("Waves of light through the lamps", &set.shows); yes("Table dips when hit", &set.shake); yes("Colour split", &set.split);
            g = "Screen"; if (!kWeb) { yes("Brighter lights on HDR screens", &set.hdr); pick("Frame rate", &set.fps, {"Display", "120", "60"}); } pick("Sharpness", &set.scale, {"Full", "Three quarters", "Half"}); yes("Smooth edges", &set.smoothing); yes("Show speed", &set.stats); one("Back", back); break; }
        case Screen::Help: case Screen::Credits: one("Back", back); break; default: break;
    }
}
// ------------------------------------------------------------------------------------------------ input
void Game::type(char c) { if (screen != Screen::Name || open_ < 0.3f) return; if (!std::isalnum((unsigned char)c) || pos_ > 2) return; name_[pos_++] = (char)std::toupper((unsigned char)c); say(Say::Move, pos_); }
void Game::key(Key k, bool down, double when) {
    if (screen == Screen::Play) {
        if (k == Key::Back) { if (down) { say(Say::Back); if (wait_ != Wait::No) { wait_ = Wait::No; demo(); go(Screen::Menu); return; } go(Screen::Pause); save(); } return; } if (wait_ != Wait::No || k > Key::View) return; if (k == Key::View) { if (down) { set.camera = (set.camera + 1) % 4; view_ = 0; } return; } if (autoplay) return;
        switch (k) { case Key::FlipL: flip(0, down); break; case Key::FlipR: flip(1, down); break; case Key::Launch: if (down) { if (rules_.s.phase == Rules::Phase::Ready) { pulling_ = true; pull_ = 0; } } else if (pulling_) fire(pull_ < 0.10f ? 0.68f + rng_.range(0, 0.12f) : pull_); break; case Key::NudgeL: if (down) nudge({-20, 7}); break; case Key::NudgeR: if (down) nudge({20, 7}); break; case Key::NudgeU: if (down) nudge({0, 20}); break; default: break; } return;
    }
    if (k < Key::Back) return; if (!down) { if (heldKey_ == (int)k + 1) heldKey_ = 0; return; } if ((screen == Screen::Over || screen == Screen::Name) && open_ < 0.6f) return; const bool way = k >= Key::Left && k <= Key::Down; if (way && heldKey_ != (int)k + 1) { heldKey_ = (int)k + 1; heldAt_ = when; }
    if (screen == Screen::Name) {
        static const std::string all = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"; switch (k) { case Key::Up: case Key::Down: if (pos_ > 2) { pos_ = 2; break; } { size_t i = all.find(name_[pos_]); if (i == std::string::npos) i = 0; name_[pos_] = all[(i + (k == Key::Up ? 1 : all.size() - 1)) % all.size()]; } say(Say::Move, pos_); break; case Key::Left: case Key::Back: pos_ = std::max(0, pos_ - 1); say(Say::Move, pos_); break; case Key::Right: pos_ = std::min(3, pos_ + 1); say(Say::Move, pos_); break; case Key::Ok: if (pos_ < 3) { ++pos_; say(Say::Move, pos_); } else named(); break; default: break; } return;
    }
    const int n = (int)rows_.size(); if (!n) return; Row row = rows_[(size_t)std::clamp(at_, 0, n - 1)]; auto redo = [this] { const int a = at_; rowsFor(); at_ = std::min(a, std::max(0, (int)rows_.size() - 1)); };
    switch (k) {
        case Key::Up: at_ = (at_ + n - 1) % n; if (n > 1) say(Say::Move, n - at_); break; case Key::Down: at_ = (at_ + 1) % n; if (n > 1) say(Say::Move, n - at_); break; case Key::Left: case Key::Right: if (row.change) { row.change(k == Key::Left ? -1 : 1); say(Say::Move, at_ + (k == Key::Right)); redo(); } break; case Key::Ok: if (row.go) row.go(); else if (row.change) { row.change(1); say(Say::Move, at_); redo(); } break;
        case Key::Back: if (screen == Screen::Pause) { say(Say::Pick); go(Screen::Play); } else if (from_ == Screen::Pause && (screen == Screen::Settings || screen == Screen::Help || screen == Screen::Guide)) { say(Say::Back); save(); go(Screen::Pause); } else if (screen != Screen::Menu && screen != Screen::Welcome) { say(Say::Back); save(); go(Screen::Menu); } break; default: break;
    }
}
void Game::pointer(float x, float y, bool click, float wheel) {
    if (screen == Screen::Play) return; if (wheel != 0) { const int n = (int)rows_.size(); wheel_ += wheel; while (std::abs(wheel_) >= 1) { at_ = std::clamp(at_ + (wheel_ > 0 ? 1 : -1), 0, std::max(0, n - 1)); wheel_ += wheel_ > 0 ? -1 : 1; } return; }
    for (const Hit& h : std::vector<Hit>(hits_)) if (x >= h.x0 && x <= h.x1 && y >= h.y0 && y <= h.y1) {
        if (screen == Screen::Name) { if (!click || open_ < 0.4f) return; if (h.part == 3) { named(); return; } pos_ = h.part % 10; key(h.part < 20 ? Key::Up : Key::Down, true, now_); heldKey_ = 0; return; }
        if (h.i != at_) { at_ = h.i; say(Say::Move, (int)rows_.size() - at_); } if (!click) return; const Row& r = rows_[(size_t)h.i]; const Key k = r.go ? Key::Ok : x < h.x0 + (h.x1 - h.x0) * 0.62f ? Key::Left : Key::Right; key(k, true, now_); key(k, false, now_); return; }
}
void Game::focusLost() { if (screen == Screen::Play && !autoplay) { if (wait_ != Wait::No) { wait_ = Wait::No; demo(); go(Screen::Menu); } else go(Screen::Pause); } if (sim_.table && !demo_) letGo(); heldKey_ = 0; save(); }

} // namespace sol
