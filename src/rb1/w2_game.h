// Red Ball 1's World 2 as a GameModule: the 16 levels of the Unity edition's second world, in order, with the
// same pause menu and controls as World 1. Opened from the launcher's Red Ball card (Y) once World 1 is won.
#pragma once
#include "../engine/library.h"
#include "../engine/module.h"
#include "../engine/settings_menu.h"
#include "w2_level.h"

namespace rb1 {

class W2Game : public GameModule {
public:
	bool start(bool continue_progress) override;
	void stop() override;
	void tick(const Input &in) override;
	void render() override;
	float frame_rate() const override { return 31; } // World 1's
	bool completed() const override { return completed_; }
	bool wants_exit() const override { return exit_; }
	int saved_level() const override;
	int level_count() const override { return kLevels; }
	int levels_unlocked() const override;
	void choose_level(int level) override { chosen_level_ = level; }
	static void release_assets();
	static bool world1_finished(); // World 1's save says its last level was won
	static constexpr int kLevels = 16;

private:
	void SetLevel(int id);
	void SetPause(bool p);
	void save_progress(int level);
	static Library &shared_library();
	Library &lib_ = shared_library();
	W2Level *level_ = nullptr;
	int m_currId = 1;
	bool pause_ = false, quit_ = false;
	bool completed_ = false, exit_ = false, finished_ = false;
	int finish_frames_ = 0, menu_sel_ = 0, max_ = 1, chosen_level_ = 0, music_ = 0;
	bool jump_lock_ = false;
	SettingsMenu settings_menu_;
};

} // namespace rb1
