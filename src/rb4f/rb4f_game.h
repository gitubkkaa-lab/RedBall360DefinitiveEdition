// Red Ball 4 Volumes 1 and 2 from the Flash games (Tournament Edition) as a GameModule: Game.as (the level flow, the
// levels that follow one another without a stop, the restart at the checkpoint, the board, the achievements, the
// best score of each level) with console controls. Its data: data/rb4f (the board, the sounds) and one library a
// level, data/rb4f_lNN; the animations at the start and at the end, data/rb4f_intro and data/rb4f_end; Volume 2's
// the same under rb4f2. It keeps Red Ball 4's save of each volume (rb4v1, rb4v2), which opens the next once it is won.
#pragma once
#include "../engine/library.h"
#include "../engine/module.h"
#include "../engine/settings_menu.h"

namespace rb4f {

class Level;

class Rb4fGame : public GameModule {
public:
	static const int kLevels = 15, kAchievements = 16;
	explicit Rb4fGame(int volume = 1) : vol_(volume == 2 ? 2 : 1) {}
	~Rb4fGame() override;
	bool start(bool continue_progress) override;
	void stop() override;
	void tick(const Input &in) override;
	void render() override;
	float frame_rate() const override { return 30; }
	bool completed() const override { return completed_; }
	bool wants_exit() const override { return exit_; }
	int saved_level() const override;
	int level_count() const override { return kLevels; }
	int levels_unlocked() const override;
	void choose_level(int level) override { chosen_level_ = level; }
	static void release_assets();
	static int medal(int level, int volume = 1); // the cup of a level's best score (§_-54§): 1 gold, 2 silver, 3 bronze, 0 none
	void Achievement(int n); // §_-Ml§

private:
	enum Anim { NONE, INTRO, END };
	void OpenAnim(Anim a);   // §_-AZ§ (before the first level), §_-Ce§ (after the last)
	void EndAnim();
	void TickAnim(const Input &in);
	void SetLevel(int id);   // §_-4J§
	void Reset();            // the level again, from its checkpoint
	void ResetLevelInfo();   // §_-5r§
	void Won();
	void Cups();             // §_-Kd§
	void Pause(bool p);
	void play_tick(const Input &in);
	int TotalScore() const;  // §_-7c§
	int ShownScore() const;  // §_-18§
	void load_save();
	void save_progress();

	int vol_;
	Level *level_ = nullptr;
	DisplayObject *board_ = nullptr; // Game's clip: §_-3w§ (hearts, score, achievements)
	DisplayObject *hud_ = nullptr, *ach_ = nullptr;
	int id_ = 1, current_ = 1, max_ = 1;
	bool done_ = false;
	int scores_[kLevels] = {};
	bool achievements_[kAchievements] = {};
	int shown_ = 0;
	float shownStep_ = 10;
	int achShown_ = 0; // the achievement on the banner
	bool pause_ = false, quit_ = false, completed_ = false, exit_ = false, jump_lock_ = false;
	Anim anim_ = NONE;
	DisplayObject *anim_clip_ = nullptr;
	float anim_acc_ = 0;
	int anim_t_ = 0, anim_wait_ = 0;
	int menu_sel_ = 0, chosen_level_ = 0, end_t_ = 0;
	SettingsMenu settings_menu_;
};

} // namespace rb4f
