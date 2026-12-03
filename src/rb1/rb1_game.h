// Red Ball 1 as a GameModule: Game.as (level flow, restart, pause) with console controls.
#pragma once
#include "../engine/library.h"
#include "../engine/module.h"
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
	static constexpr int kLevels = 17;

private:
	void SetLevel(int id);
	void Restart();
	void SetPause(bool p);
	void save_progress(int level);

	Library lib_;
	Level *level_ = nullptr;
	DisplayObject *sky_ = nullptr;
	int m_currId = 1, entered = 1;
	bool pause_ = false, quit_ = false;
	bool beforePauseSoundIs = true;
	bool completed_ = false, exit_ = false;
	int finish_frames_ = 0;
	int menu_sel_ = 0;
	int best_frames_ = 0;
	int music_ = 0; // GameLoop1: in the SWF but never played by this edition; here as background music
	bool jump_lock_ = false; // ignore a jump button held over from a menu
};

} // namespace rb1
