// What Red Ball 4's scripts share with its module (rb4_game.cpp): the pad and what a level has come to.
// Apart from rb4_game.h so the launcher needn't see Box2D 2.4 (its headers' guards are Box2D 2.1's).
#pragma once
#include "scene.h"

namespace rb4 {

// What the game's scripts share with the module: the pad, and what a level has come to
struct Game {
	// input (PlayerInput): the move axis -1..1 and the jump button
	float moveAxis = 0;
	bool jump = false, jumpDown = false;
	bool inputEnabled = true;
	// the level's state
	bool passed = false;          // PlayerPassLevelEffector: the level is won
	float passDelay = 0;          // seconds the pass is shown before the next level
	bool failed = false;          // the player died: the level restarts at the checkpoint
	float failDelay = 0;          // seconds before it does
	int checkpoint = 0;           // the last checkpoint reached (survives a restart, not a new level)
	int stars = 0, starsTotal = 0;
	int volume = 1, level = 1;    // level: 1..15 in the volume
	int globalLevel() const { return (volume - 1) * 15 + level; }
	float cameraSize = 5.4f;
	Vec2 camera, cameraTarget;
	float shake = 0;
	GameObject *player = nullptr; // the player's ball (PlayerBall)
	bool sad = false;
	GameObject *boss = nullptr;   // the volume's boss, when the level has it (its hearts show)
	bool bossDefeated = false;             // it can't go on (PlayerSadBoundaries): the hint to restart shows
};
Game &game();

} // namespace rb4
