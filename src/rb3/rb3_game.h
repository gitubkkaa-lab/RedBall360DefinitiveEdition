// Red Ball 3 as a GameModule: Game.as (level flow, restart, pause, the score of each level, the background) and
// the comics at the start and at the end (their own libraries, data/rb3_intro and data/rb3_end), with console controls.
#pragma once
#include "../engine/library.h"
#include "../engine/module.h"
#include "../engine/settings_menu.h"

namespace rb3 {

class Level;

class Rb3Game : public GameModule {
public:
	static const int TOTAL_LEVELS = 20; // (level.h's, which the launcher can't include beside Red Ball 2's Box2D)
	bool start(bool continue_progress) override;
	void stop() override;
	void tick(const Input &in) override;
	void render() override;
	float frame_rate() const override { return 30; }
	bool completed() const override { return completed_; }
	bool wants_exit() const override { return exit_; }
	int saved_level() const override;
	int level_count() const override { return TOTAL_LEVELS; }
	int levels_unlocked() const override;
	void choose_level(int level) override { chosen_level_ = level; }
	static void release_assets(); // frees the graphics and sounds (another game is starting)

private:
	enum Comic { NONE, INTRO, END };
	bool use_library(const char *dir); // the one library held: rb3, rb3_intro or rb3_end
	void SetLevel(int id);
	void SetBackground();
	void ResetLevelInfo();
	void Restart();
	void Pause(bool p);
	void Won();
	void OpenComic(Comic c);
	void TickComic(const Input &in);
	void EndComic();
	void save_progress();
	void load_save();
	void play_tick(const Input &in);
	int TotalScore() const;

	Level *level_ = nullptr;
	DisplayObject *background_ = nullptr, *front_ = nullptr, *motion_ = nullptr;
	int levelId = 1;
	int current_ = 1;            // Program.currentLevel: the furthest level reached
	int score_[TOTAL_LEVELS] = {}; // Game.score: the best of each level
	bool pause_ = false, quit_ = false, completed_ = false, exit_ = false;
	int menu_sel_ = 0, chosen_level_ = 0;
	bool jump_lock_ = false;
	int clock_ = 0, freeze_ = 0; // ClockDisp, in frames
	bool clock_stopped_ = false;
	SettingsMenu settings_menu_;
	Comic comic_ = NONE;
	DisplayObject *comic_clip_ = nullptr;
	int comic_t_ = 0;
	int title_t_ = 0, leave_t_ = 0, fade_in_ = 0; // the intro's title: its time shown, the fade out, the fade into the game
	static const int kFade = 15;                  // half a second
};

} // namespace rb3
