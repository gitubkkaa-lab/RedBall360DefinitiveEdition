// Red Ball 4 as GameModules: one a volume (the launcher's five cards), 15 levels each, read from data/rb4/levelN
// (tools/rb4/convert.py) and played on the port of the game's scripts (behaviours.cpp) over Box2D 2.4.
#pragma once
#include "../engine/module.h"
#include "../engine/settings_menu.h"
#include <string>

namespace rb4 {

class Scene;

class Rb4Game : public GameModule {
public:
	explicit Rb4Game(int volume) : volume_(volume) {}
	~Rb4Game() override;
	bool start(bool continue_progress) override;
	void stop() override;
	void tick(const Input &in) override;
	void render() override;
	float frame_rate() const override { return 60; }
	bool completed() const override { return completed_; }
	bool wants_exit() const override { return exit_; }
	int saved_level() const override;
	int level_count() const override { return kLevels; }
	int levels_unlocked() const override;
	void choose_level(int level) override { chosen_level_ = level; }
	static void release_assets();
	// a volume won (its save says so): the next one opens
	static bool volume_finished(int volume);
	static constexpr int kVolumes = 5;   // the game's
	static constexpr int kVolumesPorted = 2; // the ones playable: 1 and 2 (the Flash games', src/rb4f)
	static constexpr int kLevels = 15;

private:
	void SetLevel(int id);
	void SetPause(bool p);
	void save_progress(int level);
	std::string save_name() const;
	void update_camera(bool snap);
	int volume_;
	Scene *scene_ = nullptr;
	int cur_ = 1;
	bool pause_ = false, quit_ = false;
	bool completed_ = false, exit_ = false, finished_ = false;
	int finish_frames_ = 0, menu_sel_ = 0, max_ = 1, chosen_level_ = 0, music_ = 0, end_frames_ = 0;
	bool jump_lock_ = false;
	SettingsMenu settings_menu_;
};

} // namespace rb4
