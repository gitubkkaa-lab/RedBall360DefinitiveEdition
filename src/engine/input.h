#pragma once
// Buttons as the game sees them. Platforms map their controllers and keyboards onto these.
enum Button {
	BTN_LEFT, BTN_RIGHT, BTN_UP, BTN_DOWN,
	BTN_A, BTN_B, BTN_X, BTN_Y,
	BTN_START, BTN_BACK, BTN_LB, BTN_RB,
	BTN_COUNT
};

struct Input {
	bool down[BTN_COUNT] = {};
	bool pressed[BTN_COUNT] = {};   // went down since the last tick
	int pad = -1;                   // the controller (0..3) a button went down on this tick, -1: none
	bool held(Button b) const { return down[b]; }
	bool hit(Button b) const { return pressed[b]; }
};
