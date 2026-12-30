// Measures flashing. The bot plays every table at its liveliest without sound; each frame is looked at on a coarse grid, and it counts how often each part of the
// picture swings between lighter and darker by a tenth of full brightness or more (the measure of the web's accessibility rules: more than three flashes, which is
// six swings, in a second over a quarter of any 10-degree view is too many).
// usage: flash <metallib> <music dir> <scratch dir> <table> <f|c>   (f: full light, c: calm)
#import <Metal/Metal.h>
#include "../src/game.hpp"
#include <cstdio>
#include <deque>
#include <unistd.h>
using namespace sol;
constexpr int W = 480, H = 304, GX = 30, GY = 19;
struct Spot { float ref = -1; int dir = 0; bool pure = false; std::deque<double> turns; };        // the last peak or dip, and when each swing happened
struct Meter {
    Spot lum[GX * GY], red[GX * GY]; int worst = 0, worstRed = 0; float jump = 0, last = -1, lo = 9, hi = 0; double at = 0, sum = 0; int n = 0;
    // Light: a tenth of full brightness. Red: a sixteenth of the most red there can be, when at least one of the two is a pure red.
    static void feed(Spot& c, float v, double t, bool red, bool pure = false) {
        if (c.ref < 0) { c.ref = v; c.pure = pure; return; }
        if (c.dir >= 0 && v > c.ref) { c.ref = v; c.pure = pure; if (!c.dir) c.dir = 1; } else if (c.dir <= 0 && v < c.ref) { c.ref = v; c.pure = pure; if (!c.dir) c.dir = -1; }
        else if (std::abs(v - c.ref) >= (red ? 0.0625f : 0.1f) && (red || std::min(v, c.ref) < 0.8f)) { c.dir = v > c.ref ? 1 : -1; if (!red || pure || c.pure) c.turns.push_back(t); c.ref = v; c.pure = pure; }
        while (!c.turns.empty() && t - c.turns.front() > 1) c.turns.pop_front();
    }
    int over(const Spot* g) { int best = 0; for (int oy = 0; oy + 9 <= GY; oy += 2) for (int ox = 0; ox + 13 <= GX; ox += 2) { std::vector<int> n; for (int y = 0; y < 9; ++y) for (int x = 0; x < 13; ++x) n.push_back((int)g[(oy + y) * GX + ox + x].turns.size()); std::nth_element(n.begin(), n.begin() + (long)n.size() / 4, n.end(), std::greater<int>()); best = std::max(best, n[n.size() / 4]); } return best; }      // swings in a second that at least a quarter of some view goes through
    void frame(const uint8_t* p, double t) {
        float mean = 0; for (int gy = 0; gy < GY; ++gy) for (int gx = 0; gx < GX; ++gx) { float r = 0, g = 0, b = 0; for (int y = 0; y < 16; y += 2) for (int x = 0; x < 16; x += 2) { const uint8_t* q = p + ((gy * 16 + y) * W + gx * 16 + x) * 4; r += lin(q[2] / 255.f); g += lin(q[1] / 255.f); b += lin(q[0] / 255.f); } r /= 64; g /= 64; b /= 64; const float l = 0.2126f * r + 0.7152f * g + 0.0722f * b; mean += l; feed(lum[gy * GX + gx], l, t, false); feed(red[gy * GX + gx], std::clamp(r - g - b, 0.f, 1.f), t, true, r / std::max(1e-3f, r + g + b) >= 0.8f); }
        mean /= GX * GY; if (last >= 0) jump = std::max(jump, std::abs(mean - last)); last = mean; lo = std::min(lo, mean); hi = std::max(hi, mean); sum += mean; ++this->n; const int n = over(lum), m = over(red); if (n > worst) worst = n, at = t; worstRed = std::max(worstRed, m);
    }
};
int main(int argc, char** argv) { @autoreleasepool {
    if (argc < 6) return 2; id<MTLDevice> dev = MTLCreateSystemDefaultDevice(); MTLTextureDescriptor* d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm width:W height:H mipmapped:NO]; d.usage = MTLTextureUsageRenderTarget; d.storageMode = MTLStorageModeShared; id<MTLTexture> tex = [dev newTextureWithDescriptor:d]; std::vector<uint8_t> px((size_t)(W * H * 4)); int bad = 0;
    const int w = atoi(argv[4]); const bool calm = argv[5][0] == 'c'; const std::string dir = std::string(argv[3]) + "/flash" + argv[4] + argv[5]; [NSFileManager.defaultManager createDirectoryAtPath:@(dir.c_str()) withIntermediateDirectories:YES attributes:nil error:nil]; FILE* f = fopen((dir + "/settings.txt").c_str(), "w"); fputs("welcomed 1\n", f); fclose(f); remove((dir + "/game.bin").c_str());
    auto r = Renderer::make((__bridge void*)dev, argv[1]); Silent quiet(argv[2]); r->configure(W, H, false, 1, Settings{}); Game g(*r, quiet, dir); Game::calm(g.set, calm); g.set.difficulty = 0; g.autoplay = true; double t = 100; Meter m; std::string parts; Rules& R = g.rules();
    auto step = [&](bool look) { @autoreleasepool { t += 1 / 60.0; g.update(t); if (!look) return; g.draw(); r->draw(nullptr, (__bridge void*)tex); [tex getBytes:px.data() bytesPerRow:W * 4 fromRegion:MTLRegionMake2D(0, 0, W, H) mipmapLevel:0]; m.frame(px.data(), t); } };
    auto run = [&](const char* name, double s) { m.worst = m.worstRed = 0; m.sum = m.n = 0; for (int i = 0; i < (int)(s * 60); ++i) step(true); char b[80]; snprintf(b, sizeof b, "  %s %d%s", getenv("LIGHT") ? (std::string(name) + " (light " + std::to_string(m.sum / m.n).substr(0, 6) + ")").c_str() : name, m.worst, m.worstRed > 1 ? (" (red " + std::to_string(m.worstRed) + ")").c_str() : ""); parts += b; if (m.worst > 6 || m.worstRed > 6) ++bad; };
    auto until = [&](const std::function<bool()>& ok, double s) { for (double k = 0; k < s && !ok(); k += 1 / 60.0) step(false); return ok(); };
    g.start(w, How::Practice, 1, 21); for (int i = 0; i < 900 && g.waiting(); ++i) { usleep(3000); step(false); } auto live = [&] { return R.s.phase == Rules::Phase::Live; }; if (getenv("DUMP")) { for (int i = 0; i < 200; ++i) step(true); FILE* o = fopen(getenv("DUMP"), "wb"); fwrite(px.data(), 1, px.size(), o); fclose(o); return 0; } until(live, 12);
    run("play", 10); until([&] { R.me().modeLit = true; return R.s.mode >= 0; }, 200); run("mode", 9); until([&] { R.me().lockLit = true; R.me().locks = 2; return R.s.multi == 1; }, 200); run("multiball", 14);
    // the loudest moments, one on top of another, faster than play could ever bring them
    for (int k = 0; k < 6; ++k) { R.cues.push_back({k % 3 == 2 ? Do::Super : Do::Jackpot, 1, 0, {9, 20 + k * 2.f}}); m.worst = std::max(m.worst, 0); const int had = m.worst, red = m.worstRed; for (int i = 0; i < 50; ++i) step(true); m.worst = std::max(m.worst, had); m.worstRed = std::max(m.worstRed, red); } { char b[80]; snprintf(b, sizeof b, "  six jackpots in a row %d", m.worst); parts += b; if (m.worst > 6 || m.worstRed > 6) ++bad; }
    until([&] { R.s.multi = R.s.multi == 1 ? 0 : R.s.multi; R.me().wizardLit = true; return R.s.multi == 2; }, 200); run("wizard", 16); R.cues.push_back({Do::WizardWon, 1, 0, {9, 20}}); run("won", 5); R.cues.push_back({Do::Tilt, 1, 0, {9, 20}}); run("tilt", 3);
    printf("%-19s %s  swings in a second:%s   |  most change in one frame %.3f, average light %.3f to %.3f\n", theme(w).name, calm ? "calm" : "full", parts.c_str(), m.jump, m.lo, m.hi); if (bad) printf("   %d parts flash too often\n", bad); return bad ? 1 : 0; } }
