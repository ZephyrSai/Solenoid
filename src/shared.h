// Solenoid - what the game hands to the graphics card. Read by both the C++ and the Metal side.
#pragma once
#include <simd/simd.h>

enum { M_PAINT, M_STEEL, M_WOOD, M_RUBBER, M_LIT, M_CAP, M_SKIN, M_SUN, M_BRASS, M_PRINT, M_DIAL, M_EYE, M_HOLE, M_CLEAR, M_EDGE, M_MOON, M_SATIN, M_GEM };
enum { C_PLANKTON, C_WHALE, C_JELLY, C_STARS, C_DUST, C_SHOAL, C_RING, C_FORM, C_MOTES };
enum { P_SPARKS, P_SHELL, P_POP, P_RAIN, P_DRAIN, P_TRAIL };

// What is heard in the song, now and a moment ago, so that a beat can travel through a world: sixteen bands from the deepest to the highest,
// then bass hits, drum hits and the melody. One row for every twentieth of a second.
enum { kBands = 16, S_BASS = 16, S_DRUM, S_TUNE, S_ALL, kPast = 40 };
#ifdef __METAL_VERSION__
typedef half Small;
#elif defined(__wasm__)
typedef float Small;
#else
typedef __fp16 Small;
#endif

struct Vert { float x, y, z; signed char nx, ny, nz; unsigned char mat; unsigned char r, g, b, a; unsigned char gi[4]; unsigned short piece, extra; };        // a: how smooth, or whatever the material needs
struct Box { float lo[3]; unsigned a; float hi[3]; unsigned n; };        // a: the other half of what is in it (the first half comes next), or, if n is not 0, the first of n triangles
enum { kDeep = 30 };
struct Piece { simd_float4 turn, at, glow; };           // rotation | place and size | colour and strength of its own light
struct LampQ { simd_float4 at, col, own; };             // place, size and turn | light it gives now and its shape | its colour when dark, and how high it lies
struct Flash { simd_float4 at, col; };                  // place and reach | light
struct Uni {
    simd_float4x4 vp, skyVp; simd_float4 eye, right, up, fwd, skyEye;
    simd_float2 res; float time, dt;
    float aspect, tanHalf, act, body;
    float pulse, bass, drum, lead;
    float beat, flow, live, burst;
    float kick, split, fold, glow;
    float mirror, peak, dim, still;
    float wake, heat, clock, hour;                      // how far the wizard is (0 to 1) | how hot the play is | seconds and hours on the dial
    float pull, spin, shade, bend;                      // the magnet | the disc | shadows under what moves | how far the picture bends
    simd_float4 hue, hue2, deep, frame;
    simd_float4 gi[4];                                  // light of the bulbs low, middle and high on the table, and from above
    simd_float4 balls[8]; simd_float4 batA[4], batB[4]; // flippers as tapered rods: end and radius
    simd_float4 holes[4]; Flash flash[6]; simd_float4 ripples[8];
    simd_float4 pan;                                    // where the backdrop has moved to
    int table, nBalls, nBats, nHoles, nFlash, nRipples, tall, pad;
    Small song[kPast][20];
};
struct Burst { simd_float4 at, col, move; };            // place and age | colour and strength | drift x, y, kind, seed
struct Crowd { int kind, side; float amount, n; simd_float4 p; };
struct Pane { simd_float4 at, how; };                   // middle and half size in pixels | corner, how much, kind (0 a sheet, 1 a lens on a sheet, 2 plain shade, 3 the dot display), pixels to a point
struct Bake { int bulbs, samples, sky, seed; float x0, y0, perInch, pad; };
