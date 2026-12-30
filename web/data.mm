// Works out what the browser version is given ready made: the ink and the bulbs' light of each table as one picture, the light on every
// corner of its shapes, the tall letters of the dot display, and what is heard in each song. Nothing is played.   data <folder>
#import <ImageIO/ImageIO.h>
#include "../src/render.mm"
#include "../src/board.hpp"
#include "../src/tracks.hpp"
#include <cstdio>
using namespace sol;
static void save(const std::string& f, const void* d, size_t n) { FILE* o = fopen(f.c_str(), "wb"); fwrite(d, 1, n, o); fclose(o); }
int main(int, char** a) { @autoreleasepool {
    const std::string to = a[1]; id<MTLDevice> d = MTLCreateSystemDefaultDevice(); id<MTLCommandQueue> q = [d newCommandQueue]; MetalRenderer R; if (!R.init(d, ".build/app/default.metallib")) return 1; const char* names[] = {"leviathan", "totality", "watch"};
    for (int w = 0; w < T_COUNT; ++w) @autoreleasepool {
        auto s = R.prepare(w); const Mesh plain = shape(w, table(w)); const size_t nv = s->v.length / sizeof(Vert); const Vert* v = (const Vert*)s->v.contents; std::vector<uint8_t> gi(nv * 4), all; for (size_t i = 0; i < nv; ++i) std::memcpy(&gi[i * 4], v[i].gi, 4); save(to + "/" + names[w] + ".gi", gi.data(), gi.size()); save(to + "/" + names[w] + ".verts", plain.v.data(), plain.v.size() * sizeof(Vert));
        const size_t W = 1458, H = 3197, LW = 608, LH = 1332, high = H + 2 * LH; std::vector<uint8_t> ink4(W * H * 4), sheet(W * high * 4, 0); MetalRenderer::painted(w, table(w), ink4.data(), W, H, W * 4, 72); for (size_t i = 3; i < sheet.size(); i += 4) sheet[i] = 255;
        for (size_t y = 0; y < H; ++y) for (size_t x = 0; x < W; ++x) for (int k = 0; k < 3; ++k) sheet[(y * W + x) * 4 + (size_t)k] = ink4[(y * W + x) * 4 + (size_t)k];        // the ink
        for (size_t y = 0; y < H / 2; ++y) for (size_t x = 0; x < W / 2; ++x) { int n = 0; for (size_t j = 0; j < 4; ++j) n += ink4[((y * 2 + j / 2) * W + x * 2 + j % 2) * 4 + 3]; for (int k = 0; k < 3; ++k) sheet[((H + y) * W + x) * 4 + (size_t)k] = (uint8_t)((n + 2) / 4); }        // where it is clear, at half the size
        id<MTLBuffer> b = [d newBufferWithLength:LW * LH * 4 options:MTLResourceStorageModeShared]; id<MTLCommandBuffer> cb = [q commandBuffer]; auto e = [cb blitCommandEncoder]; [e copyFromTexture:s->light sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0, 0, 0) sourceSize:MTLSizeMake(LW, LH, 1) toBuffer:b destinationOffset:0 destinationBytesPerRow:LW * 4 destinationBytesPerImage:LW * LH * 4]; [e endEncoding]; [cb commit]; [cb waitUntilCompleted];
        const uint8_t* l = (const uint8_t*)b.contents; for (size_t y = 0; y < LH; ++y) for (size_t x = 0; x < LW; ++x) { const uint8_t* p = l + (y * LW + x) * 4; uint8_t *c = &sheet[((H + y) * W + 850 + x) * 4], *o = &sheet[((H + LH + y) * W + 850 + x) * 4]; c[2] = p[0]; c[1] = p[1]; c[0] = p[2]; o[0] = o[1] = o[2] = p[3]; }        // the bulbs low, middle and high, and below them the open sky
        CGColorSpaceRef cs = CGColorSpaceCreateWithName(kCGColorSpaceSRGB); CGContextRef c = CGBitmapContextCreate(sheet.data(), W, high, 8, W * 4, cs, (CGBitmapInfo)kCGImageAlphaNoneSkipFirst | kCGBitmapByteOrder32Little); CGImageRef im = CGBitmapContextCreateImage(c); CGImageDestinationRef ds = CGImageDestinationCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:@((to + "/" + names[w] + ".png").c_str())], CFSTR("public.png"), 1, nullptr); CGImageDestinationAddImage(ds, im, nullptr); CGImageDestinationFinalize(ds); CFRelease(ds); CGImageRelease(im); CGContextRelease(c); CGColorSpaceRelease(cs);
        printf("%s: %zu corners, %lu + %lu + %lu numbers\n", names[w], nv, (unsigned long)s->solid, (unsigned long)s->moving, (unsigned long)s->clear);
    }
    { std::vector<uint8_t> o; Board b; for (int z = 0; z < 4; ++z) for (int ch = 32; ch < 96; ++ch) { const Board::Shape& s = b.shape(z, (char)ch); o.push_back((uint8_t)s.w); o.push_back((uint8_t)s.h); o.push_back((uint8_t)(int8_t)s.x); o.push_back((uint8_t)(int8_t)s.y); o.push_back((uint8_t)s.adv); o.insert(o.end(), s.a.begin(), s.a.end()); } save(to + "/letters.bin", o.data(), o.size()); printf("letters: %zu bytes\n", o.size()); }
    for (const Track& t : tracks()) { Samples s; if (!readTrack("res/music" + t.file(), s)) return 1; const Heard h = listen(s, t); std::vector<uint8_t> o; for (uint32_t n : {(uint32_t)h.curves.size(), (uint32_t)h.bands.size(), (uint32_t)h.chords.size()}) o.insert(o.end(), (uint8_t*)&n, (uint8_t*)&n + 4); o.insert(o.end(), h.curves.begin(), h.curves.end()); o.insert(o.end(), h.bands.begin(), h.bands.end()); for (auto& c : h.chords) o.insert(o.end(), c.begin(), c.end()); save(to + "/" + t.id + ".ears", o.data(), o.size()); }
    return 0;
} }
