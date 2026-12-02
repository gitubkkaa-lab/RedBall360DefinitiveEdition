// The launcher: the Red Ball games in order; finishing one counts down to the next.
#pragma once
#include "../engine/input.h"

namespace app {
bool init();             // fonts and launcher art; false if the data folder is missing
void tick(const Input &in);
void render();
float frame_rate();      // of whatever runs now (the launcher runs at 60)
bool quit_requested();   // PC only: the window may close from the launcher
void shutdown();
} // namespace app
