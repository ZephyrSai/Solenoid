// Solenoid - the ink on each table. Where nothing is printed, the living layer under the glass shows through.
#pragma once
#include "mesh.hpp"
#include <CoreGraphics/CoreGraphics.h>
namespace sol { void ink(int which, const Table& t, CGContextRef c); }        // the context is in inches, y up, and starts at kArtX, kArtY
