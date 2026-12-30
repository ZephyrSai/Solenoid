// The few pieces of Apple's vector types that the game uses, for any compiler that is Clang.
#pragma once
typedef float simd_float2 __attribute__((ext_vector_type(2))); typedef float simd_float3 __attribute__((ext_vector_type(3))); typedef float simd_float4 __attribute__((ext_vector_type(4)));
struct simd_float4x4 { simd_float4 columns[4]; };
inline simd_float4 simd_make_float4(float x, float y, float z, float w) { return {x, y, z, w}; }
inline simd_float4x4 simd_mul(simd_float4x4 a, simd_float4x4 b) { simd_float4x4 o; for (int i = 0; i < 4; ++i) { const simd_float4 c = b.columns[i]; o.columns[i] = a.columns[0] * c.x + a.columns[1] * c.y + a.columns[2] * c.z + a.columns[3] * c.w; } return o; }
inline simd_float3 simd_min(simd_float3 a, simd_float3 b) { return {a.x < b.x ? a.x : b.x, a.y < b.y ? a.y : b.y, a.z < b.z ? a.z : b.z}; }
inline simd_float3 simd_max(simd_float3 a, simd_float3 b) { return {a.x > b.x ? a.x : b.x, a.y > b.y ? a.y : b.y, a.z > b.z ? a.z : b.z}; }
