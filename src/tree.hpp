// Solenoid - finds what the ball mirrors.
#pragma once
#include "mesh.hpp"

namespace sol {

// What the ball mirrors is found through a small tree of boxes. (The Mac's own ray tracing does it too, but holds on to a quarter of a gigabyte for as long as it is used; it is only asked while a table is made ready.)
struct Tree {
    std::vector<Box> box; const std::vector<Vert>& v; std::vector<uint32_t>& ix; std::vector<uint32_t> order; std::vector<simd_float3> lo, hi;
    Tree(const std::vector<Vert>& verts, std::vector<uint32_t>& index) : v(verts), ix(index) {
        const size_t n = ix.size() / 3; order.resize(n); lo.resize(n); hi.resize(n); for (size_t i = 0; i < n; ++i) { order[i] = (uint32_t)i; simd_float3 a{1e9f, 1e9f, 1e9f}, b = -a; for (int k = 0; k < 3; ++k) { const Vert& q = v[ix[i * 3 + (size_t)k]]; const simd_float3 p{q.x, q.y, q.z}; a = simd_min(a, p); b = simd_max(b, p); } lo[i] = a; hi[i] = b; }
        box.reserve(n); if (n) split(0, (uint32_t)n, 0); std::vector<uint32_t> o(ix.size()); for (size_t i = 0; i < n; ++i) for (size_t k = 0; k < 3; ++k) o[i * 3 + k] = ix[order[i] * 3 + k]; ix = std::move(o);
    }
    static float area(simd_float3 d) { return d.x * d.y + d.y * d.z + d.z * d.x; }
    void split(uint32_t from, uint32_t to, int deep) {
        simd_float3 a{1e9f, 1e9f, 1e9f}, b = -a, ma = a, mb = b; for (uint32_t i = from; i < to; ++i) { const uint32_t t = order[i]; a = simd_min(a, lo[t]); b = simd_max(b, hi[t]); const simd_float3 m = (lo[t] + hi[t]) * 0.5f; ma = simd_min(ma, m); mb = simd_max(mb, m); }
        const size_t me = box.size(); box.push_back({{a.x, a.y, a.z}, from, {b.x, b.y, b.z}, to - from}); const uint32_t n = to - from; if (n <= 3 || deep >= kDeep - 2) return;
        // Of a dozen places to cut along each side, the one that leaves the least to look through.
        constexpr int B = 12; int axis = -1, cut = 0; float best = area(b - a) * (float)n * (n > 8 ? 1e9f : 1.f); for (int x = 0; x < 3; ++x) { const float w = mb[x] - ma[x]; if (w < 1e-5f) continue; struct { simd_float3 a{1e9f, 1e9f, 1e9f}, b{-1e9f, -1e9f, -1e9f}; uint32_t n = 0; } bin[B]; for (uint32_t i = from; i < to; ++i) { const uint32_t t = order[i]; auto& q = bin[std::min(B - 1, (int)(((lo[t][x] + hi[t][x]) * 0.5f - ma[x]) / w * B))]; q.a = simd_min(q.a, lo[t]); q.b = simd_max(q.b, hi[t]); ++q.n; }
            float right[B]{}; { simd_float3 p{1e9f, 1e9f, 1e9f}, q = -p; uint32_t c = 0; for (int i = B - 1; i > 0; --i) { p = simd_min(p, bin[i].a); q = simd_max(q, bin[i].b); c += bin[i].n; right[i] = c ? area(q - p) * (float)c : 0; } } simd_float3 p{1e9f, 1e9f, 1e9f}, q = -p; uint32_t c = 0; for (int i = 0; i + 1 < B; ++i) { p = simd_min(p, bin[i].a); q = simd_max(q, bin[i].b); c += bin[i].n; if (!c || c == n) continue; const float cost = area(q - p) * (float)c + right[i + 1]; if (cost < best) { best = cost; axis = x; cut = i; } } }
        uint32_t mid; if (axis < 0) { if (n <= 8) return; mid = (from + to) / 2; } else { const float w = mb[axis] - ma[axis]; mid = (uint32_t)(std::partition(order.begin() + from, order.begin() + to, [&](uint32_t t) { return std::min(B - 1, (int)(((lo[t][axis] + hi[t][axis]) * 0.5f - ma[axis]) / w * B)) <= cut; }) - order.begin()); }
        split(from, mid, deep + 1); box[me].a = (uint32_t)box.size(); box[me].n = 0; split(mid, to, deep + 1);
    }
};

} // namespace sol
