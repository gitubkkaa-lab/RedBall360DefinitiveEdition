#include "rb1_game.h"
#include "../engine/audio.h"
#include "../engine/display.h"
#include "../engine/gfx.h"
#include "../engine/platform.h"
#include "../engine/settings.h"
#include "../engine/ui.h"
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <cstring>
#include <string>

namespace rb1 {

// continue, restart, settings, quit. The sound has no switch of its own: the settings' volumes are it.
static const int kPauseItems = 4;

static int load_sound(const char *name) { return audio::load(std::string("rb1/sounds/") + name + ".wav"); }

int Rb1Game::saved_level() const {
	std::string s;
	if (!plat::load_save("rb1", s)) return 0;
	int level = 0;
	sscanf(s.c_str(), "level=%d", &level);
	return level > 1 && level <= kLevels ? level : 0;
}

// "done=1" once the last level is won. A best time also means the whole game was won (saves from before
// the flag existed).
static bool save_says_finished(const std::string &s) {
	const char *d = strstr(s.c_str(), "done=");
	if (d && atoi(d + 5) > 0) return true;
	const char *b = strstr(s.c_str(), "best=");
	return b && atoi(b + 5) > 0;
}

// the level select: every level once the game was won, else up to the furthest reached ("max=", or the saved level
// in saves from before it)
int Rb1Game::levels_unlocked() const {
	std::string s;
	if (!plat::load_save("rb1", s)) return 1;
	if (save_says_finished(s)) return kLevels;
	int level = 0, max = 0;
	const char *p;
	if ((p = strstr(s.c_str(), "level="))) level = atoi(p + 6);
	if ((p = strstr(s.c_str(), "max="))) max = atoi(p + 4);
	return std::max(1, std::min(kLevels, std::max(level, max)));
}

void Rb1Game::save_progress(int level) {
	if (level > max_) max_ = level;
	char buf[96];
	snprintf(buf, sizeof buf, "level=%d\nbest=%d\ndone=%d\nmax=%d\n", level, best_frames_, finished_ ? 1 : 0, max_);
	plat::store_save("rb1", buf);
}

bool Rb1Game::load_assets() {
	if (!lib_.load("rb1")) return false;
	snd.ballDie = load_sound("BallDieSound");
	snd.ballJump = load_sound("BallJumpSound");
	snd.ballDown = load_sound("BallDownSound");
	snd.level = load_sound("LevelSound");
	snd.checkBox = load_sound("CheckBoxSound");
	snd.jumpPlatform = load_sound("JumpPlatformSound");
	snd.car = load_sound("CarSound");
	snd.train = load_sound("TrainSound");
	snd.bell = load_sound("sfxBell");
	snd.gameLoop = load_sound("GameLoop1");
	return true;
}

Library &Rb1Game::shared_library() {
	static Library lib;
	return lib;
}

static bool loaded = false; // the library and the sounds, kept between plays

void Rb1Game::release_assets() {
	if (!loaded) return;
	for (int *id : {&snd.ballDie, &snd.ballJump, &snd.ballDown, &snd.level, &snd.checkBox, &snd.jumpPlatform, &snd.car, &snd.train,
			 &snd.bell, &snd.gameLoop}) {
		if (*id) audio::unload(*id);
		*id = 0;
	}
	shared_library().unload();
	loaded = false;
}

bool Rb1Game::start(bool continue_progress) {
	if (!loaded && !load_assets()) return false;
	loaded = true;
	music_ = 0;
	sky_ = DisplayObject::create(&lib_, 723);
	if (sky_) {
		sky_->set_x(275);
		sky_->set_y(200);
	}
	std::string s;
	if (plat::load_save("rb1", s)) {
		const char *b = strstr(s.c_str(), "best=");
		if (b) best_frames_ = atoi(b + 5);
		finished_ = save_says_finished(s);
	}
	max_ = levels_unlocked();
	completed_ = exit_ = pause_ = quit_ = false;
	soundIs = true;
	// Game(): the clock runs from the level entered; level 1 starts it on the first key
	Level::beginFlag = true;
	Level::lastCheckNum = 0;
	ResetLevelStatics();
	m_currId = continue_progress && saved_level() ? saved_level() : 1;
	if (!continue_progress && chosen_level_ >= 1 && chosen_level_ <= kLevels) m_currId = chosen_level_;
	chosen_level_ = 0;
	entered = m_currId;
	// developer mode: start at a checkpoint (RB_CHECKPOINT=n), to test a level's later parts
	if (plat::dev_mode && getenv("RB_CHECKPOINT")) Level::lastCheckNum = atoi(getenv("RB_CHECKPOINT"));
	clockDisp.lastLevelCompleted = 0;
	clockDisp.reset();
	if (entered != 1) clockDisp.unpause();
	SetLevel(m_currId);
	jump_lock_ = true; // the A that confirmed "jogar/continuar" is still down
	return true;
}

void Rb1Game::stop() {
	audio::stop(music_);
	music_ = 0;
	delete level_;
	level_ = nullptr;
	delete sky_;
	sky_ = nullptr;
	audio::stop_all(); // the sounds and the library stay loaded for the next time
}

void Rb1Game::SetLevel(int id) {
	delete level_;
	level_ = nullptr;
	m_currId = id;
	level_ = CreateLevel(&lib_, id);
}

// R: restart the level (from the last checkpoint)
void Rb1Game::Restart() {
	SetLevel(m_currId);
	if (m_currId == entered && Level::lastCheckNum == 0) {
		clockDisp.reset();
		if (m_currId != 1) clockDisp.unpause();
		Level::beginFlag = true;
	}
}

void Rb1Game::SetPause(bool p) {
	pause_ = p;
	menu_sel_ = 0;
	if (pause_) {
		level_->OutControl();
		beforePauseSoundIs = soundIs;
	} else {
		level_->SetControl();
		jump_lock_ = true; // the A that chose "continuar" must not make the ball jump
	}
}

void Rb1Game::tick(const Input &in) {
	if (!level_) return;
	// background music, at the settings' music volume
	if (!audio::playing(music_)) music_ = audio::play(snd.gameLoop, 0.45f, 0, 0, audio::GROUP_MUSIC);
	if (completed_) {
		if (++finish_frames_ > 31 * 4 || in.hit(BTN_A) || in.hit(BTN_START)) exit_ = true;
		return;
	}
	if (quit_) {
		if (in.hit(BTN_A)) {
			exit_ = true; // Game.ExitGame
			Level::lastCheckNum = 0;
			ResetLevelStatics();
		}
		if (in.hit(BTN_B) || in.hit(BTN_BACK)) {
			quit_ = false;
			level_->SetControl();
			jump_lock_ = true;
		}
		return;
	}
	if (pause_) {
		if (settings_menu_.is_open()) {
			settings_menu_.tick(in);
			return;
		}
		if (in.hit(BTN_UP)) menu_sel_ = (menu_sel_ + kPauseItems - 1) % kPauseItems;
		if (in.hit(BTN_DOWN)) menu_sel_ = (menu_sel_ + 1) % kPauseItems;
		int choose = in.hit(BTN_A) ? menu_sel_ : -1;
		if (in.hit(BTN_START) || in.hit(BTN_B)) choose = 0;
		if (in.hit(BTN_X)) choose = 1;
		if (in.hit(BTN_BACK)) choose = 3;
		if (choose == 2) {
			settings_menu_.preview_sound = snd.ballJump;
			settings_menu_.open();
		}
		if (choose == 0) SetPause(false);
		if (choose == 1) {
			SetPause(false);
			Restart();
		}
		if (choose == 3) {
			pause_ = false;
			quit_ = true;
		}
		return;
	}
	if (in.hit(BTN_START)) {
		SetPause(true);
		return;
	}
	if (in.hit(BTN_BACK)) {
		level_->OutControl();
		quit_ = true;
		return;
	}
	if (in.hit(BTN_X)) Restart();

	// keyboard events, as the level listened for them. The jump: the button the settings chose, and up (stick or
	// d-pad) if they say so.
	Button jump_button = settings().jump_button;
	bool jump_up = settings().jump_up;
	bool jump_held = in.held(jump_button) || (jump_up && in.held(BTN_UP));
	bool jump_hit = in.hit(jump_button) || (jump_up && in.hit(BTN_UP));
	// a jump button still held from a menu confirm counts only once it is released and pressed again
	if (jump_lock_ && !jump_held) jump_lock_ = false;
	bool jump_now = !jump_lock_ && jump_held;
	if (in.hit(BTN_LEFT)) level_->KeyDown(Level::KEY_LEFT);
	if (in.hit(BTN_RIGHT)) level_->KeyDown(Level::KEY_RIGHT);
	if (jump_hit && jump_now) level_->KeyDown(Level::KEY_UP);
	if (!in.held(BTN_LEFT)) level_->KeyUp(Level::KEY_LEFT);
	if (!in.held(BTN_RIGHT)) level_->KeyUp(Level::KEY_RIGHT);
	if (!jump_now) level_->KeyUp(Level::KEY_UP);
	// a level started while a direction is held still moves, as key repeat did in Flash
	if (in.held(BTN_LEFT)) level_->KeyDown(Level::KEY_LEFT);
	if (in.held(BTN_RIGHT)) level_->KeyDown(Level::KEY_RIGHT);
	if (jump_now) level_->KeyDown(Level::KEY_UP);

	level_->m_sprite->advance();
	clockDisp.Update();
	level_->Update();
	if (level_->Win() || (plat::dev_mode && in.hit(BTN_RB))) {
		plat::log("rb1: level %d won at %s", m_currId, clockDisp.text.c_str());
		++m_currId;
		Level::lastCheckNum = 0;
		if (m_currId <= kLevels) {
			save_progress(m_currId);
			SetLevel(m_currId);
		} else {
			// the whole game in one run: keep the best time
			if (entered == 1 && (best_frames_ == 0 || clockDisp.frames < best_frames_)) best_frames_ = clockDisp.frames;
			finished_ = true;
			save_progress(1);
			completed_ = true;
			finish_frames_ = 0;
			ResetLevelStatics();
		}
	} else if (level_->Lose()) {
		plat::log("rb1: level %d lost", m_currId);
		SetLevel(m_currId);
	}
}

void Rb1Game::render() {
	gfx::begin_frame(0x000000);
	Matrix view = ui::stage_view();
	if (sky_) sky_->render(view, 1, nullptr);
	if (level_) level_->m_sprite->render(view, (pause_ || quit_) ? 0.5f : 1.0f, nullptr);
	float s = ui::kStageScale;
	// ClockDisp: in Flash at (30, 29) over the level; here in the corner, clear of level titles
	(void)s;
	draw_rect(20, 18, ui::mono.measure(clockDisp.text, 30) + 28, 46, 0x90FFFFFF);
	ui::mono.draw(clockDisp.text, 34, 24, 30, 0xFF000000);
	char buf[64];
	// the level counter as all the port's: "Fase 05/12", and the last five as "Bônus 01/05"
	int id = m_currId > kLevels ? kLevels : m_currId, main = kLevels - bonus_count();
	if (id > main) snprintf(buf, sizeof buf, "%s %02d/%02d", T("B\xC3\xB4nus", "Bonus", "Extra"), id - main, bonus_count());
	else snprintf(buf, sizeof buf, "%s %02d/%02d", T("Fase", "Level", "Nivel"), id, main);
	float bw = ui::font.measure(buf, 30) + 28;
	draw_rect(1260 - bw, 18, bw, 44, 0x90FFFFFF);
	ui::font.draw(buf, 1260 - bw + 14, 22, 30, 0xFF000000);
	std::string hint = T("Pular: ", "Jump: ", "Saltar: ") + jump_keys() +
		T("    X: reiniciar    START: pausa    BACK: sair", "    X: restart    START: pause    BACK: quit",
		  "    X: reiniciar    START: pausa    BACK: salir");
	ui::font.draw(hint, 640, 690, 24, 0x99222222, 1);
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
		ui::panel(290, 200, 700, 320);
		ui::font.draw(T("Red Ball conclu\xC3\xAD" "do!", "Red Ball complete!", "\xC2\xA1Red Ball completado!"), 640, 230, 56, 0xFFD00000, 1);
		ui::font.draw(clockDisp.text, 640, 330, 44, 0xFF000000, 1);
		if (best_frames_) ui::font.draw(T("Melhor tempo: ", "Best time: ", "Mejor tiempo: ") + ClockDisp::cvt(best_frames_), 640, 400, 34, 0xFF333333, 1);
		ui::font.draw(T("Agora voc\xC3\xAA pode escolher qualquer fase!", "Now you can choose any level!", "\xC2\xA1" "Ahora puedes elegir cualquier nivel!"), 640, 455, 30, 0xFF1A2A55, 1);
	}
	gfx::end_frame();
}

} // namespace rb1
