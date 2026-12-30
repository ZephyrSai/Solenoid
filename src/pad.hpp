// Solenoid - controllers: which buttons do what, and the rumble.
#pragma once
#import <GameController/GameController.h>
#include "game.hpp"
namespace sol {
uint32_t readPad(GCExtendedGamepad* g, bool playing, uint32_t before, int swap = 0);      // one bit for each Key
bool feedPad(Game& game, GCExtendedGamepad* g, uint32_t& was, double now);                        // passes on what changed; true if something was pressed
int padKind(GCController* c);
}
@interface Rumble : NSObject
- (void)play:(const sol::Shake&)s on:(GCController*)c;
- (void)rest;
@end
