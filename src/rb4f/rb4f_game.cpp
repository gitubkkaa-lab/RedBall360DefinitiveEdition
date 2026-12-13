#include "level.h"
#include "rb4f_game.h"
#include "../engine/audio.h"
#include "../engine/display.h"
#include "../engine/gfx.h"
#include "../engine/platform.h"
#include "../engine/settings.h"
#include "../engine/ui.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace rb4f {

static const int kPauseItems = 4; // continue, restart, settings, quit
// the stage (640x480) on the 1280x720 screen
static const float kScale = 720.0f / HEIGHT, kX = (1280 - WIDTH * kScale) / 2;
static Matrix view() {
	Matrix m;
	m.a = m.d = kScale;
	m.tx = kX;
	return m;
}

// Game's tables: the most score of each level's stars and boxes (§_-Id§; Volume 2's §#E§), the achievements (§_-65§,
// §_-71§); and where the volumes differ: their libraries, their saves, their board's clips, their animations
struct Volume {
	const char *save;
	int maxScore[Rb4fGame::kLevels];
	const char *achNames[Rb4fGame::kAchievements];
	int achScore[Rb4fGame::kAchievements];
	const char *hud, *pause, *hide[5]; // the board's clips: hearts and score; the pause; the mouse's buttons
	const char *intro, *end;          // the animations' classes
};
static const Volume kVolumes[2] = {
	{"rb4v1", {500, 800, 1100, 900, 1100, 1600, 1500, 1600, 1300, 1200, 1300, 1400, 1400, 1200, 1400},
		{"Running jump star", "Pitfall", "Laid out!", "Hammer of justice", "Risky star", "Dead loop", "At a blow!", "Clever player", "Boss loss",
			"Gored to death!", "Scuba ball", "Hold on!", "Bronze cup", "Silver cup", "Gold cup", "Diamond cup"},
		{500, 500, 500, 500, 500, 500, 500, 500, 1000, 500, 500, 500, 1000, 2000, 3000, 5000}, "_-3w", "_-CK",
		{"scoreField", "_-Ar", "_-HV", "_-8I", "_-NJ"}, "_-Ju._-AZ", "_-Ju._-Ce"},
	{"rb4v2", {600, 1200, 1500, 2000, 1600, 2200, 1400, 1800, 3000, 1500, 1700, 2200, 1800, 1800, 1400},
		{"First blood", "Takeoff!", "The Karate Kid", "Giant slalom", "Megamind!", "Swing star", "Easy rider", "Thanks box!", "Boss loss",
			"Naughty ninja!", "Scuba ball", "Half-and-half!", "Bronze cup", "Silver cup", "Gold cup", "Diamond cup"},
		{500, 500, 500, 500, 500, 500, 500, 500, 1000, 500, 500, 500, 1000, 2000, 3000, 5000}, "=J", "`>",
		{"scoreField", "-A", "7$", "reset", ";L"}, "`G.=-", "`G.+,"},
};
static const Volume &V(int volume) { return kVolumes[volume == 2 ? 1 : 0]; }

// two libraries: the board's (data/rb4f) and the level's (data/rb4f_lNN)
static Library &common_lib() {
	static Library lib;
	return lib;
}
static Library &level_lib() {
	static Library lib;
	return lib;
}
static Library &anim_lib() {
	static Library lib;
	return lib;
}
static int common_loaded_ = 0; // the volume whose board is loaded
static std::string anim_loaded_;
static int level_loaded_ = 0;
static Rb4fGame *game_ = nullptr;

void Achievement(Level *, int n) {
	if (game_) game_->Achievement(n);
}

void Rb4fGame::release_assets() {
	SOUND.Unload();
	DisplayObject::clear_frame_scripts();
	if (level_loaded_) level_lib().unload();
	if (common_loaded_) common_lib().unload();
	if (!anim_loaded_.empty()) anim_lib().unload();
	anim_loaded_.clear();
	level_loaded_ = 0;
	common_loaded_ = 0;
}

// ------------------------------------------------------------------------------------------------ save
// rb4v1 (rb4v2), as Red Ball 4's volumes: level (where "continue" starts), done (the volume won), max (the furthest
// level reached); s1..s15: the best score of each level; ach: the achievements won, a bit each
static void read_save(int volume, int &level, bool &done, int &max, int *scores, bool *ach) {
	level = 1, done = false, max = 1;
	for (int i = 0; i < Rb4fGame::kLevels; i++) scores[i] = 0;
	for (int i = 0; i < Rb4fGame::kAchievements; i++) ach[i] = false;
	std::string s;
	if (!plat::load_save(V(volume).save, s)) return;
	const char *p;
	if ((p = strstr(s.c_str(), "level="))) level = atoi(p + 6);
	if ((p = strstr(s.c_str(), "done="))) done = atoi(p + 5) > 0;
	if ((p = strstr(s.c_str(), "max="))) max = atoi(p + 4);
	for (int i = 0; i < Rb4fGame::kLevels; i++) {
		char key[16];
		snprintf(key, sizeof key, "\ns%d=", i + 1);
		if ((p = strstr(s.c_str(), key))) scores[i] = atoi(p + strlen(key));
	}
	if ((p = strstr(s.c_str(), "\nach="))) {
		int bits = atoi(p + 5);
		for (int i = 0; i < Rb4fGame::kAchievements; i++) ach[i] = (bits >> i) & 1;
	}
	level = std::max(1, std::min(level, Rb4fGame::kLevels));
	max = std::max(1, std::min(std::max(max, level), Rb4fGame::kLevels));
}

int Rb4fGame::saved_level() const {
	int level, max, sc[kLevels];
	bool done, ach[kAchievements];
	read_save(vol_, level, done, max, sc, ach);
	return level > 1 ? level : 0;
}

int Rb4fGame::levels_unlocked() const {
	int level, max, sc[kLevels];
	bool done, ach[kAchievements];
	read_save(vol_, level, done, max, sc, ach);
	return done ? kLevels : max;
}

int Rb4fGame::medal(int level, int volume) {
	int lv, max, sc[kLevels];
	bool done, ach[kAchievements];
	read_save(volume, lv, done, max, sc, ach);
	if (level < 1 || level > kLevels) return 0;
	float k = (float)sc[level - 1] / V(volume).maxScore[level - 1];
	return k >= 1 ? 1 : k >= 0.75f ? 2 : k >= 0.5f ? 3 : 0;
}

void Rb4fGame::load_save() {
	int level;
	read_save(vol_, level, done_, max_, scores_, achievements_);
	current_ = level;
}

void Rb4fGame::save_progress() {
	int bits = 0;
	for (int i = 0; i < kAchievements; i++)
		if (achievements_[i]) bits |= 1 << i;
	std::string s = "level=" + std::to_string(current_) + "\ndone=" + std::to_string(done_ ? 1 : 0) + "\nmax=" + std::to_string(max_) + "\n";
	for (int i = 0; i < kLevels; i++) s += "s" + std::to_string(i + 1) + "=" + std::to_string(scores_[i]) + "\n";
	s += "ach=" + std::to_string(bits) + "\n";
	plat::store_save(V(vol_).save, s);
}

// ------------------------------------------------------------------------------------------------ game
Rb4fGame::~Rb4fGame() {
	stop();
	if (game_ == this) game_ = nullptr;
}

// the game's tunes, one after another from one of them (§_-3z§; Volume 2 has one)
static std::string InGame(int volume) { return volume == 2 ? "InGame4" : "InGame" + std::to_string(1 + rand() % 3); }

bool Rb4fGame::start(bool continue_progress) {
	if (common_loaded_ != vol_) release_assets(); // (the other volume's: its board, its sounds)
	VOLUME = vol_;
	if (!common_loaded_) {
		if (!common_lib().load(LibName())) return false;
		common_loaded_ = vol_;
	}
	game_ = this;
	load_save();
	completed_ = exit_ = pause_ = quit_ = false;
	end_t_ = 0;
	board_ = DisplayObject::create_class(&common_lib(), "Game");
	hud_ = board_ ? board_->child(V(vol_).hud) : nullptr;
	if (board_)
		if (DisplayObject *p = board_->child(V(vol_).pause)) p->visible = false; // (the pause: the console's own)
	if (hud_) {
		// the score's field is drawn over it; the mouse's buttons (sound, music, pause) aren't the console's
		for (const char *h : V(vol_).hide)
			if (DisplayObject *c = hud_->child(h)) c->visible = false;
		ach_ = hud_->child("achShow");
		if (ach_) {
			ach_->stop();
			ach_->visible = false;
			if (DisplayObject *n = ach_->child("rb4_achiv_name"))
				if (DisplayObject *t = n->child("title")) t->visible = false;
		}
	}
	ResetLevelInfo();
	id_ = continue_progress && saved_level() ? saved_level() : 1;
	if (!continue_progress && chosen_level_ >= 1 && chosen_level_ <= kLevels) id_ = chosen_level_;
	chosen_level_ = 0;
	if (plat::dev_mode && getenv("RB_LEVEL")) id_ = std::max(1, std::min(kLevels, atoi(getenv("RB_LEVEL"))));
	if (plat::dev_mode && getenv("RB_CHECKPOINT")) Level::checkpoint = atoi(getenv("RB_CHECKPOINT"));
	shown_ = TotalScore() - scores_[id_ - 1];
	jump_lock_ = true;
	SOUND.ON = true;
	// a new game from the first level: the animation before it (the main menu's "start", §_-O7§ 1)
	if (plat::dev_mode && getenv("RB_END_ANIM")) {
		OpenAnim(END);
		return true;
	}
	if (id_ == 1 && !continue_progress && !(plat::dev_mode && getenv("RB_NO_COMICS"))) {
		OpenAnim(INTRO);
		return true;
	}
	// the game's tunes; the boss's in level 15
	if (id_ != 15) SOUND.Music(InGame(vol_), false);
	SetLevel(id_);
	shown_ = ShownScore();
	jump_lock_ = true;
	return level_ != nullptr;
}

void Rb4fGame::stop() {
	delete anim_clip_;
	anim_clip_ = nullptr;
	anim_ = NONE;
	delete level_;
	level_ = nullptr;
	delete board_;
	board_ = hud_ = ach_ = nullptr;
	SOUND.StopMusic();
	audio::stop_all();
}

void Rb4fGame::ResetLevelInfo() {
	Level::checkpoint = 0;
	Level::score = 0;
	Player::drowned = Player::fallen = 0;
}

void Rb4fGame::SetLevel(int id) {
	id_ = id;
	delete level_;
	level_ = nullptr;
	if (level_loaded_ != id + 100 * vol_) {
		DisplayObject::clear_frame_scripts();
		if (level_loaded_) level_lib().unload();
		level_loaded_ = 0;
		char dir[16];
		snprintf(dir, sizeof dir, "%s_l%02d", LibName(), id);
		if (!level_lib().load(dir)) {
			plat::log("rb4f: %s didn't load", dir);
			return;
		}
		level_loaded_ = id + 100 * vol_;
		if (vol_ == 2) SetupFrameScripts2(&level_lib());
		else SetupFrameScripts(&level_lib());
	}
	level_ = vol_ == 2 ? CreateLevel2(&level_lib(), id) : CreateLevel(&level_lib(), id);
}

void Rb4fGame::Reset() {
	if (pause_) pause_ = false;
	SetLevel(id_);
}

void Rb4fGame::Pause(bool p) {
	pause_ = p;
	menu_sel_ = 0;
	if (!pause_) jump_lock_ = true;
	SOUND.Play(p ? "Pause" : "UnPause");
	if (p && level_) level_->StopSounds(); // (Game.StopBladeSounds)
}

int Rb4fGame::TotalScore() const {
	int s = 0;
	for (int i = 0; i < kLevels; i++) s += scores_[i];
	for (int i = 0; i < kAchievements; i++)
		if (achievements_[i]) s += V(vol_).achScore[i];
	return s;
}

int Rb4fGame::ShownScore() const { return TotalScore() - scores_[id_ - 1] + Level::score + (level_ ? level_->levelScore : 0); }

void Rb4fGame::Achievement(int n) {
	if (n < 1 || n > kAchievements || achievements_[n - 1]) return;
	achievements_[n - 1] = true;
	achShown_ = n;
	plat::log("rb4f: achievement %d (%s)", n, V(vol_).achNames[n - 1]);
	if (ach_) {
		ach_->visible = true;
		ach_->goto_and_play(1);
		if (DisplayObject *p = ach_->child("pictogram")) p->goto_and_stop(n);
	}
	shownStep_ = (ShownScore() - shown_) / 0.5f / FPS; // §_-9J§
	// the last but the diamond cup won: the diamond cup (§_-7b§)
	int won = 0;
	for (int i = 0; i < kAchievements; i++) won += achievements_[i];
	SOUND.Play("Achievement");
	save_progress();
	if (won == kAchievements - 1) Achievement(16);
}

// §_-Kd§: the cups, for the levels whose score is at least a half (bronze, 5), three quarters (silver, 10), all (gold, 15)
void Rb4fGame::Cups() {
	int n[3] = {0, 0, 0};
	for (int i = 0; i < kLevels; i++) {
		float k = (float)scores_[i] / V(vol_).maxScore[i];
		int cup = k >= 1 ? 1 : k >= 0.75f ? 2 : k >= 0.5f ? 3 : 0;
		if (!cup) continue;
		n[2]++;
		if (cup <= 2) n[1]++;
		if (cup == 1) n[0]++;
	}
	if (n[2] >= 5) Achievement(13);
	if (n[1] >= 10) Achievement(14);
	if (n[0] == 15) Achievement(15);
}

// the level won: its best score kept, and the next one with the ball as it was (its speed, its turn), at its left
void Rb4fGame::Won() {
	b2Body *pb = level_->player->body;
	bool keep = pb && !level_->Dead(pb);
	float angle = keep ? pb->GetAngle() : 0, spin = keep ? pb->GetAngularVelocity() : 0;
	b2Vec2 v = keep ? pb->GetLinearVelocity() : b2Vec2(0, 0);
	plat::log("rb4f: level %d won, score %d", id_, Level::score);
	if (Level::score > scores_[id_ - 1]) scores_[id_ - 1] = Level::score; // §_-FE§
	Level::score = 0;
	ResetLevelInfo();
	++id_;
	Cups();
	if (id_ > kLevels) {
		id_ = kLevels;
		done_ = true;
		current_ = 1;
		max_ = kLevels;
		save_progress();
		OpenAnim(END);
		return;
	}
	current_ = id_;
	max_ = std::max(max_, id_);
	save_progress();
	if (id_ == 15) SOUND.StopMusic();
	SetLevel(id_);
	if (level_ && keep && id_ < 15) {
		b2Body *b = level_->player->body;
		b->SetTransform(b2Vec2((level_->frame.x0 + 30) / SCALE, b->GetPosition().y), angle);
		b->SetLinearVelocity(v);
		b->SetAngularVelocity(spin);
	}
}

// ------------------------------------------------------------------------------------------------ animations
// _-AZ: 514 frames at 24 fps, to the music PreGameAnimation, faded out at 496. _-Ce: at 30 fps, the game's music faded
// out, FinalAnimation from frame 25; at its last (346) the music fades for 3 s, and the game goes on 3 s later.
// Both are placed at the stage's centre; either may be skipped.
void Rb4fGame::OpenAnim(Anim a) {
	delete level_;
	level_ = nullptr;
	delete anim_clip_;
	anim_clip_ = nullptr;
	anim_ = a;
	anim_acc_ = 0;
	anim_t_ = anim_wait_ = 0;
	std::string dir = std::string(LibName()) + (a == INTRO ? "_intro" : "_end");
	// the level's library out first: one big library at a time
	DisplayObject::clear_frame_scripts();
	if (level_loaded_) level_lib().unload();
	level_loaded_ = 0;
	if (anim_loaded_ != dir) {
		if (!anim_loaded_.empty()) anim_lib().unload();
		anim_loaded_.clear();
		if (anim_lib().load(dir)) anim_loaded_ = dir;
	}
	if (anim_loaded_.empty()) {
		EndAnim();
		return;
	}
	const char *cls = a == INTRO ? V(vol_).intro : V(vol_).end;
	if (Symbol *s = anim_lib().by_class(cls)) {
		if (a == INTRO)
			DisplayObject::set_frame_script(s, [](DisplayObject *o, int f) {
				if (f == 496) SOUND.Fade(0.75f);
				if (f == 514) o->stop();
			});
		else
			DisplayObject::set_frame_script(s, [](DisplayObject *o, int f) {
				if (f == 1) SOUND.Fade(0.8f);
				if (f == 25) SOUND.Music("FinalAnimation", false);
				if (f == 346) {
					o->stop();
					SOUND.Fade(3);
				}
			});
	}
	if (a == INTRO) SOUND.Music("PreGameAnimation", false);
	anim_clip_ = DisplayObject::create_class(&anim_lib(), cls);
	if (anim_clip_) {
		anim_clip_->set_x(WIDTH / 2.0f);
		anim_clip_->set_y(a == INTRO ? HEIGHT / 2.0f : HEIGHT / 2.0f + 1);
		anim_clip_->goto_and_play(1);
	}
}

void Rb4fGame::EndAnim() {
	Anim a = anim_;
	delete anim_clip_;
	anim_clip_ = nullptr;
	anim_ = NONE;
	DisplayObject::clear_frame_scripts();
	if (!anim_loaded_.empty()) anim_lib().unload();
	anim_loaded_.clear();
	if (a == END) {
		SOUND.StopMusic();
		completed_ = true;
		end_t_ = 0;
		return;
	}
	SOUND.StopMusic();
	SOUND.Music(InGame(vol_), false);
	SetLevel(id_);
	shown_ = ShownScore();
	jump_lock_ = true;
}

void Rb4fGame::TickAnim(const Input &in) {
	anim_t_++;
	if (anim_clip_) {
		// the intro at its 24 fps, the end at the game's 30
		anim_acc_ += anim_ == INTRO ? 24.0f / 30 : 1;
		while (anim_acc_ >= 1) {
			anim_clip_->advance();
			anim_acc_ -= 1;
		}
	}
	bool over = !anim_clip_ || !anim_clip_->is_playing();
	bool skip = anim_t_ > 10 && (in.hit(BTN_B) || in.hit(BTN_START) || in.hit(BTN_BACK) || in.hit(BTN_A));
	if (skip) SOUND.Play("Click");
	if (anim_ == END && over && !skip) {
		if (++anim_wait_ < 3 * FPS) return; // (its timer: 3 s)
	}
	if (over || skip) EndAnim();
}

void Rb4fGame::tick(const Input &in) {
	SOUND.Update();
	if (anim_ != NONE) {
		TickAnim(in);
		return;
	}
	if (completed_) {
		if (++end_t_ > 30 * 6 || (end_t_ > 15 && (in.hit(BTN_A) || in.hit(BTN_START)))) exit_ = true;
		return;
	}
	if (!level_) {
		if (in.hit(BTN_B) || in.hit(BTN_BACK) || in.hit(BTN_A)) exit_ = true;
		return;
	}
	if (quit_) {
		if (in.hit(BTN_A)) {
			exit_ = true;
			ResetLevelInfo();
		}
		if (in.hit(BTN_B) || in.hit(BTN_BACK)) {
			quit_ = false;
			jump_lock_ = true;
		}
		return;
	}
	if (pause_) {
		if (settings_menu_.is_open()) {
			settings_menu_.tick(in);
			return;
		}
		int before = menu_sel_;
		if (in.hit(BTN_UP)) menu_sel_ = (menu_sel_ + kPauseItems - 1) % kPauseItems;
		if (in.hit(BTN_DOWN)) menu_sel_ = (menu_sel_ + 1) % kPauseItems;
		if (menu_sel_ != before) SOUND.Play("Click");
		int choose = in.hit(BTN_A) ? menu_sel_ : -1;
		if (in.hit(BTN_START) || in.hit(BTN_B)) choose = 0;
		if (in.hit(BTN_X)) choose = 1;
		if (in.hit(BTN_BACK)) choose = 3;
		if (choose == 2) {
			SOUND.Play("Click");
			settings_menu_.preview_sound = SOUND.Load("PlayerJump1");
			settings_menu_.open();
		}
		if (choose == 0) Pause(false);
		if (choose == 1) {
			pause_ = false;
			jump_lock_ = true;
			SOUND.Play("Reset");
			Reset();
		}
		if (choose == 3) {
			SOUND.Play("Click");
			pause_ = false;
			quit_ = true;
		}
		return;
	}
	if (in.hit(BTN_START)) {
		Pause(true);
		return;
	}
	if (in.hit(BTN_BACK)) {
		quit_ = true;
		return;
	}
	if (in.hit(BTN_X)) {
		SOUND.Play("Reset");
		Reset();
		if (!level_) return;
	}
	play_tick(in);
}

void Rb4fGame::play_tick(const Input &in) {
	::Button jump_button = settings().jump_button;
	bool jump_held = in.held(jump_button) || (settings().jump_up && in.held(BTN_UP));
	if (jump_lock_ && !jump_held) jump_lock_ = false;
	KEYS.left = in.held(BTN_LEFT);
	KEYS.right = in.held(BTN_RIGHT);
	KEYS.up = !jump_lock_ && jump_held;

	level_->sprite->advance();
	if (ach_ && ach_->visible) {
		ach_->advance();
		if (ach_->current_frame() >= ach_->total_frames()) ach_->stop(), ach_->visible = false;
	}
	level_->Update();
	int target = ShownScore();
	if (shown_ < target) shown_ = std::min(target, shown_ + (int)std::max(1.0f, shownStep_));
	else shown_ = target, shownStep_ = 10;
	if (plat::dev_mode && getenv("RB_TRACE"))
		plat::log("rb4f trace: player %.1f,%.1f alive %d status %d checkpoint %d", level_->player->sprite->x(), level_->player->sprite->y(),
			level_->player->alive, level_->status, Level::checkpoint);
	if (level_->status == Status::WIN || (plat::dev_mode && in.hit(BTN_RB) && level_->status == Status::PLAY)) {
		if (level_->status != Status::WIN) level_->Win();
		Won();
	} else if (level_->status == Status::LOSE) {
		if (level_->delay > 0) level_->delay -= DT;
		if (level_->delay <= 0) {
			plat::log("rb4f: level %d lost", id_);
			Reset();
		}
	}
}

// ------------------------------------------------------------------------------------------------ drawing
static void hud_box(float x, float y, const std::string &text, int align) {
	float w = ui::font.measure(text, 30) + 28;
	float bx = align == 2 ? x - w : x;
	draw_rect(bx, y, w, 44, 0x90FFFFFF);
	ui::font.draw(text, bx + 14, y + 4, 30, 0xFF000000);
}

static std::string upper(const char *s) {
	std::string r(s);
	for (char &c : r) c = (char)toupper((unsigned char)c);
	return r;
}

void Rb4fGame::render() {
	gfx::begin_frame(0x000000);
	Matrix v = view();
	if (anim_ != NONE) {
		if (anim_clip_) anim_clip_->render(v, 1, nullptr);
		draw_rect(0, 0, kX, 720, 0xFF000000);
		draw_rect(1280 - kX, 0, kX, 720, 0xFF000000);
		ui::font.draw(T("(B) Pular", "(B) Skip", "(B) Saltar"), 640, 684, 24, 0xFFFFFFFF, 1);
		gfx::end_frame();
		return;
	}
	if (level_) {
		// the board: the hearts (the ball's, the boss's in level 15)
		if (hud_) {
			Character *boss = LevelBoss(level_);
			if (!boss) boss = LevelBossBox(level_);
			for (int i = 1; i <= 3; i++)
				if (DisplayObject *h = hud_->child("heart" + std::to_string(i))) h->goto_and_stop(level_->player->health >= i * 10 ? 1 : 2);
			for (int i = 1; i <= 6; i++)
				if (DisplayObject *h = hud_->child("blackHeart" + std::to_string(i))) {
					h->visible = boss != nullptr;
					if (boss) h->goto_and_stop(boss->health >= i * 10 ? 1 : 2);
				}
		}
		level_->sprite->render(v, 1, nullptr);
		if (board_) board_->render(v, 1, nullptr);
		// the score where the board's field is (§_-3w§.scoreField), five figures
		char buf[64];
		snprintf(buf, sizeof buf, "%05d", std::max(0, shown_));
		float sx = kX + 632 * kScale, sy = 6;
		float w = ui::mono.measure(buf, 40);
		ui::mono.draw(buf, sx - w + 2, sy + 2, 40, 0xFF4A2A10);
		ui::mono.draw(buf, sx - w, sy, 40, 0xFFFFFFFF);
		// the achievement's name on its banner
		if (ach_ && ach_->visible && achShown_) {
			DisplayObject *n = ach_->child("rb4_achiv_name");
			float gx = ach_->x() + 176, gy = ach_->y() + 22;
			if (n) n->local_to_global(0, 0, gx, gy);
			float px = kX + gx * kScale, py = gy * kScale;
			ui::font.draw(upper(V(vol_).achNames[achShown_ - 1]), px, py - 20, 34, 0xFFFFFFFF, 1);
		}
	}
	if (pause_ || quit_) draw_rect(0, 0, 1280, 720, 0x80000000);
	draw_rect(0, 0, kX, 720, 0xFF000000);
	draw_rect(1280 - kX, 0, kX, 720, 0xFF000000);
	char buf[64];
	snprintf(buf, sizeof buf, "%s %02d/%02d", T("Fase", "Level", "Nivel"), id_, kLevels);
	if (level_) hud_box(1280 - kX - 12, 60, buf, 2);
	std::string hint = T("Pular: ", "Jump: ", "Saltar: ") + jump_keys() +
		T("    X: reiniciar    START: pausa    BACK: sair", "    X: restart    START: pause    BACK: quit", "    X: reiniciar    START: pausa    BACK: salir");
	if (level_) ui::font.draw(hint, 640, 690, 22, 0x99FFFFFF, 1);
	if (!level_ && !completed_) {
		ui::panel(290, 260, 700, 200);
		ui::font.draw(T("Fase n\xC3\xA3o encontrada", "Level not found", "Nivel no encontrado"), 640, 300, 46, 0xFF000000, 1);
		ui::font.draw(T("(B) Voltar", "(B) Back", "(B) Volver"), 640, 380, 36, 0xFF1A2A55, 1);
	}
	if (pause_ && !settings_menu_.is_open()) {
		ui::panel(370, 170, 540, 380);
		ui::font.draw(T("PAUSA", "PAUSE", "PAUSA"), 640, 195, 52, 0xFF000000, 1);
		const char *items[kPauseItems] = {T("Continuar", "Continue", "Continuar"), T("Reiniciar fase  (X)", "Restart level  (X)", "Reiniciar nivel  (X)"),
			T("Configura\xC3\xA7\xC3\xB5" "es", "Settings", "Ajustes"), T("Sair para o launcher", "Quit to the launcher", "Salir al launcher")};
		for (int i = 0; i < kPauseItems; i++) {
			unsigned c = i == menu_sel_ ? 0xFFD00000 : 0xFF1A2A55;
			if (i == menu_sel_) ui::font.draw(">", 420, 280 + i * 60, 40, c);
			ui::font.draw(items[i], 640, 280 + i * 60, 40, c, 1);
		}
	}
	settings_menu_.render();
	if (quit_) {
		ui::panel(340, 260, 600, 200);
		ui::font.draw(T("Quer mesmo sair?", "Do you really want to quit?", "\xC2\xBFSeguro que quieres salir?"), 640, 290, 46, 0xFF000000, 1);
		ui::font.draw(T("(A) Sim     (B) N\xC3\xA3o", "(A) Yes     (B) No", "(A) S\xC3\xAD     (B) No"), 640, 380, 40, 0xFF1A2A55, 1);
	}
	if (completed_) {
		draw_rect(0, 0, 1280, 720, 0x80000000);
		ui::panel(290, 200, 700, 300);
		snprintf(buf, sizeof buf, T("Volume %d conclu\xC3\xAD" "do!", "Volume %d complete!", "\xC2\xA1Volumen %d completado!"), vol_);
		ui::font.draw(buf, 640, 230, 56, 0xFFD00000, 1);
		snprintf(buf, sizeof buf, "%s %05d", T("Pontos", "Score", "Puntos"), TotalScore());
		ui::font.draw(buf, 640, 320, 40, 0xFF1A2A55, 1);
		ui::font.draw(T("Agora voc\xC3\xAA pode escolher qualquer fase!", "Now you can choose any level!", "\xC2\xA1" "Ahora puedes elegir cualquier nivel!"), 640, 400, 30, 0xFF1A2A55, 1);
	}
	gfx::end_frame();
}

} // namespace rb4f
