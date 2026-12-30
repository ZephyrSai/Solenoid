// Solenoid - the tall letters of the dot display, drawn by the Mac from one of its own faces. (The browser version is given them as small pictures.)
#include "board.hpp"
#import <CoreText/CoreText.h>

namespace sol {

Board::Board() { const CFStringRef n[4] = {CFSTR("DINCondensed-Bold"), CFSTR("DINCondensed-Bold"), CFSTR("DINCondensed-Bold"), CFSTR("DINCondensed-Bold")}; const CGFloat px[4] = {34, 27, 21, 16}; for (int i = 0; i < 4; ++i) font_[i] = (void*)CTFontCreateWithName(n[i], px[i], nullptr); }
Board::~Board() { for (void* f : font_) if (f) CFRelease((CTFontRef)f); }

const Board::Shape& Board::shape(int size, char ch) {
    const int k = size << 8 | (uint8_t)ch; auto it = shapes_.find(k); if (it != shapes_.end()) return it->second; Shape o; CTFontRef f = (CTFontRef)font_[size]; UniChar u = (UniChar)(uint8_t)ch; CGGlyph g = 0; CTFontGetGlyphsForCharacters(f, &u, &g, 1); CGRect r; CTFontGetBoundingRectsForGlyphs(f, kCTFontOrientationHorizontal, &g, &r, 1); CGSize ad; CTFontGetAdvancesForGlyphs(f, kCTFontOrientationHorizontal, &g, &ad, 1); o.adv = (float)std::round(ad.width) + 1;
    if (r.size.width > 0) { o.x = (int)std::floor(r.origin.x); o.y = (int)std::floor(r.origin.y); o.w = (int)std::ceil(r.origin.x + r.size.width) + 1 - o.x; o.h = (int)std::ceil(r.origin.y + r.size.height) + 1 - o.y; o.a.assign((size_t)(o.w * o.h), 0); CGColorSpaceRef gs = CGColorSpaceCreateDeviceGray(); CGContextRef c = CGBitmapContextCreate(o.a.data(), (size_t)o.w, (size_t)o.h, 8, (size_t)o.w, gs, (CGBitmapInfo)kCGImageAlphaNone); CGContextSetGrayFillColor(c, 1, 1); CGPoint at{(CGFloat)-o.x, (CGFloat)-o.y}; CTFontDrawGlyphs(f, &g, &at, 1, c); CGContextRelease(c); CGColorSpaceRelease(gs); } return shapes_[k] = std::move(o);
}

} // namespace sol
