#include "level.h"
#include "rb3_game.h"
#include "../engine/audio.h"
#include "../engine/display.h"
#include "../engine/gfx.h"
#include "../engine/platform.h"
#include "../engine/settings.h"
#include "../engine/ui.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace rb3 {

static const int kPauseItems = 4; // continue, restart, settings, quit
// the stage (630x420) on the 1280x720 screen
static const float kScale = 720.0f / HEIGHT, kX = (1280 - WIDTH * kScale) / 2;
static Matrix view() {
	Matrix m;
	m.a = m.d = kScale;
	m.tx = kX;
	return m;
}

static Library &library() {
	static Library lib;
	return lib;
}
static std::string loaded_; // the library held

bool Rb3Game::use_library(const char *dir) {
	if (loaded_ == dir) return true;
	DisplayObject::clear_frame_scripts();
	if (!loaded_.empty()) library().unload();
	loaded_.clear();
	if (!library().load(dir)) return false;
	loaded_ = dir;
	if (loaded_ == "rb3") SetupFrameScripts(&library());
	return true;
}

void Rb3Game::release_assets() {
	SOUND.Unload();
	if (loaded_.empty()) return;
	DisplayObject::clear_frame_scripts();
	library().unload();
	loaded_.clear();
}

// ------------------------------------------------------------------------------------------------ save
// level: where "continue" starts (Program.currentLevel, 21 once all are won); s1..s20: the best score of each level
static void read_save(int &level, int *scores) {
	std::string s;
	level = 1;
	for (int i = 0; i < TOTAL_LEVELS; i++) scores[i] = 0;
	if (!plat::load_save("rb3", s)) return;
	const char *p;
	if ((p = strstr(s.c_str(), "level="))) level = atoi(p + 6);
	for (int i = 0; i < TOTAL_LEVELS; i++) {
		char key[16];
		snprintf(key, sizeof key, "\ns%d=", i + 1);
		if ((p = strstr(s.c_str(), key))) scores[i] = atoi(p + strlen(key));
	}
	level = std::max(1, std::min(level, TOTAL_LEVELS + 1));
}

int Rb3Game::saved_level() const {
	int level, sc[TOTAL_LEVELS];
	read_save(level, sc);
	return level > 1 && level <= TOTAL_LEVELS ? level : 0;
}

int Rb3Game::levels_unlocked() const {
	int level, sc[TOTAL_LEVELS];
	read_save(level, sc);
	return std::min(level, TOTAL_LEVELS);
}

void Rb3Game::load_save() { read_save(current_, score_); }

void Rb3Game::save_progress() {
	std::string s = "level=" + std::to_string(current_) + "\n";
	for (int i = 0; i < TOTAL_LEVELS; i++) s += "s" + std::to_string(i + 1) + "=" + std::to_string(score_[i]) + "\n";
	plat::store_save("rb3", s);
}

// ------------------------------------------------------------------------------------------------ comics
// animationstart: the intro (1077..1219, LoopIntro), then the story (3..1074, LoopComicsStart) to its last frame
// (1075). animationfinish: 1..511 (LoopComicsEnd). Both may be skipped.
void Rb3Game::OpenComic(Comic c) {
	delete level_;
	level_ = nullptr;
	delete background_;
	background_ = nullptr;
	delete motion_;
	motion_ = nullptr;
	front_ = nullptr;
	comic_ = c;
	comic_t_ = 0;
	title_t_ = leave_t_ = 0;
	SOUND.StopAll();
	if (!use_library(c == INTRO ? "rb3_intro" : "rb3_end")) {
		EndComic();
		return;
	}
	DisplayObject::clear_frame_scripts();
	if (c == INTRO) {
		if (Symbol *s = library().by_class("redball3_fla.animationstart_343"))
			DisplayObject::set_frame_script(s, [](DisplayObject *o, int f) {
				if (f == 3) SOUND.Play("LoopComicsStart");
				if (f == 1075) o->stop();
				if (f == 1077) SOUND.Play("LoopIntro");
				if (f == 1219) o->goto_and_play(3);
			});
		// the title at the story's end (Main_384) is only its picture: the title, the scenery and the two balls, as
		// at its last frame (where the game sent it when the story wasn't to be shown), without its buttons
		if (Symbol *s = library().by_class("redball3_fla.Main_384"))
			DisplayObject::set_frame_script(s, [](DisplayObject *o, int f) {
				if (f < 52) o->goto_and_stop(52);
			});
		comic_clip_ = DisplayObject::create_class(&library(), "redball3_fla.animationstart_343");
		if (comic_clip_) comic_clip_->goto_and_play(1077);
	} else {
		if (Symbol *s = library().by_class("redball3_fla.animationfinish_456"))
			DisplayObject::set_frame_script(s, [](DisplayObject *o, int f) {
				if (f == 1) SOUND.Play("LoopComicsEnd");
				if (f == 511) o->stop();
			});
		comic_clip_ = DisplayObject::create_class(&library(), "redball3_fla.animationfinish_456");
		if (comic_clip_) comic_clip_->goto_and_play(1);
	}
	if (comic_clip_) {
		// the comics are placed at the stage's centre on the main timeline
		comic_clip_->set_x(WIDTH / 2.0f);
		comic_clip_->set_y(HEIGHT / 2.0f);
	}
}

void Rb3Game::EndComic() {
	Comic c = comic_;
	delete comic_clip_;
	comic_clip_ = nullptr;
	comic_ = NONE;
	SOUND.StopAll();
	DisplayObject::clear_frame_scripts();
	if (c == END) {
		completed_ = true;
		exit_ = true;
		return;
	}
	if (!use_library("rb3")) {
		exit_ = true;
		return;
	}
	SOUND.Play("LoopGame");
	SetLevel(levelId);
	jump_lock_ = true;
}

// the comics' mouse buttons (skip; the title's info, sound, links): the controller's buttons do their work
static void hide_buttons(DisplayObject *o) {
	for (int i = 0; i < o->num_children(); i++) {
		DisplayObject *c = o->child_at(i);
		static const char *kHide[] = {"skipButton", "skip", "infoButton", "info", "upload", "uploadButton", "videoButton", "video",
			"more", "moreButton", "studio", "studioButton", "soundButton"};
		// and the title's own (Main_384): start, info, sound, upload, video, the links, "more games" and its text
		static const int kHideIds[] = {165, 1812, 1818, 1825, 1829, 1834, 1842, 1876, 1879, 1883, 1884};
		bool hide = false;
		for (const char *h : kHide)
			if (c->name == h) hide = true;
		for (int id : kHideIds)
			if (c->symbol() && c->symbol()->id == id) hide = true;
		if (hide) c->visible = false;
		else hide_buttons(c);
	}
}

void Rb3Game::TickComic(const Input &in) {
	comic_t_++;
	if (comic_clip_) {
		comic_clip_->advance();
		hide_buttons(comic_clip_);
	}
	bool done = !comic_clip_ || (!comic_clip_->is_playing() && (comic_ == INTRO ? comic_clip_->current_frame() == 1075 : comic_clip_->current_frame() == 511));
	if (comic_ == INTRO) {
		// the story skipped or over: the title, two seconds, then a fade to black and from it into the first level
		if (leave_t_ > 0) {
			if (++leave_t_ > kFade) {
				EndComic();
				fade_in_ = kFade;
			}
			return;
		}
		bool skip = comic_t_ > 10 && (in.hit(BTN_B) || in.hit(BTN_START) || in.hit(BTN_BACK) || in.hit(BTN_A));
		if (done) title_t_++;
		if (title_t_ >= 60 || (skip && done)) leave_t_ = 1;
		else if (skip && comic_clip_) comic_clip_->goto_and_stop(1075); // to the title
		return;
	}
	bool skip = comic_t_ > 10 && (in.hit(BTN_B) || in.hit(BTN_START) || in.hit(BTN_BACK));
	if (skip || (done && in.hit(BTN_A))) {
		SOUND.Play("FxClick");
		EndComic();
	}
}

// ------------------------------------------------------------------------------------------------ game
bool Rb3Game::start(bool continue_progress) {
	if (!use_library("rb3")) return false;
	load_save();
	completed_ = exit_ = pause_ = quit_ = false;
	fade_in_ = 0;
	clock_ = freeze_ = 0;
	clock_stopped_ = false;
	ResetLevelInfo();
	ResetLevelStatics(true);
	levelId = continue_progress && saved_level() ? saved_level() : 1;
	if (!continue_progress && chosen_level_ >= 1 && chosen_level_ <= TOTAL_LEVELS) levelId = chosen_level_;
	bool from_start = !continue_progress && chosen_level_ <= 1; // (the story opens the first level)
	chosen_level_ = 0;
	if (plat::dev_mode && getenv("RB_LEVEL")) {
		levelId = atoi(getenv("RB_LEVEL"));
		from_start = false;
	}
	if (plat::dev_mode && getenv("RB_CHECKPOINT")) Level::checkPoint = atoi(getenv("RB_CHECKPOINT"));
	if (plat::dev_mode && getenv("RB_END_COMIC")) {
		OpenComic(END);
		return true;
	}
	if (from_start && !(plat::dev_mode && getenv("RB_NO_COMICS"))) {
		OpenComic(INTRO);
		return true;
	}
	if (levelId != 20) SOUND.Play("LoopGame");
	SetLevel(levelId);
	jump_lock_ = true;
	return true;
}

void Rb3Game::stop() {
	delete comic_clip_;
	comic_clip_ = nullptr;
	comic_ = NONE;
	delete level_;
	level_ = nullptr;
	delete background_;
	background_ = nullptr;
	delete motion_;
	motion_ = nullptr;
	front_ = nullptr;
	SOUND.StopAll();
	audio::stop_all();
}

void Rb3Game::ResetLevelInfo() {
	Level::checkPoint = 0;
	Level::score = 0;
	Level::takenStars.clear();
	SOUND.StopLongFx();
	ResetLevelStatics(true);
}

void Rb3Game::SetBackground() {
	delete background_;
	front_ = nullptr;
	const char *cls = levelId == 10 ? "Background_2" : levelId == 19 ? "Background_3" : "Background_1";
	background_ = DisplayObject::create_class(&library(), cls);
	if (!background_) return;
	if (levelId == 16)
		if (DisplayObject *net = DisplayObject::create_class(&library(), "Net")) background_->add_child(net);
	if (levelId != 19) front_ = background_->child("frontMC");
}

void Rb3Game::SetLevel(int id) {
	// Program.Motion: the transition over everything
	if (!motion_) motion_ = DisplayObject::create_class(&library(), "redball3_fla.Motion_6");
	if (motion_) motion_->goto_and_play("motion");
	levelId = id;
	delete level_;
	level_ = nullptr;
	SetBackground();
	SOUND.StopLongFx();
	level_ = CreateLevel(&library(), levelId);
	clock_stopped_ = false;
}

// X: the level again, from its last checkpoint
void Rb3Game::Restart() { SetLevel(levelId); }

void Rb3Game::Pause(bool p) {
	pause_ = p;
	menu_sel_ = 0;
	if (!pause_) jump_lock_ = true;
	SOUND.Play(p ? "FxPause" : "FxUnPause");
}

int Rb3Game::TotalScore() const {
	int s = 0;
	for (int i = 0; i < TOTAL_LEVELS; i++)
		if (i != levelId - 1) s += score_[i];
	return s + Level::score;
}

void Rb3Game::Won() {
	plat::log("rb3: level %d won, score %d", levelId, Level::score);
	if (Level::score > score_[levelId - 1]) score_[levelId - 1] = Level::score; // SaveScore
	++levelId;
	current_ = std::max(current_, std::min(levelId, TOTAL_LEVELS + 1)); // SaveLevel
	save_progress();
	ResetLevelInfo();
	if (levelId <= TOTAL_LEVELS) {
		SetLevel(levelId);
		return;
	}
	OpenComic(END); // QuitTo("EndComics")
}

void Rb3Game::tick(const Input &in) {
	SOUND.Update();
	if (comic_ != NONE) {
		TickComic(in);
		return;
	}
	if (fade_in_ > 0) fade_in_--;
	if (!level_) return;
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
		if (menu_sel_ != before) SOUND.Play("FxClick");
		int choose = in.hit(BTN_A) ? menu_sel_ : -1;
		if (in.hit(BTN_START) || in.hit(BTN_B)) choose = 0;
		if (in.hit(BTN_X)) choose = 1;
		if (in.hit(BTN_BACK)) choose = 3;
		if (choose == 2) {
			SOUND.Play("FxClick");
			settings_menu_.preview_sound = SOUND.Load("FxSilverStar");
			settings_menu_.open();
		}
		if (choose == 0) Pause(false);
		if (choose == 1) {
			pause_ = false;
			jump_lock_ = true;
			Restart();
			SOUND.Play("FxClick");
		}
		if (choose == 3) {
			SOUND.Play("FxClick");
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
		SOUND.Play("FxClick");
		Restart();
	}
	play_tick(in);
}

void Rb3Game::play_tick(const Input &in) {
	::Button jump_button = settings().jump_button;
	bool jump_held = in.held(jump_button) || (settings().jump_up && in.held(BTN_UP));
	if (jump_lock_ && !jump_held) jump_lock_ = false;
	KEYS.left = in.held(BTN_LEFT);
	KEYS.right = in.held(BTN_RIGHT);
	KEYS.up = !jump_lock_ && jump_held;
	KEYS.down = in.held(BTN_DOWN);

	// a frame: the timelines, the camera's tween, Game.Update (the level, its outcome, the background), the timers
	level_->m_sprite->advance();
	if (background_) background_->advance();
	if (motion_) motion_->advance();
	level_->TweenCamera();
	level_->Update();
	if (level_->isEnd && !clock_stopped_) clock_stopped_ = true; // (ClockDisp.Freeze)
	if (!clock_stopped_) clock_++;
	if (front_) {
		front_->set_x(level_->m_sprite->x() / 2);
		front_->set_y(level_->m_sprite->y() / 2);
	}
	level_->IncrementTimers();
	if (plat::dev_mode && getenv("RB_TRACE"))
		plat::log("rb3 trace: sprite %.1f,%.1f player %.1f,%.1f live %d status %d", level_->m_sprite->x(), level_->m_sprite->y(),
			level_->player->clip->x(), level_->player->clip->y(), level_->player->live, level_->status);
	if (level_->status == LevelStatus::WIN || (plat::dev_mode && in.hit(BTN_RB))) {
		Won();
	} else if (level_->status == LevelStatus::LOSE) {
		plat::log("rb3: level %d lost", levelId);
		SetLevel(levelId);
	}
}

// ------------------------------------------------------------------------------------------------ drawing
static void hud_box(float x, float y, const std::string &text, int align) {
	float w = ui::font.measure(text, 30) + 28;
	float bx = align == 2 ? x - w : x;
	draw_rect(bx, y, w, 44, 0x90FFFFFF);
	ui::font.draw(text, bx + 14, y + 4, 30, 0xFF000000);
}

void Rb3Game::render() {
	gfx::begin_frame(0x000000);
	Matrix v = view();
	if (comic_ != NONE) {
		if (comic_clip_) comic_clip_->render(v, 1, nullptr);
		draw_rect(0, 0, kX, 720, 0xFF000000);
		draw_rect(1280 - kX, 0, kX, 720, 0xFF000000);
		bool done = comic_clip_ && !comic_clip_->is_playing();
		if (comic_ == END || !done) {
			const char *hint = done ? T("(A) Voltar ao launcher", "(A) Back to the launcher", "(A) Volver al launcher") : T("(B) Pular", "(B) Skip", "(B) Saltar");
			ui::font.draw(hint, 640, 684, 24, 0xFFFFFFFF, 1);
		}
		if (leave_t_ > 0) draw_rect(0, 0, 1280, 720, (unsigned)(255 * std::min(1.0f, leave_t_ / (float)kFade)) << 24);
		gfx::end_frame();
		return;
	}
	if (background_) background_->render(v, 1, nullptr);
	if (level_) level_->m_sprite->render(v, 1, nullptr);
	// paused, the game is dimmed as a whole: drawn half transparent piece by piece, the ground that hides things
	// (the saws and the cage's way out under level 20's floor) let them show through
	if (pause_ || quit_) draw_rect(0, 0, 1280, 720, 0x80000000);
	if (motion_) motion_->render(v, 1, nullptr);
	draw_rect(0, 0, kX, 720, 0xFF000000);
	draw_rect(1280 - kX, 0, kX, 720, 0xFF000000);
	// the board: clock, level, score
	float hy = levelId == 20 ? 222 : 12;
	int sec = clock_ / 30;
	char buf[64];
	snprintf(buf, sizeof buf, "%02d:%02d.%02d", sec / 60, sec % 60, (clock_ % 30) * 100 / 30);
	draw_rect(kX + 12, hy, ui::mono.measure(buf, 30) + 28, 46, 0x90FFFFFF);
	ui::mono.draw(buf, kX + 26, hy + 6, 30, 0xFF000000);
	// (the fight of level 20 has its health bars up there: the board goes under them)
	snprintf(buf, sizeof buf, "%s %02d/%02d", T("Fase", "Level", "Nivel"), levelId, TOTAL_LEVELS);
	hud_box(1280 - kX - 12, hy, buf, 2);
	snprintf(buf, sizeof buf, "%s %04d", T("Pontos", "Score", "Puntos"), TotalScore());
	hud_box(1280 - kX - 12, hy + 52, buf, 2);
	std::string hint = T("Pular: ", "Jump: ", "Saltar: ") + jump_keys() +
		T("    X: reiniciar    START: pausa    BACK: sair", "    X: restart    START: pause    BACK: quit", "    X: reiniciar    START: pausa    BACK: salir");
	ui::font.draw(hint, 640, 690, 22, 0x99FFFFFF, 1);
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
	if (fade_in_ > 0) draw_rect(0, 0, 1280, 720, (unsigned)(255 * fade_in_ / (float)kFade) << 24); // from the title
	gfx::end_frame();
}

} // namespace rb3
