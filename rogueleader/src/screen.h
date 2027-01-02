// The handheld's screen: EGL on the frame buffer device, and when finished pictures appear.
#pragma once
#include "../red_two/src/runtime/ctx.h"

namespace rt::screen {

bool open();       // makes the context current on this thread
void release();    // takes it off this thread
void bind();       // on the thread that draws from then on
void restore();    // the frame buffer as it was found; from any thread, a signal handler too
void window_free();  // on that thread, before it draws into the window
void swap();       // and once a picture is drawn
int width();
int height();

s64 refresh_ns();  // from one refresh of the panel to the next

// How many refreshes each picture stays: 1 (as soon as it is ready) or 2.
void set_steps(int refreshes);
int steps();
void made(u32 number);                    // picture NUMBER (from 1) is about to be drawn: it keeps what is set now
u32 pictures_seen();                      // pictures that appeared
u32 pictures_late();                      // and those that came later after the one before than set
unsigned late_of_last(unsigned pictures); // of the last so many that appeared, up to 64
s64 spare_ns();                           // at 2: the least time a picture was ready before it had to be, since the last call
// Until fewer than AHEAD of the BEGUN pictures have yet to appear; calls MEANWHILE every few milliseconds.
bool wait_seen(u32 begun, u32 ahead, long most_ms, void (*meanwhile)(void*) = nullptr, void* what = nullptr);

}  // namespace rt::screen
