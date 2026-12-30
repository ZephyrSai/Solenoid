// Solenoid - the shapes of a table: made from the same numbers the ball touches, plus the toys that only look.
#pragma once
#include "tables.hpp"
#include "shared.h"

namespace sol {

constexpr float kArtX = 0, kArtY = -2.4f, kArtW = 20.25f, kArtH = 44.4f;        // the part of the table that is printed
enum class Move : uint8_t { Still, Bat, Ring, Cap, Lean, Sink, Spin, Disc, Plunger, Head, Jaw, Eye, Limb, Sun, Moon, Planet, Gear, Balance, Edge, Bulb, Cup, Lift };
struct Mover { Move what = Move::Still; int part = -1; V3 at; V3 axis{0, 0, 1}; float a = 0, b = 0; };
struct Bulb { V3 at; int zone; float power; };
struct Mesh { std::vector<Vert> v; std::vector<uint32_t> solid, moving, clear; std::vector<Mover> movers; std::vector<Bulb> bulbs; std::vector<std::array<float, 3>> holes; };
Mesh shape(int which, const Table& t);
std::vector<V2> outline(float out);                     // round the table, that much outside the walls

} // namespace sol
