// Solenoid for the browser - what the page is told, so that it can put the words up.
#pragma once
#include "game.hpp"
namespace sol { struct Page { static void again(); static std::string menu(const Game& g), hud(const Game& g); static void pick(Game& g, int row, int way), aim(Game& g, int row), drag(Game& g, float v), letter(Game& g, int i, int way), done(Game& g); static void about(const Game& g, float* to); }; extern Game* G; }
