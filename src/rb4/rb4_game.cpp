#include "rb4_game.h"
#include "game_state.h"
#include "behaviours.h"
#include "../engine/audio.h"
#include "../engine/gfx.h"
#include "../engine/platform.h"
#include "../engine/settings.h"
#include "../engine/ui.h"
#include "../engine/display.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace rb4 {

static const int kPauseItems = 4;

Game &game() {
	static Game g;
	return g;
}

bool Rb4Game::volume_finished(int volume) {
	char name[16];
	snprintf(name, sizeof name, "rb4v%d", volume);
	std::string s;
	if (!plat::load_save(name, s)) return false;
	const char *d = strstr(s.c_str(), "done=");
	return d && atoi(d + 5) > 0;
}

std::string Rb4Game::save_name() const {
	char buf[16];
	snprintf(buf, sizeof buf, "rb4v%d", volume_);
	return buf;
}

int Rb4Game::saved_level() const {
	std::string s;
	if (!plat::load_save(save_name(), s)) return 0;
	int level = 0;
	sscanf(s.c_str(), "level=%d", &level);
	return level > 1 && level <= kLevels ? level : 0;
}

int Rb4Game::levels_unlocked() const {
	std::string s;
	if (!plat::load_save(save_name(), s)) return 1;
	const char *p;
	if ((p = strstr(s.c_str(), "done=")) && atoi(p + 5) > 0) return kLevels;
	int level = 0, max = 0;
	if ((p = strstr(s.c_str(), "level="))) level = atoi(p + 6);
	if ((p = strstr(s.c_str(), "max="))) max = atoi(p + 4);
	return std::max(1, std::min(kLevels, std::max(level, max)));
}

void Rb4Game::save_progress(int level) {
	if (level > max_) max_ = level;
	char buf[64];
	snprintf(buf, sizeof buf, "level=%d\ndone=%d\nmax=%d\n", level, finished_ ? 1 : 0, max_);
	plat::store_save(save_name(), buf);
}

Rb4Game::~Rb4Game() { delete scene_; }

void Rb4Game::release_assets() { Scene::release_common(); }

bool Rb4Game::start(bool continue_progress) {
	if (!Scene::load_common()) return false;
	std::string s;
	if (plat::load_save(save_name(), s)) {
		const char *d = strstr(s.c_str(), "done=");
		finished_ = d && atoi(d + 5) > 0;
	}
	max_ = levels_unlocked();
	completed_ = exit_ = pause_ = quit_ = false;
	cur_ = continue_progress && saved_level() ? saved_level() : 1;
	if (!continue_progress && chosen_level_ >= 1 && chosen_level_ <= kLevels) cur_ = chosen_level_;
	chosen_level_ = 0;
	if (plat::dev_mode && getenv("RB_LEVEL")) cur_ = std::max(1, std::min(kLevels, atoi(getenv("RB_LEVEL"))));
	game().checkpoint = 0;
	if (plat::dev_mode && getenv("RB_CHECKPOINT")) game().checkpoint = atoi(getenv("RB_CHECKPOINT"));
	SetLevel(cur_);
	jump_lock_ = true;
	// each volume its own tune
	char path[64];
	snprintf(path, sizeof path, "rb4/sounds/game%d.wav", volume_);
	audio::stream_play(path, 0.6f, true);
	return scene_ != nullptr;
}

void Rb4Game::stop() {
	audio::stream_stop();
	delete scene_;
	scene_ = nullptr;
	audio::stop_all();
}

void Rb4Game::SetLevel(int id) {
	delete scene_;
	scene_ = nullptr;
	cur_ = id;
	Game &g = game();
	int keep = g.checkpoint;
	g = Game();
	g.checkpoint = keep;
	g.volume = volume_;
	g.level = id;
	char dir[32];
	snprintf(dir, sizeof dir, "rb4/level%d", g.globalLevel());
	scene_ = new Scene;
	if (!scene_->load(dir)) {
		plat::log("rb4: %s didn't load", dir);
		delete scene_;
		scene_ = nullptr;
		return;
	}
	scene_->start();
	// the first step: Start, the player placed, the camera on it
	scene_->fixed_update();
	scene_->update(0);
	g.camera = g.cameraTarget;
}

void Rb4Game::SetPause(bool p) {
	pause_ = p;
	menu_sel_ = 0;
	game().inputEnabled = !p;
	if (!p) jump_lock_ = true;
}

void Rb4Game::tick(const Input &in) {
	audio::stream_update();
	if (!scene_) {
		if (in.hit(BTN_B) || in.hit(BTN_BACK)) exit_ = true;
		return;
	}
	Game &g = game();
	if (completed_) {
		if (++end_frames_ > 60 * 4 || in.hit(BTN_A) || in.hit(BTN_START)) exit_ = true;
		return;
	}
	if (quit_) {
		if (in.hit(BTN_A)) {
			exit_ = true;
			g.checkpoint = 0;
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
		if (in.hit(BTN_UP)) menu_sel_ = (menu_sel_ + kPauseItems - 1) % kPauseItems;
		if (in.hit(BTN_DOWN)) menu_sel_ = (menu_sel_ + 1) % kPauseItems;
		int choose = in.hit(BTN_A) ? menu_sel_ : -1;
		if (in.hit(BTN_START) || in.hit(BTN_B)) choose = 0;
		if (in.hit(BTN_X)) choose = 1;
		if (in.hit(BTN_BACK)) choose = 3;
		if (choose == 2) {
			settings_menu_.preview_sound = audio::load("rb4/sounds/pl_jump1.wav");
			settings_menu_.open();
		}
		if (choose == 0) SetPause(false);
		if (choose == 1) {
			SetPause(false);
			SetLevel(cur_);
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
		quit_ = true;
		return;
	}
	if (in.hit(BTN_X)) {
		SetLevel(cur_); // from the last checkpoint reached
		return;
	}

	// the pad, as the game's PlayerInput reads it
	Button jump_button = settings().jump_button;
	bool jump_up = settings().jump_up;
	bool jump_held = in.held(jump_button) || (jump_up && in.held(BTN_UP));
	if (jump_lock_ && !jump_held) jump_lock_ = false;
	g.jump = !jump_lock_ && jump_held;
	g.moveAxis = (in.held(BTN_RIGHT) ? 1.0f : 0.0f) - (in.held(BTN_LEFT) ? 1.0f : 0.0f);

	scene_->fixed_update();
	scene_->update(scene_->dt);
	update_camera(false);

	if (g.passed || (plat::dev_mode && in.hit(BTN_RB))) {
		if (g.passed && g.passDelay > 0) {
			g.passDelay -= scene_->dt;
			return;
		}
		plat::log("rb4: level %d won (%d/%d stars)", cur_, g.stars, g.starsTotal);
		g.checkpoint = 0;
		++cur_;
		if (cur_ <= kLevels) {
			save_progress(cur_);
			SetLevel(cur_);
		} else {
			cur_ = kLevels;
			finished_ = true;
			save_progress(1);
			completed_ = true;
			end_frames_ = 0;
		}
	} else if (g.failed) {
		g.failDelay -= scene_->dt;
		if (g.failDelay <= 0) {
			plat::log("rb4: level %d lost", cur_);
			SetLevel(cur_);
		}
	}
}

void Rb4Game::update_camera(bool snap) {
	Game &g = game();
	if (snap) g.camera = g.cameraTarget;
	(void)snap;
}

void Rb4Game::render() {
	gfx::begin_frame(0x8ED8F8);
	Game &g = game();
	if (scene_) {
		float sx = 0, sy = 0;
		if (g.shake > 0) {
			sx = ((rand() % 200) - 100) * 0.001f * g.shake;
			sy = ((rand() % 200) - 100) * 0.001f * g.shake;
		}
		scene_->render(g.camera.x + sx, g.camera.y + sy, g.cameraSize);
	}
	if (pause_ || quit_) draw_rect(0, 0, 1280, 720, 0x80000000);
	char buf[64];
	snprintf(buf, sizeof buf, "%s %02d/%02d", T("Fase", "Level", "Nivel"), cur_, kLevels);
	float bw = ui::font.measure(buf, 30) + 28;
	draw_rect(1260 - bw, 18, bw, 44, 0x90FFFFFF);
	ui::font.draw(buf, 1260 - bw + 14, 22, 30, 0xFF000000);
	if (g.starsTotal > 0) {
		snprintf(buf, sizeof buf, "%s %d/%d", T("Estrelas", "Stars", "Estrellas"), g.stars, g.starsTotal);
		float sw = ui::font.measure(buf, 30) + 28;
		draw_rect(20, 18, sw, 44, 0x90FFFFFF);
		ui::font.draw(buf, 34, 22, 30, 0xFF000000);
	}
	// the ball's hearts, and the boss's when there's one
	auto hearts = [](GameObject *o, int full, int empty, float x, float y, int dirx) {
		CharacterHealth *h = o && !o->destroyed ? o->get<CharacterHealth>() : nullptr;
		if (!h) return;
		const float ppu = 100, col[4] = {1, 1, 1, 1};
		for (int i = 0; i < h->maxHealth; i++) {
			float px = x + dirx * i * 52;
			Affine m = Affine::trs((px - 640) / ppu, (360 - y) / ppu, 0, 0.75f, 0.75f);
			draw_sprite(&Scene::common_lib(), i < h->health ? full : empty, 0, m, col, 0, 0, ppu);
		}
	};
	if (scene_) {
		hearts(g.player, 86, 87, 40 + (g.starsTotal > 0 ? 0 : 0), 100, 1);
		hearts(g.boss, 84, 85, 1240, 100, -1);
	}
	std::string hint = T("Pular: ", "Jump: ", "Saltar: ") + jump_keys() +
		T("    X: reiniciar    START: pausa    BACK: sair", "    X: restart    START: pause    BACK: quit",
		  "    X: reiniciar    START: pausa    BACK: salir");
	ui::font.draw(hint, 640, 690, 24, 0x99222222, 1);
	if (!scene_) {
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
		ui::panel(290, 220, 700, 260);
		snprintf(buf, sizeof buf, "%s %d %s", T("Volume", "Volume", "Volumen"), volume_, T("conclu\xC3\xAD" "do!", "complete!", "completado!"));
		ui::font.draw(buf, 640, 250, 56, 0xFFD00000, 1);
		ui::font.draw(T("Agora voc\xC3\xAA pode escolher qualquer fase!", "Now you can choose any level!", "\xC2\xA1" "Ahora puedes elegir cualquier nivel!"), 640, 360, 30, 0xFF1A2A55, 1);
	}
	gfx::end_frame();
}

} // namespace rb4
