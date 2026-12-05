// Red Ball 2 as a GameModule: Game.as (level flow, restart, pause, score) and the comics, with console controls.
#pragma once
#include "../engine/library.h"
#include "../engine/module.h"
#include "../engine/settings_menu.h"
#include "level.h"

namespace rb2 {

class Rb2Game : public GameModule {
public:
	bool start(bool continue_progress) override;
	void stop() override;
	void tick(const Input &in) override;
	void render() override;
	float frame_rate() const override { return 30; }
	bool completed() const override { return completed_; }
	bool wants_exit() const override { return exit_; }
	int saved_level() const override;
	int level_count() const override { return kLevels + kBonus; }
	int bonus_count() const override { return kBonus; }
	int levels_unlocked() const override;
	void choose_level(int level) override { chosen_level_ = level; }
	static void release_assets(); // frees the graphics and sounds (another game is starting)
	static constexpr int kLevels = 20, kBonus = 5;

private:
	enum Comic { NONE, PRE_GAME, AFTER_GAME, AFTER_BONUS };
	void SetLevel(int id);
	void Restart();
	void Pause(bool p);
	void ResetLevelsInfo();
	void Won();
	void OpenComic(Comic c);
	void TickComic(const Input &in);
	void CloseComic();
	void save_progress();
	void load_save();
	void play_tick(const Input &in);

	Level *level_ = nullptr;
	int m_currId = 1, entered = 1;
	int max_ = 1; // the furthest level reached: the ones before it were won
	bool pause_ = false, quit_ = false;
	bool completed_ = false, exit_ = false;
	int menu_sel_ = 0;
	int chosen_level_ = 0;
	bool jump_lock_ = false;
	SettingsMenu settings_menu_;
	// the comics: the pages turn one by one (Comics.as)
	Comic comic_ = NONE;
	DisplayObject *comic_clip_ = nullptr, *page_ = nullptr;
	int page_no_ = 1, pages_ = 1, pre_frame_time_ = 0, page_t_ = 0, end_delay_ = -1;
	bool turn_last_ = true;
	float page_x0_ = 0;
};

} // namespace rb2
