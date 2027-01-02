// When the game may begin its next frame, and how much game time that frame is given.
#pragma once
#include "../red_two/src/runtime/ctx.h"

namespace rt::pace {

// On the game's thread, at the top of a frame of one of the main loops: waits until it is time.
void begin_frame(Ctx& c);
// The seconds the frame advances the game by; REAL is the time since the frame before.
double step(double real);
// The GP and the GL thread, once per picture: the processor time they used for it.
enum Worker { GP, GL };
void worked(Worker);

}  // namespace rt::pace
