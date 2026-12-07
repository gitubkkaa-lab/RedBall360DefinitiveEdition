#include "w2_game.h"
#include "rb1_game.h"
#include "../engine/audio.h"
#include "../engine/gfx.h"
#include "../engine/platform.h"
#include "../engine/settings.h"
#include "../engine/ui.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace rb1 {

static const int kPauseItems = 4;
static bool loaded = false;

static int load_sound(const char *name) { return audio::load(std::string("rb1/sounds/") + name + ".wav"); }

bool W2Game::world1_finished() {
	std::string s;
	if (!plat::load_save("rb1", s)) return false;
	const char *d = strstr(s.c_str(), "done=");
	if (d && atoi(d + 5) > 0) return true;
	const char *b = strstr(s.c_str(), "best=");
	return b && atoi(b + 5) > 0;
}

int W2Game::saved_level() const {
	std::string s;
	if (!plat::load_save("rb1w2", s)) return 0;
	int level = 0;
	sscanf(s.c_str(), "level=%d", &level);
	return level > 1 && level <= kLevels ? level : 0;
}

int W2Game::levels_unlocked() const {
	std::string s;
	if (!plat::load_save("rb1w2", s)) return 1;
	const char *p;
	if ((p = strstr(s.c_str(), "done=")) && atoi(p + 5) > 0) return kLevels;
	int level = 0, max = 0;
	if ((p = strstr(s.c_str(), "level="))) level = atoi(p + 6);
	if ((p = strstr(s.c_str(), "max="))) max = atoi(p + 4);
	return std::max(1, std::min(kLevels, std::max(level, max)));
}

void W2Game::save_progress(int level) {
	if (level > max_) max_ = level;
	char buf[64];
	snprintf(buf, sizeof buf, "level=%d\ndone=%d\nmax=%d\n", level, finished_ ? 1 : 0, max_);
	plat::store_save("rb1w2", buf);
}

Library &W2Game::shared_library() {
	static Library lib;
	return lib;
}

void W2Game::release_assets() {
	if (!loaded) return;
	for (int *id : {&snd.ballDie, &snd.ballJump, &snd.ballDown, &snd.level, &snd.checkBox, &snd.jumpPlatform, &snd.gameLoop}) {
		if (*id) audio::unload(*id);
		*id = 0;
	}
	shared_library().unload();
	loaded = false;
}

bool W2Game::start(bool continue_progress) {
	if (!loaded) {
		Rb1Game::release_assets(); // World 1's sounds are the same ones: loaded once, here
		if (!lib_.load("rb1w2")) return false;
		// World 2 plays World 1's sounds (the Unity edition's are the same clips)
		snd.ballDie = load_sound("BallDieSound");
		snd.ballJump = load_sound("BallJumpSound");
		snd.ballDown = load_sound("BallDownSound");
		snd.level = load_sound("LevelSound");
		snd.checkBox = load_sound("CheckBoxSound");
		snd.jumpPlatform = load_sound("JumpPlatformSound");
		snd.gameLoop = load_sound("GameLoop1");
		loaded = true;
	}
	music_ = 0;
	std::string s;
	if (plat::load_save("rb1w2", s)) {
		const char *d = strstr(s.c_str(), "done=");
		finished_ = d && atoi(d + 5) > 0;
	}
	max_ = levels_unlocked();
	completed_ = exit_ = pause_ = quit_ = false;
	soundIs = true;
	W2Level::highestCheckpointReached = 1;
	m_currId = continue_progress && saved_level() ? saved_level() : 1;
	if (!continue_progress && chosen_level_ >= 1 && chosen_level_ <= kLevels) m_currId = chosen_level_;
	chosen_level_ = 0;
	if (plat::dev_mode && getenv("RB_CHECKPOINT")) W2Level::highestCheckpointReached = atoi(getenv("RB_CHECKPOINT"));
	SetLevel(m_currId);
	jump_lock_ = true;
	return level_ != nullptr;
}

void W2Game::stop() {
	audio::stop(music_);
	music_ = 0;
	delete level_;
	level_ = nullptr;
	audio::stop_all();
}

void W2Game::SetLevel(int id) {
	delete level_;
	m_currId = id;
	level_ = new W2Level(&lib_, id);
	if (!level_->ok()) plat::log("rb1w2: level %d didn't load", id);
}

void W2Game::SetPause(bool p) {
	pause_ = p;
	menu_sel_ = 0;
	if (pause_) level_->OutControl();
	else {
		level_->SetControl();
		jump_lock_ = true;
	}
}

void W2Game::tick(const Input &in) {
	if (!level_) return;
	if (!audio::playing(music_)) music_ = audio::play(snd.gameLoop, 0.45f, 0, 0, audio::GROUP_MUSIC);
	if (completed_) {
		if (++finish_frames_ > 31 * 4 || in.hit(BTN_A) || in.hit(BTN_START)) exit_ = true;
		return;
	}
	if (quit_) {
		if (in.hit(BTN_A)) {
			exit_ = true;
			W2Level::highestCheckpointReached = 1;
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
			SetLevel(m_currId);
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
	if (in.hit(BTN_X)) SetLevel(m_currId); // from the last checkpoint reached

	Button jump_button = settings().jump_button;
	bool jump_up = settings().jump_up;
	bool jump_held = in.held(jump_button) || (jump_up && in.held(BTN_UP));
	bool jump_hit = in.hit(jump_button) || (jump_up && in.hit(BTN_UP));
	if (jump_lock_ && !jump_held) jump_lock_ = false;
	bool jump_now = !jump_lock_ && jump_held;
	if (in.hit(BTN_LEFT)) level_->KeyDown(W2Level::KEY_LEFT);
	if (in.hit(BTN_RIGHT)) level_->KeyDown(W2Level::KEY_RIGHT);
	if (jump_hit && jump_now) level_->KeyDown(W2Level::KEY_UP);
	if (!in.held(BTN_LEFT)) level_->KeyUp(W2Level::KEY_LEFT);
	if (!in.held(BTN_RIGHT)) level_->KeyUp(W2Level::KEY_RIGHT);
	if (!jump_now) level_->KeyUp(W2Level::KEY_UP);
	if (in.held(BTN_LEFT)) level_->KeyDown(W2Level::KEY_LEFT);
	if (in.held(BTN_RIGHT)) level_->KeyDown(W2Level::KEY_RIGHT);
	if (jump_now) level_->KeyDown(W2Level::KEY_UP);

	level_->Update();
	if (level_->Win() || (plat::dev_mode && in.hit(BTN_RB))) {
		plat::log("rb1w2: level %d won", m_currId);
		W2Level::highestCheckpointReached = 1;
		++m_currId;
		if (m_currId <= kLevels) {
			save_progress(m_currId);
			SetLevel(m_currId);
		} else {
			m_currId = kLevels;
			finished_ = true;
			save_progress(1);
			completed_ = true;
			finish_frames_ = 0;
		}
	} else if (level_->Lose()) {
		plat::log("rb1w2: level %d lost", m_currId);
		SetLevel(m_currId);
	}
}

void W2Game::render() {
	gfx::begin_frame(0x000000);
	if (level_) {
		level_->render_background();
		level_->render(Matrix());
	}
	if (pause_ || quit_) draw_rect(0, 0, 1280, 720, 0x80000000);
	char buf[64];
	// the level counter as all the port's: "Fase 03/16"
	snprintf(buf, sizeof buf, "%s %02d/%02d", T("Fase", "Level", "Nivel"), m_currId, kLevels);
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
		ui::panel(290, 220, 700, 260);
		ui::font.draw(T("Mundo 2 conclu\xC3\xAD" "do!", "World 2 complete!", "\xC2\xA1Mundo 2 completado!"), 640, 250, 56, 0xFFD00000, 1);
		ui::font.draw(T("Agora voc\xC3\xAA pode escolher qualquer fase!", "Now you can choose any level!", "\xC2\xA1" "Ahora puedes elegir cualquier nivel!"), 640, 360, 30, 0xFF1A2A55, 1);
	}
	gfx::end_frame();
}

} // namespace rb1
