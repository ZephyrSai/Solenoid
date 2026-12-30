// Solenoid - the three tables.
#pragma once
#include "build.hpp"
namespace sol {
enum { T_LEVIATHAN, T_TOTALITY, T_WATCH, T_COUNT };
Table leviathan(); Table totality(); Table watch(); const Table& table(int which);
}
