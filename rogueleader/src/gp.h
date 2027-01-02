// The graphics processor on threads of its own.
//
//   game thread      writes commands into its FIFO in memory, as on the console, and sets the
//                    command processor's registers (hw/gx_fifo.cpp). What the command processor would
//                    fetch goes into a ring (send). Nothing is parsed there.
//   GP thread        runs the commands from the ring: Starlet's decoder, state and draw recording,
//                    copies, presentation (gpu.cpp). It reads display lists, vertices and textures
//                    from the game's memory when it reaches them.
//   GL thread        makes the GL calls and swaps (Starlet's submission thread; screen.cpp).
//
// The game learns how far the GP is only by what the console told it: draw done, draw sync
// tokens and the command processor's status. All of them are sent back by the GP thread once it
// has really come that far, so the game's own synchronization protects the memory it uses again.
#pragma once
#include "../red_two/src/runtime/ctx.h"
#include "../red_two/src/runtime/savestate.h"

namespace rt::gp {

// --- game thread ---
void send(const u8* bytes, u32 size);  // the next bytes of the command stream (waits while the ring is full)
void kick();                           // run what was sent even if it is little: the game is about to wait
bool idle();                           // everything sent has been run
void drain();                          // wait until then
bool reached();                        // idle(); if not, the game hears of it once that is so (gxReached)
void start();                          // the ring; before the first command
// Draw dones and tokens the GP reached, in order (event EV_GP, and when the game has acknowledged one).
void deliver();

// Everything was run and told, yet the game still waits for a draw done: it was lost. The GP thread reports one. (any thread)
bool told();                           // and the game has taken all of it
void rescue();

// Those it has not told the game of yet, as part of a save state (while nothing runs).
void save(state::Writer& w);
void load(state::Reader& r);
// --- GP thread ---
struct Bytes { const u8* data; u32 size; };
Bytes next();             // waits for commands; none: rescue
void ran(u32 size);       // these bytes were run
// Calls tell(what) once all these commands named has been read, maybe by a thread helping this one and there (gpu.cpp).
void when_read(void (*tell)(u64), u64 what);
void finish();            // draw done
void token(u16 value, bool interrupt);

// Counters since the last call, for the performance lines.
struct Counts { u64 bytes, sends, kicks, wakes, full_waits, full_ns; };
Counts counts();

}  // namespace rt::gp
