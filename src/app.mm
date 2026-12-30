// Solenoid - the Mac side: the window, the display's clock, keys, mouse and controllers.
#import <AppKit/AppKit.h>
#import <Metal/Metal.h>
#import <QuartzCore/QuartzCore.h>
#import "pad.hpp"
#include "audio.hpp"
#include "game.hpp"
#include <mach/mach.h>
using namespace sol;

struct Args { bool silent = false, keep = false, full = false; std::string data, play; std::vector<std::string> sets; int w = 1360, h = 850; };        // for tests: --silent never opens the speakers
static Args gArgs; static bool gLeaving = false;
static double footprintMB() { task_vm_info_data_t i; mach_msg_type_number_t n = TASK_VM_INFO_COUNT; return task_info(mach_task_self(), TASK_VM_INFO, (task_info_t)&i, &n) == KERN_SUCCESS ? i.phys_footprint / 1048576.0 : 0; }

@interface GameView : NSView <CAMetalDisplayLinkDelegate> - (BOOL)leave; - (BOOL)quiet; - (void)close; - (void)setActive:(bool)on; - (void)settings; - (void)resize; @end
@interface AppDelegate : NSObject <NSApplicationDelegate, NSWindowDelegate> @end
static NSWindow* gWindow; static GameView* gView;

@implementation GameView {
    CAMetalLayer* _layer; CAMetalDisplayLink* _link; id<MTLDevice> _dev; std::unique_ptr<Renderer> _r; std::unique_ptr<Sound> _snd; AudioOut* _out; std::unique_ptr<Game> _game; Rumble* _rumble;
    double _target, _called, _statT, _began, _until; int _frames, _fps; double _gpu, _cpu, _worst, _sumCpu, _sumGpu; bool _hdr, _active; uint32_t _shift; float _peak; id<NSObject> _awake; uint32_t _pad, _keys; long _n, _slow; double _checked;
}
- (instancetype)initWithFrame:(NSRect)f {
    if (!(self = [super initWithFrame:f])) return nil; _dev = MTLCreateSystemDefaultDevice(); NSString* lib = [NSBundle.mainBundle pathForResource:@"default" ofType:@"metallib"]; if (_dev && lib) _r = Renderer::make((__bridge void*)_dev, lib.UTF8String);
    if (!_r) { NSAlert* a = [NSAlert new]; a.messageText = @"Solenoid could not start its graphics."; a.informativeText = @"The app may be damaged. Try copying it again."; [a runModal]; exit(1); }
    self.wantsLayer = YES; self.layerContentsRedrawPolicy = NSViewLayerContentsRedrawNever; NSString* music = [NSBundle.mainBundle.resourcePath stringByAppendingPathComponent:@"music"];
    NSString* base = gArgs.data.empty() ? [NSSearchPathForDirectoriesInDomains(NSApplicationSupportDirectory, NSUserDomainMask, YES).firstObject stringByAppendingPathComponent:@"Solenoid"] : @(gArgs.data.c_str()); [NSFileManager.defaultManager createDirectoryAtPath:base withIntermediateDirectories:YES attributes:nil error:nil];
    if (gArgs.silent) _snd = std::make_unique<Silent>(music.UTF8String); else { auto o = AudioOut::make(music.UTF8String); _out = o.get(); _snd = std::move(o); }
    _r->configure((int)f.size.width, (int)f.size.height, false, 1, Settings{}); _game = std::make_unique<Game>(*_r, *_snd, base.UTF8String); _rumble = [Rumble new]; [self testSettings];
    _link = [[CAMetalDisplayLink alloc] initWithMetalLayer:_layer]; _link.delegate = self; _link.preferredFrameLatency = 1; _fps = -1; [self resize]; [_link addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes]; _active = true;
    [NSNotificationCenter.defaultCenter addObserverForName:GCControllerDidConnectNotification object:nil queue:NSOperationQueue.mainQueue usingBlock:^(NSNotification* n) { [self watch:n.object]; }]; for (GCController* c in GCController.controllers) [self watch:c];
    [NSNotificationCenter.defaultCenter addObserverForName:GCControllerDidDisconnectNotification object:nil queue:NSOperationQueue.mainQueue usingBlock:^(NSNotification*) { [self unplugged]; }]; return self;
}
- (void)testSettings {
    Settings& s = _game->set; for (auto& a : gArgs.sets) { const size_t e = a.find('='); const std::string k = a.substr(0, e); const float v = e == std::string::npos ? 1 : (float)atof(a.c_str() + e + 1); if (k == "stats") s.stats = v > 0; if (k == "fps") s.fps = (int)v; if (k == "scale") s.scale = (int)v; if (k == "hdr") s.hdr = v > 0; if (k == "smoothing") s.smoothing = v > 0; if (k == "world") s.world = v > 0; if (k == "mirror") s.mirror = v > 0; if (k == "camera") s.camera = (int)v; if (k == "calm") Game::calm(s, v > 0); if (k == "difficulty") s.difficulty = (int)v; }
    if (!gArgs.play.empty()) { int t = 0, how = 0; float secs = 10; sscanf(gArgs.play.c_str(), "%d:%d:%f", &t, &how, &secs); s.welcomed = true; if (how >= 0) { _game->autoplay = true; _game->start(t, (How)how, 1, 5); } else _game->go(Screen::Menu); _until = secs; }
}
- (CALayer*)makeBackingLayer { _layer = [CAMetalLayer layer]; _layer.device = MTLCreateSystemDefaultDevice(); _layer.framebufferOnly = YES; _layer.opaque = YES; _layer.maximumDrawableCount = 2; _layer.contentsGravity = kCAGravityResize; return _layer; }
- (BOOL)acceptsFirstResponder { return YES; }
- (BOOL)isFlipped { return YES; }
- (BOOL)mouseDownCanMoveWindow { return NO; }
- (BOOL)acceptsFirstMouse:(NSEvent*)e { return YES; }

- (void)resize {
    if (!_game) return; const Settings& s = _game->set; const CGFloat k = self.window ? self.window.backingScaleFactor : 1; const double q = s.scale == 0 ? 1 : s.scale == 1 ? 0.75 : 0.5; const NSSize z = self.bounds.size; const int w = std::max(16, (int)lround(z.width * k * q)), h = std::max(16, (int)lround(z.height * k * q)); NSScreen* sc = self.window.screen;
    const bool hdr = s.hdr && sc.maximumPotentialExtendedDynamicRangeColorComponentValue > 1.05; if (hdr != _hdr || !_layer.colorspace) { _hdr = hdr; _layer.pixelFormat = hdr ? MTLPixelFormatRGBA16Float : MTLPixelFormatBGRA8Unorm; _layer.wantsExtendedDynamicRangeContent = hdr; CGColorSpaceRef c = CGColorSpaceCreateWithName(hdr ? kCGColorSpaceExtendedDisplayP3 : kCGColorSpaceDisplayP3); _layer.colorspace = c; CGColorSpaceRelease(c); }
    _peak = hdr ? (float)sc.maximumExtendedDynamicRangeColorComponentValue : 1; _layer.contentsScale = k; _layer.drawableSize = CGSizeMake(w, h); _r->configure(w, h, hdr, _peak, s);
}
- (void)setFrameSize:(NSSize)n { [super setFrameSize:n]; [self resize]; }
- (void)viewDidChangeBackingProperties { [super viewDidChangeBackingProperties]; [self resize]; _fps = -1; }
- (void)viewDidMoveToWindow { [self resize]; [self addTrackingArea:[[NSTrackingArea alloc] initWithRect:NSZeroRect options:NSTrackingMouseMoved | NSTrackingActiveInKeyWindow | NSTrackingInVisibleRect owner:self userInfo:nil]]; }

- (void)metalDisplayLink:(CAMetalDisplayLink*)link needsUpdate:(CAMetalDisplayLinkUpdate*)u { @autoreleasepool {
    const double now = CACurrentMediaTime(), tgt = u.targetTimestamp; if (_target > 0 && tgt - _target > 1.5 / std::max(30, _fps)) ++_slow; _target = tgt; _called = now; if (_began == 0) _began = now; [self pad]; _game->update(tgt); if (_out) _out->tick();
    if (_game->settingsChanged) { _game->settingsChanged = false; [self resize]; } else if (_hdr && now - _checked > 1) { _checked = now; if (std::abs((float)self.window.screen.maximumExtendedDynamicRangeColorComponentValue - _peak) > 0.08f) [self resize]; }
    if (!_game->shakes.empty()) { GCController* c = GCController.current; if (c && _game->pad) { const Shake* best = &_game->shakes[0]; for (const Shake& s : _game->shakes) if (s.strength > best->strength) best = &s; [_rumble play:*best on:c]; } _game->shakes.clear(); }
    int want = _game->wantedFps(); const int top = (int)(self.window.screen.maximumFramesPerSecond ?: 60); want = want == 0 ? top : std::min(want, top); if (want != _fps) { _fps = want; link.preferredFrameRateRange = CAFrameRateRangeMake((float)std::min(want, 30), (float)want, (float)want); }
    _game->draw(); _r->draw((__bridge void*)u.drawable, nullptr); const double cpu = (CACurrentMediaTime() - now) * 1000; ++_frames; _cpu += cpu; _gpu = _gpu * 0.95 + _r->gpuMs * 0.05; _sumCpu += cpu; _sumGpu += _r->gpuMs; ++_n; _worst = std::max(_worst, cpu);
    if (now - _statT > 0.5) { char b[96]; snprintf(b, sizeof b, "%.0f fps    graphics %.1f ms    game %.1f ms    %.0f MB", _frames / (now - _statT), _gpu, _cpu / _frames, footprintMB()); if (_game->set.stats) _game->stats = b; else _game->stats.clear(); _frames = 0; _cpu = 0; _statT = now; }
    const bool play = _game->screen == Screen::Play; if (play && !_awake) _awake = [NSProcessInfo.processInfo beginActivityWithOptions:NSActivityUserInitiated | NSActivityIdleDisplaySleepDisabled reason:@"Playing"]; else if (!play && _awake) { [NSProcessInfo.processInfo endActivity:_awake]; _awake = nil; }
    if (_until > 0 && now - _began > _until) { _until = 0; printf("textures %.0f MB  ", (double)_dev.currentAllocatedSize / 1048576); printf("frames %ld  rate %.1f  late %ld  cpu/frame %.3f ms (worst %.2f)  gpu/frame %.3f ms  memory %.1f MB  size %dx%d  score %lld\n", _n, _n / (now - _began), _slow, _sumCpu / _n, _worst, _sumGpu / _n, footprintMB(), (int)_layer.drawableSize.width, (int)_layer.drawableSize.height, (long long)_game->rules().me().score); fflush(stdout); [NSApp terminate:nil]; }
    if (_game->quit) { _game->quit = false; dispatch_async(dispatch_get_main_queue(), ^{ [NSApp terminate:nil]; }); }
} }

- (void)setActive:(bool)on {
    if (gLeaving) on = false; else if (gArgs.keep) on = true; if (_out) { _out->allow(on); if (!on) _out->tick(); } if (on == _active) return; _active = on; if (!on) { _game->focusLost(); [_rumble rest]; if (_awake) { [NSProcessInfo.processInfo endActivity:_awake]; _awake = nil; } } _link.paused = !on; _statT = CACurrentMediaTime(); _frames = 0; _target = 0;
}
// Leaving: the window goes at once, the sound sinks away behind it, and only then does the app end.
- (BOOL)leave { if (!_game) return YES; _game->save(); [self setActive:false]; _link.paused = YES; return !_out || !_out->isOpen(); }
- (BOOL)quiet { return !_out || !_out->isOpen(); }
- (void)close { if (!_game) return; _link.paused = YES; [_link invalidate]; _link = nil; [_rumble rest]; _game.reset(); _out = nullptr; _snd.reset(); }
- (void)settings { if (_game->screen == Screen::Play) _game->key(Key::Back, true, 0); }

// ---------------------------------------------------------------- input
- (int)map:(unsigned short)c playing:(bool)play {
    if (play) switch (c) { case 123: case 6: return (int)Key::FlipL; case 124: case 44: return (int)Key::FlipR; case 49: case 125: case 36: case 76: return (int)Key::Launch; case 0: return (int)Key::NudgeL; case 2: return (int)Key::NudgeR; case 13: case 126: return (int)Key::NudgeU; case 8: return (int)Key::View; case 53: case 35: return (int)Key::Back; default: return -1; }
    switch (c) { case 123: return (int)Key::Left; case 124: return (int)Key::Right; case 125: return (int)Key::Down; case 126: return (int)Key::Up; case 36: case 76: case 49: return (int)Key::Ok; case 53: case 51: return (int)Key::Back; default: return -1; }
}
- (void)keyDown:(NSEvent*)e {
    if (e.isARepeat || (e.modifierFlags & NSEventModifierFlagCommand)) return; const bool play = _game->screen == Screen::Play; NSString* t = e.charactersIgnoringModifiers; if (_game->screen == Screen::Name && t.length == 1 && [t characterAtIndex:0] < 128 && isalnum([t characterAtIndex:0])) { _game->pad = 0; _game->type((char)[t characterAtIndex:0]); return; }
    if (e.keyCode == 3) { [self.window toggleFullScreen:nil]; return; } const int k = [self map:e.keyCode playing:play]; if (k < 0) return; _game->pad = 0; [NSCursor setHiddenUntilMouseMoves:YES]; _game->key((Key)k, true, e.timestamp);
}
- (void)keyUp:(NSEvent*)e { const int a = [self map:e.keyCode playing:true], b = [self map:e.keyCode playing:false]; if (_game->screen == Screen::Play) { if (a >= 0) _game->key((Key)a, false, e.timestamp); } else if (b >= 0) _game->key((Key)b, false, e.timestamp); }
- (void)flagsChanged:(NSEvent*)e { const uint32_t now = (e.modifierFlags & 0x2 ? 1u : 0u) | (e.modifierFlags & 0x4 ? 2u : 0u), d = now ^ _shift; _shift = now; if (_game->screen != Screen::Play) return; for (int i = 0; i < 2; ++i) if (d >> i & 1) _game->key(i ? Key::FlipR : Key::FlipL, now >> i & 1, e.timestamp); }        // the left and the right Shift key, each its own flipper
- (void)cancelOperation:(id)x {}
- (V2)at:(NSEvent*)e { const NSPoint p = [self convertPoint:e.locationInWindow fromView:nil]; const float k = 720 / std::max(1.f, (float)self.bounds.size.height); return {(float)p.x * k, (float)p.y * k}; }
- (void)mouseMoved:(NSEvent*)e { const V2 p = [self at:e]; _game->pointer(p.x, p.y, false, 0); }
- (void)mouseDown:(NSEvent*)e { const V2 p = [self at:e]; _game->pointer(p.x, p.y, true, 0); }
- (void)scrollWheel:(NSEvent*)e { if (e.momentumPhase != NSEventPhaseNone) return; const V2 p = [self at:e]; _game->pointer(p.x, p.y, false, (float)-e.scrollingDeltaY * (e.hasPreciseScrollingDeltas ? 0.05f : 0.8f)); }
- (void)watch:(GCController*)c { __weak GameView* me = self; c.extendedGamepad.valueChangedHandler = ^(GCExtendedGamepad*, GCControllerElement*) { [me pad]; }; }       // a press counts the moment it happens, not at the next frame
- (void)unplugged { if (!GCController.current && _game && _game->pad) { if (_game->screen == Screen::Play) _game->key(Key::Back, true, 0); _game->pad = 0; _pad = 0; } }
- (void)pad {
    if (!_game || !_active) return; GCController* c = GCController.current; GCExtendedGamepad* g = c.extendedGamepad; if (!g) { _pad = 0; return; } if (feedPad(*_game, g, _pad, CACurrentMediaTime())) { _game->pad = padKind(c); [NSCursor setHiddenUntilMouseMoves:YES]; }
}
@end

@implementation AppDelegate
- (void)applicationDidFinishLaunching:(NSNotification*)n {
    NSMenu* bar = [NSMenu new]; NSMenuItem* a = [bar addItemWithTitle:@"" action:nil keyEquivalent:@""]; NSMenu* m = [NSMenu new]; a.submenu = m; [m addItemWithTitle:@"About Solenoid" action:@selector(about:) keyEquivalent:@""].target = self; [m addItem:NSMenuItem.separatorItem]; [m addItemWithTitle:@"Hide Solenoid" action:@selector(hide:) keyEquivalent:@"h"]; [m addItemWithTitle:@"Quit Solenoid" action:@selector(terminate:) keyEquivalent:@"q"];
    NSMenuItem* w = [bar addItemWithTitle:@"" action:nil keyEquivalent:@""]; NSMenu* wm = [[NSMenu alloc] initWithTitle:@"Window"]; w.submenu = wm; [wm addItemWithTitle:@"Minimize" action:@selector(performMiniaturize:) keyEquivalent:@"m"]; NSMenuItem* fs = [wm addItemWithTitle:@"Enter Full Screen" action:@selector(toggleFullScreen:) keyEquivalent:@"f"]; fs.keyEquivalentModifierMask = NSEventModifierFlagCommand | NSEventModifierFlagControl; [wm addItemWithTitle:@"Close" action:@selector(performClose:) keyEquivalent:@"w"]; NSApp.mainMenu = bar; NSApp.windowsMenu = wm;
    const NSRect r = NSMakeRect(0, 0, gArgs.w, gArgs.h); gWindow = [[NSWindow alloc] initWithContentRect:r styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable | NSWindowStyleMaskFullSizeContentView backing:NSBackingStoreBuffered defer:NO];
    gWindow.title = @"Solenoid"; gWindow.titlebarAppearsTransparent = YES; gWindow.titleVisibility = NSWindowTitleHidden; gWindow.backgroundColor = NSColor.blackColor; gWindow.contentMinSize = NSMakeSize(720, 450); gWindow.collectionBehavior = NSWindowCollectionBehaviorFullScreenPrimary; gWindow.releasedWhenClosed = NO; gWindow.delegate = self; gWindow.appearance = [NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];
    gView = [[GameView alloc] initWithFrame:r]; gWindow.contentView = gView; [gWindow center]; if (gArgs.data.empty()) [gWindow setFrameAutosaveName:@"Solenoid"]; [gWindow makeFirstResponder:gView]; if (gArgs.keep) [gWindow orderFrontRegardless]; else { [gWindow makeKeyAndOrderFront:nil]; [NSApp activate]; } [gView setActive:true]; if (gArgs.full) [gWindow toggleFullScreen:nil];
}
- (void)about:(id)x { [NSApp orderFrontStandardAboutPanelWithOptions:@{@"Credits": [[NSAttributedString alloc] initWithString:@"Three pinball tables, light and music. Music by Scott Buckley (scottbuckley.com.au), under the Creative Commons Attribution 4.0 licence. Not connected with the makers of any pinball machine or any other pinball game." attributes:@{NSFontAttributeName: [NSFont systemFontOfSize:11], NSForegroundColorAttributeName: NSColor.secondaryLabelColor}]}]; }
- (NSSize)windowWillResize:(NSWindow*)w toSize:(NSSize)z { const NSRect c = [w contentRectForFrameRect:NSMakeRect(0, 0, z.width, z.height)]; z.width = std::max(z.width, c.size.height * 1.42); return z; }        // the table and what stands beside it always fit
- (void)windowDidBecomeKey:(NSNotification*)n { [gView setActive:true]; }
- (void)windowDidResignKey:(NSNotification*)n { [gView setActive:false]; }
- (void)windowDidChangeScreen:(NSNotification*)n { [gView resize]; }
- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)a { return YES; }
- (NSApplicationTerminateReply)applicationShouldTerminate:(NSApplication*)a {
    if (gLeaving) return NSTerminateLater; const BOOL now = [gView leave]; gLeaving = true; if (gWindow.styleMask & NSWindowStyleMaskFullScreen) [NSApp hide:nil]; else [gWindow orderOut:nil]; if (now) { [gView close]; return NSTerminateNow; }
    __block int left = 60; NSTimer* t = [NSTimer timerWithTimeInterval:0.05 repeats:YES block:^(NSTimer* q) { if (--left > 0 && ![gView quiet]) return; [q invalidate]; [gView close]; [NSApp replyToApplicationShouldTerminate:YES]; }]; [NSRunLoop.mainRunLoop addTimer:t forMode:NSRunLoopCommonModes]; [NSRunLoop.mainRunLoop addTimer:t forMode:NSModalPanelRunLoopMode]; return NSTerminateLater;
}
- (void)applicationWillTerminate:(NSNotification*)n { [gView close]; }
- (BOOL)applicationSupportsSecureRestorableState:(NSApplication*)a { return YES; }
@end

int main(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) { const std::string a = argv[i]; auto next = [&] { return i + 1 < argc ? std::string(argv[++i]) : std::string(); }; if (a == "--silent") gArgs.silent = true; else if (a == "--keep-drawing") gArgs.keep = true; else if (a == "--full") gArgs.full = true; else if (a == "--data") gArgs.data = next(); else if (a == "--play") gArgs.play = next(); else if (a == "--set") gArgs.sets.push_back(next()); else if (a == "--size") sscanf(next().c_str(), "%dx%d", &gArgs.w, &gArgs.h); }
    @autoreleasepool { NSApplication* app = NSApplication.sharedApplication; app.activationPolicy = gArgs.keep ? NSApplicationActivationPolicyAccessory : NSApplicationActivationPolicyRegular; static AppDelegate* d = [AppDelegate new]; app.delegate = d; [app run]; } return 0;
}
