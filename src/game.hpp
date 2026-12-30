// Solenoid - ties the machine, the rules, the music and the picture together, and holds the menus.
#pragma once
#include "audio.hpp"
#include "board.hpp"
#include "bot.hpp"
#include "stage.hpp"

namespace sol {

enum class Key : uint8_t { FlipL, FlipR, Launch, NudgeL, NudgeR, NudgeU, View, Back, Left, Right, Up, Down, Ok, Count };
enum class Screen : uint8_t { Welcome, Menu, Guide, Records, Settings, Help, Credits, Play, Pause, Name, Over };
enum class Part_ : uint8_t { Calm, Main, Mode, Multi, Bonus, Wizard, Menu };        // which part of the music
struct Shake { float strength, sharp, seconds; };

inline const char* const kHow[4] = {"Classic", "One ball", "Five minutes", "Practice"}; inline const char* const kHowLine[4] = {"Play until the last ball is gone", "One ball, and no second chance", "As much as you can before the clock runs out", "The balls never run out, and nothing is recorded"}; inline const char* const kView[4] = {"Follow the ball", "Whole table", "Player's eye", "From above"};
// The parts of each table's song, in beats: waiting, playing, a mode, a multiball, the bonus.
struct Song { const char* id; double part[5][2]; };
inline const Song kSong[T_COUNT] = {{"nightfall", {{0, 96}, {96, 192}, {320, 416}, {448, 640}, {200, 264}}}, {"dreams", {{416, 480}, {32, 160}, {256, 384}, {544, 672}, {480, 544}}}, {"resonance", {{0, 64}, {64, 192}, {272, 336}, {336, 400}, {0, 64}}}};
inline std::string upper(std::string s) { for (char& c : s) c = (char)std::toupper((unsigned char)c); return s; }

#ifdef __wasm__
constexpr bool kWeb = true;
#else
constexpr bool kWeb = false;
#endif

class Game {
    friend struct Page;
public:
    Game(Renderer& r, Sound& s, std::string folder);
    void key(Key k, bool down, double when); void pull(float v); void type(char c); void pointer(float x, float y, bool click, float wheel); void update(double now); void draw(); void save(); void focusLost();        // pull: how far a stick holds the plunger back
    Settings set; Screen screen = Screen::Menu; bool settingsChanged = true, autoplay = false, quit = false; std::string stats; int pad = 0; bool fingers = false; std::vector<Shake> shakes;        // pad: 0 keyboard, 1 letters on the buttons, 2 shapes. fingers: played on a touch screen
    int wantedFps() const { return screen == Screen::Play ? (set.fps == 1 ? 120 : set.fps == 2 ? 60 : 0) : 60; } static void calm(Settings& s, bool on); std::string hint(Key k) const;        // what a key or button is called now
    void start(int table, How how, int players, uint64_t seed); bool hasSaved() const { return !saved_.empty(); } bool waiting() const { return wait_ != Wait::No || shown_ != table_; }
    Rules& rules() { return rules_; } Sim& sim() { return sim_; } Stage& stage() { return stage_; } int part() const { return (int)part_; } const Best* best(int t, int h) const { return best_[t][h]; } int goals(int t) const { return goals_[t]; } void go(Screen s); int row() const { return at_; } int rows() const { return (int)rows_.size(); } const std::string& rowName(int i) const { return rows_[(size_t)i].name; }
private:
    enum class Wait : uint8_t { No, New, Kept }; struct Row { std::string name, value; std::function<void(int)> change; std::function<void()> go; const char* group = nullptr; }; struct Hit { float x0, y0, x1, y1; int i, part; };
    void rowsFor(); void load(); void put(); bool take(); void show(int table); void demo(); void open(); void run(float dt); void hear(const Ev& e); void hear(const std::vector<Cue>& c); void finish(); void named(); void fire(float k); void nudge(V2 way); void flip(int side, bool on); void letGo();
    void music(const Track* t, double from, double lo, double hi, float fade); void turnTo(Part_ p); Part_ wanted() const; void drawHud(); void drawMenu(); void lens(float x, float y, float w, float h, float much); void say(Say s, int degree = 0, float k = 1, float pan = 0, int count = 0) { snd_.say({s, degree, k, pan, count}); } void shake(float a, float b, float c) { if (set.rumble && shakes.size() < 16) shakes.push_back({a, b, c}); }
    bool playing() const { return screen == Screen::Play || held(); } bool held() const { return screen == Screen::Pause || ((screen == Screen::Settings || screen == Screen::Help || screen == Screen::Guide) && from_ == Screen::Pause); } int rank(int64_t v) const;

    Renderer& r_; Sound& snd_; std::string folder_; Sim sim_; Rules rules_; Stage stage_; Board board_; Bot bot_; Rng rng_{11}; double last_ = 0, now_ = 0; float dt_ = 0;
    int table_ = 0, shown_ = -1, how_ = 0, players_ = 1; Wait wait_ = Wait::No; bool demo_ = false; uint64_t seed_ = 1; float ready_ = 0, fade_ = 0, ease_ = 1, turn_ = 0; const Mesh* mesh_ = nullptr;
    // play
    bool pulling_ = false, stick_ = false, hands_[2]{}; float pull_ = 0, peak_ = 0, shot_ = 0, view_ = 9, tick_ = 0, tilt_ = 0, hud_ = 0, panel_ = 98, side_ = 0; int ticks_ = 0, launched_ = 0; double nudgeAt_ = -9; bool off_[kParts]{};
    // music
    const Track* track_ = nullptr; Route road_; double beat_ = 0, mainAt_ = -1; Pulse pulse_; Uni mu_{}; Part_ part_ = Part_::Menu; Roll roll_;
    // what is kept
    std::vector<uint8_t> saved_; Best best_[T_COUNT][3][5]{}; int goals_[T_COUNT]{}, before_ = 0; char name_[4] = "AAA"; int pos_ = 0; std::vector<int> ask_; int newRank_[Rules::kWho]{};
    // menus
    std::vector<Row> rows_; int at_ = 0, scroll_ = 0; Screen from_ = Screen::Menu; float open_ = 0, slide_ = 0, lens_[4]{}; int lensOn_ = -1; std::vector<Hit> hits_; double heldAt_ = 0; int heldKey_ = 0; float wheel_ = 0;
};

} // namespace sol
