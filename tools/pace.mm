// How long whole frames take at full size, without a window: thinking, drawing and the graphics card one after another, which is slower than the game, where they overlap.
// usage: pace <metallib> <music dir> <scratch dir> <table> <width> <height>
#import <Metal/Metal.h>
#include "../src/game.hpp"
#include <cstdio>
#include <mach/mach.h>
#include <unistd.h>
using namespace sol;
static double mb() { task_vm_info_data_t i; mach_msg_type_number_t n = TASK_VM_INFO_COUNT; task_info(mach_task_self(), TASK_VM_INFO, (task_info_t)&i, &n); return (double)i.phys_footprint / 1048576; }
int main(int argc, char** argv) { @autoreleasepool {
    if (argc < 7) return 2; const size_t frames = getenv("FRAMES") ? (size_t)atoi(getenv("FRAMES")) : 1500; const int w = atoi(argv[4]), W = atoi(argv[5]), H = atoi(argv[6]); id<MTLDevice> dev = MTLCreateSystemDefaultDevice(); MTLTextureDescriptor* d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA16Float width:(NSUInteger)W height:(NSUInteger)H mipmapped:NO]; d.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead; d.storageMode = MTLStorageModePrivate; id<MTLTexture> tex = [dev newTextureWithDescriptor:d];
    const std::string dir = std::string(argv[3]) + "/pace" + argv[4]; [NSFileManager.defaultManager createDirectoryAtPath:@(dir.c_str()) withIntermediateDirectories:YES attributes:nil error:nil]; FILE* f = fopen((dir + "/settings.txt").c_str(), "w"); fputs("welcomed 1\n", f); if (const char* e = getenv("SET")) fprintf(f, "%s\n", e); fclose(f); remove((dir + "/game.bin").c_str());
    auto r = Renderer::make((__bridge void*)dev, argv[1]); Silent quiet(argv[2]); r->configure(W, H, true, 2, Settings{}); Game g(*r, quiet, dir); g.autoplay = true; double t = 100; g.start(w, How::Practice, 1, 21); for (int i = 0; i < 900 && g.waiting(); ++i) @autoreleasepool { usleep(3000); g.update(t += 1 / 60.0); }
    printf("  memory: table out %.0f", mb()); Rules& R = g.rules(); for (int i = 0; i < 24000 && R.s.multi != 1; ++i) @autoreleasepool { R.me().lockLit = true; R.me().locks = 2; g.update(t += 1 / 120.0); }
    std::vector<double> think, all; printf(", multiball %.0f", mb()); for (size_t i = 0; i < frames; ++i) @autoreleasepool { if (i < 3 || i == 10 || i % 1500 == 0) printf(", %zu frames %.0f", i, mb()); const double a = CFAbsoluteTimeGetCurrent(); g.update(t += 1 / 120.0); g.draw(); const double b = CFAbsoluteTimeGetCurrent(); r->draw(nullptr, (__bridge void*)tex); think.push_back((b - a) * 1000); all.push_back((CFAbsoluteTimeGetCurrent() - a) * 1000); }
    std::sort(think.begin(), think.end()); std::sort(all.begin(), all.end()); printf("\n%-19s %dx%d  thinking %.2f ms (one in a hundred %.2f)   whole frame %.2f ms (one in a hundred %.2f, worst %.2f)   memory %.0f MB, of it graphics %.0f\n", theme(w).name, W, H, think[frames / 2], think[frames * 99 / 100], all[frames / 2], all[frames * 99 / 100], all.back(), mb(), (double)dev.currentAllocatedSize / 1048576); return 0; } }
