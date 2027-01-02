// The port's own menu and messages (Dear ImGui) on top of the game's picture.
#pragma once

namespace rt::ui {
void init();       // game thread: the ImGui context
void frame();      // game thread, about once a picture: builds what to show and hands it over
void gl_init();    // GL thread
void gl_draw();    // GL thread: on the finished picture
}  // namespace rt::ui
