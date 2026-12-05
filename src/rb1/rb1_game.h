// Red Ball 1 as a GameModule: Game.as (level flow, restart, pause) with console controls.
#pragma once
#include "../engine/library.h"
#include "../engine/module.h"
#include "../engine/settings_menu.h"
#include "level.h"

namespace rb1 {

class Rb1Game : public GameModule {
public:
	bool start(bool continue_progress) override;
	void stop() override;
	void tick(const Input &in) override;
	void render() override;
	float frame_rate() const override { return 31; }
	bool completed() const override { return completed_; }
	bool wants_exit() const override { return exit_; }
	int saved_level() const override;
	int level_count() const override { return kLevels; }
	int bonus_count() const override { return 5; } // levels 13-17: the original's second row of its level menu
	int levels_unlocked() const override;
	static void release_assets(); // frees the graphics and sounds (another game is starting)
	void choose_level(int level) override { chosen_level_ = level; }
	static constexpr int kLevels = 17;

private:
	void SetLevel(int id);
	bool load_assets();
	void Restart();
	void SetPause(bool p);
	void save_progress(int level);

	// The graphics and sounds stay loaded once the game has been played: entering it again is immediate.
	static Library &shared_library();
	Library &lib_ = shared_library();
	Level *level_ = nullptr;
	DisplayObject *sky_ = nullptr;
	int m_currId = 1, entered = 1;
	bool pause_ = false, quit_ = false;
	bool beforePauseSoundIs = true;
	bool completed_ = false, exit_ = false;
	int finish_frames_ = 0;
	int menu_sel_ = 0;
	int best_frames_ = 0;
	int max_ = 1;           // the furthest level reached: the level select opens up to it
	bool finished_ = false;  // the last level was won once: level select unlocked
	int chosen_level_ = 0;   // from the launcher's level select; 0: none
	int music_ = 0; // GameLoop1: in the SWF but never played by this edition; here as background music
	bool jump_lock_ = false; // ignore a jump button held over from a menu
	SettingsMenu settings_menu_; // from the pause menu
};

} // namespace rb1
