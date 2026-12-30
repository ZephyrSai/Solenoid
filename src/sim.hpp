// Solenoid - the machine itself: balls, flippers, and everything a ball can touch. Real sizes: inches, seconds, and one ball weighs one.
// Four thousand small steps a second, always the same ones, so a game can be saved in the middle of a shot. Nothing in here knows about scores.
#pragma once
#include "core.hpp"

namespace sol {

constexpr float kBall = 0.53125f, kStep = 1 / 4000.f, kWide = 20.25f, kLong = 42.f, kGrav = 386.1f;      // radius of a ball | table | one g
constexpr int kBalls = 8, kParts = 128, kFlips = 4;

enum class Mat : uint8_t { Steel, Wood, Rubber, Post, Plastic, Target, Dead };
enum class Kind : uint8_t { None, Wall, Sling, Bumper, Target, Drop, Lane, Spinner, Hole, Magnet, Gate, Disc, Body, Enter, Made, Fall, Drain, Flip, Clack, Land, Roll };
// size and power by kind. Sling, Bumper: how hard it kicks. Hole: radius, fastest ball it takes. Magnet: reach, pull. Disc: radius. Lane: half length, power 1 for a round one.
struct Part { Kind kind = Kind::None; V2 at, dir{0, 1}; float size = 0, power = 0; int layer = 0; float z = 0; std::string tag; V2 kick{0, -40}; };        // kick: how a hole lets a ball go
enum class Shape : uint8_t { Line, Arc, Dot };
struct Edge { Shape shape; Mat mat; uint8_t layer; int8_t oneWay; int16_t part; V2 a, b; float r, top; };      // Line: a to b. Arc: middle a, radius r, from angle b.x to b.y. Dot: middle a, radius r. oneWay: only stops a ball that moves against the part's dir
// next: the rail it hands the ball to. up: it ends on the raised floor
struct Strip {                                                                                                   // a ramp (a floor with two sides) or a rail (a line of wire a ball runs along)
    std::vector<V3> p; std::vector<float> s; float half = 1.1f; bool rail = false; int enter = -1, made = -1; float madeAt = 0.6f; int next = -1; int layer = 0; bool up = false; float total() const { return s.back(); }
    V3 at(float d, int* k = nullptr) const; V3 dir(float d) const; int find(float d) const;
};
struct FlipDef { V2 at; float len = 2.62f, r0 = 0.42f, r1 = 0.23f, rest = 0, up = 0; int button = 0, layer = 0; float power = 1; };       // angles as on paper, in radians
// For drawing only: walls, posts, printed inserts with a lamp under them, and plastics.
struct Line { std::vector<V2> p; Mat mat; float top; int layer; int look; };                         // look: 0 steel, 1 wood, 2 rubber, 3 the table's own colour, 4 not drawn
struct Post { V2 at; float r, top; int layer; int look; };
enum class Cut : uint8_t { Round, Arrow, Bar, Drop, Star, Ring, Square, Moon };
struct Lamp { V2 at; float size, turn; Cut cut; uint32_t col; std::string text; int layer = 0; std::string tag; };
struct Plate { std::vector<V2> p; float z; uint32_t col; int layer; };

struct Table {
    std::vector<Part> parts; std::vector<Edge> cols; std::vector<Strip> strips; std::vector<FlipDef> flips; std::vector<Line> lines; std::vector<Post> posts; std::vector<Lamp> lamps; std::vector<Plate> plates; V2 shooter{19.52f, 4.6f}; float floor1 = 2.7f, slope = 6.6f;
    int lamp(const std::string& tag) const { for (size_t i = 0; i < lamps.size(); ++i) if (lamps[i].tag == tag) return (int)i; return -1; }
    int find(const std::string& tag) const { for (size_t i = 0; i < parts.size(); ++i) if (parts[i].tag == tag) return (int)i; return -1; }
    void index(); std::vector<int16_t> cell[2][21 * 44]; std::vector<int16_t> lanes, holes, pulls; int width = 21, height = 44;
};

struct Ev { Kind kind; int16_t part; int8_t ball; Mat mat; float v; V2 at; };
enum class At : uint8_t { Gone, Field, Strip, Rail, Held };
struct Ball { At where = At::Gone; uint8_t layer = 0; int16_t on = -1, skip = -1, last = -1; V2 p, v; float z = 0, vz = 0, spin = 0, s = 0, rest = 0, quiet = 0; uint32_t in = 0; uint32_t id = 0; };        // in: which lanes it is on now; skip: the hole that has just let it go
struct Flip { float a = 0, w = 0, coil = 0; bool on = false; };
struct Turn { float a = 0, w = 0; };

class Sim {
public:
    void open(const Table& t); void run(float seconds);        // seconds are counted in whole steps; what is left over waits
    std::vector<Ev> events; const Table* table = nullptr;
    // Everything below changes while playing and is saved as it is.
    struct State {
        Ball ball[kBalls]; Flip flip[kFlips]; uint8_t off[kParts]; Turn turn[kParts]; float cool[kParts], pull[kParts]; V2 push, shove, shoveV; float left = 0, plunge = 0; uint32_t made = 0; double time = 0; bool dead = false;
    } s;
    Ball* add(V2 at, V2 v = {}); int count() const; int free() const;      // balls in play | those not held anywhere
    void eject(int ball, V2 v, float vz = 0); void toRail(int ball, int strip, float speed); void nudge(V2 way); void button(int which, bool on); bool inShooter(int* ball = nullptr) const; void launch(float strength);
    float flipAngle(int i) const { const FlipDef& f = table->flips[(size_t)i]; return f.rest + (f.up > f.rest ? 1 : -1) * s.flip[i].a; }
    static float span(const FlipDef& f) { return std::abs(f.up - f.rest); }
private:
    void step(); void flips(); void field(Ball& b, int i); void strip(Ball& b, int i); void rail(Ball& b, int i); bool touch(Ball& b, int i); void hit(Ball& b, int i, V2 n, V2 surface, Mat m, int part, float inv, float* j); void say(Kind k, int part, int ball, float v, V2 at, Mat m = Mat::Steel); void clacks();
    float gx_ = 0;
};

} // namespace sol
