// A game the launcher runs. Each Red Ball is one.
#pragma once
#include "input.h"

class GameModule {
public:
	virtual ~GameModule() {}
	virtual bool start(bool continue_progress) = 0; // loads assets; false if they're missing
	virtual void stop() = 0;                        // frees them
	virtual void tick(const Input &in) = 0;         // one step of the game's own frame rate
	virtual void render() = 0;
	virtual float frame_rate() const = 0;           // ticks per second
	virtual bool completed() const = 0;             // the last level was won
	virtual bool wants_exit() const = 0;            // the player quit to the launcher
	virtual int saved_level() const { return 0; }   // progress to offer "continue" with
	virtual int level_count() const { return 0; }   // bonus levels included, at the end
	virtual int bonus_count() const { return 0; }   // the last levels that are bonus levels
	virtual int levels_unlocked() const { return 1; }            // the level select's open levels: 1..n (the rest locked)
	virtual void choose_level(int level) { (void)level; }       // the level the next start(false) begins at
};
