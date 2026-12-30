// Draws the app icon: a steel ball above two flippers, with a ring of lamps behind it.
#import <AppKit/AppKit.h>
#include <cmath>
#include <vector>

int main(int, char** argv) { @autoreleasepool {
    NSString* dir = @(argv[1]);
    [NSFileManager.defaultManager createDirectoryAtPath:dir withIntermediateDirectories:YES attributes:nil error:nil];
    const int sizes[][2] = {{16, 1}, {16, 2}, {32, 1}, {32, 2}, {128, 1}, {128, 2}, {256, 1}, {256, 2}, {512, 1}, {512, 2}};
    for (auto& z : sizes) {
        const int px = z[0] * z[1];
        CGColorSpaceRef cs = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        CGContextRef c = CGBitmapContextCreate(nullptr, (size_t)px, (size_t)px, 8, 0, cs, (CGBitmapInfo)kCGImageAlphaPremultipliedLast);
        CGContextScaleCTM(c, px / 1024.0, px / 1024.0);
        auto col = [&](double r, double g, double b, double a) { CGFloat v[4] = {r, g, b, a}; return CGColorCreate(cs, v); };
        auto grad = [&](std::vector<CGColorRef> v, std::vector<CGFloat> at) { return CGGradientCreateWithColors(cs, CFArrayCreate(nullptr, (const void**)v.data(), (CFIndex)v.size(), &kCFTypeArrayCallBacks), at.data()); };
        const CGGradientDrawingOptions both = kCGGradientDrawsBeforeStartLocation | kCGGradientDrawsAfterEndLocation;
        CGContextAddPath(c, CGPathCreateWithRoundedRect(CGRectMake(100, 100, 824, 824), 186, 186, nullptr));
        CGContextClip(c);
        CGContextDrawRadialGradient(c, grad({col(0.03, 0.27, 0.35, 1), col(0.014, 0.085, 0.14, 1), col(0.005, 0.016, 0.038, 1)}, {0, 0.55, 1}), CGPointMake(512, 600), 0, CGPointMake(512, 600), 640, kCGGradientDrawsAfterEndLocation);

        // rays, two rings and lamps between them, like a playfield seen from above
        for (int i = 0; i < 24; i += 2) {
            const double a0 = (i - 0.5) * M_PI / 12, a1 = (i + 0.5) * M_PI / 12;
            CGContextMoveToPoint(c, 512, 600);
            CGContextAddLineToPoint(c, 512 + 900 * cos(a0), 600 + 900 * sin(a0));
            CGContextAddLineToPoint(c, 512 + 900 * cos(a1), 600 + 900 * sin(a1));
            CGContextClosePath(c); CGContextSetFillColorWithColor(c, col(0.16, 0.75, 0.86, 0.085)); CGContextFillPath(c);
        }
        CGContextSetLineWidth(c, 10); CGContextSetStrokeColorWithColor(c, col(1.0, 0.72, 0.36, 0.95)); CGContextStrokeEllipseInRect(c, CGRectMake(220, 308, 584, 584));
        CGContextSetLineWidth(c, 4); CGContextSetStrokeColorWithColor(c, col(1.0, 0.72, 0.36, 0.55)); CGContextStrokeEllipseInRect(c, CGRectMake(286, 374, 452, 452));
        for (int i = 0; i < 12; ++i) {
            const double a = i * M_PI / 6 + M_PI / 12, x = 512 + 259 * cos(a), y = 600 + 259 * sin(a); const bool on = i % 3 != 1;
            CGContextDrawRadialGradient(c, grad({col(1, 0.62, 0.22, on ? 0.75 : 0.1), col(1, 0.5, 0.2, 0)}, {0, 1}), CGPointMake(x, y), 4, CGPointMake(x, y), 62, 0);
            CGContextSetFillColorWithColor(c, on ? col(1, 0.90, 0.66, 1) : col(0.36, 0.26, 0.18, 1)); CGContextFillEllipseInRect(c, CGRectMake(x - 17, y - 17, 34, 34));
        }

        // flippers: a red rubber edge with a pale top
        auto bat = [&](double x0, double y0, double x1, double y1, double r0, double r1, double lift, bool top) {
            const double dx = x1 - x0, dy = y1 - y0, l = hypot(dx, dy), a = atan2(dy, dx), k = acos((r0 - r1) / l);
            CGMutablePathRef p = CGPathCreateMutable();
            CGPathAddArc(p, nullptr, x0, y0 + lift, r0, a + k, a - k + 2 * M_PI, false);
            CGPathAddArc(p, nullptr, x1, y1 + lift, r1, a - k, a + k, false);
            CGPathCloseSubpath(p);
            CGContextSaveGState(c); CGContextAddPath(c, p); CGContextClip(c);
            CGContextDrawLinearGradient(c, top ? grad({col(1, 1, 1, 1), col(0.70, 0.79, 0.86, 1)}, {0, 1}) : grad({col(1.0, 0.48, 0.24, 1), col(0.72, 0.16, 0.08, 1)}, {0, 1}), CGPointMake(512, y0 + r0 + lift), CGPointMake(512, y1 - r1 + lift), both);
            CGContextRestoreGState(c);
            if (top) { CGContextSetFillColorWithColor(c, col(0.10, 0.20, 0.26, 1)); CGContextFillEllipseInRect(c, CGRectMake(x0 - 17, y0 + lift - 17, 34, 34)); }
            CGPathRelease(p);
        };
        for (int pass = 0; pass < 2; ++pass) for (int s : {-1, 1}) bat(512 + s * 288, 344, 512 + s * 74, 222, pass ? 56 : 62, pass ? 30 : 36, pass ? 20 : 0, pass);

        // the ball: sky above, table below, and the lamps' ring bent across it
        const double bx = 512, by = 600, R = 172;
        CGContextDrawRadialGradient(c, grad({col(0, 0, 0, 0.6), col(0, 0, 0, 0)}, {0, 1}), CGPointMake(bx + 10, by - 44), R * 0.8, CGPointMake(bx + 10, by - 44), R * 1.28, 0);
        CGContextSaveGState(c); CGContextAddEllipseInRect(c, CGRectMake(bx - R, by - R, 2 * R, 2 * R)); CGContextClip(c);
        CGContextDrawLinearGradient(c, grad({col(0.93, 0.97, 1, 1), col(0.55, 0.68, 0.76, 1), col(0.05, 0.10, 0.15, 1), col(0.10, 0.34, 0.42, 1), col(0.62, 0.86, 0.90, 1)}, {0, 0.36, 0.52, 0.74, 1}), CGPointMake(bx, by + R), CGPointMake(bx, by - R), 0);
        CGContextSetStrokeColorWithColor(c, col(1, 0.62, 0.30, 0.85)); CGContextSetLineWidth(c, 15); CGContextStrokeEllipseInRect(c, CGRectMake(bx - R * 0.80, by - R * 1.02, R * 1.6, R * 0.86));
        CGContextDrawRadialGradient(c, grad({col(0, 0, 0, 0), col(0.0, 0.02, 0.05, 0.75)}, {0, 1}), CGPointMake(bx, by), R * 0.62, CGPointMake(bx, by), R * 1.02, 0);
        CGContextDrawRadialGradient(c, grad({col(1, 1, 1, 1), col(1, 1, 1, 0)}, {0, 1}), CGPointMake(bx - 62, by + 76), 10, CGPointMake(bx - 62, by + 76), 74, kCGGradientDrawsBeforeStartLocation);
        CGContextRestoreGState(c);
        CGContextSetStrokeColorWithColor(c, col(0.75, 0.93, 1, 0.5)); CGContextSetLineWidth(c, 4); CGContextStrokeEllipseInRect(c, CGRectMake(bx - R, by - R, 2 * R, 2 * R));

        NSBitmapImageRep* r = [[NSBitmapImageRep alloc] initWithCGImage:CGBitmapContextCreateImage(c)];
        NSString* n = z[1] == 1 ? [NSString stringWithFormat:@"icon_%dx%d.png", z[0], z[0]] : [NSString stringWithFormat:@"icon_%dx%d@2x.png", z[0], z[0]];
        [[r representationUsingType:NSBitmapImageFileTypePNG properties:@{}] writeToFile:[dir stringByAppendingPathComponent:n] atomically:YES];
    }
} return 0; }
