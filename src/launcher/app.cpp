#include "app.h"
#include "../engine/audio.h"
#include "../engine/display.h"
#include "../engine/gfx.h"
#include "../engine/module.h"
#include "../engine/platform.h"
#include "../engine/ui.h"
#include "../rb1/rb1_game.h"
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

namespace app {

struct GameEntry {
	const char *title;
	const char *subtitle;
	GameModule *(*make)(); // nullptr: not ported yet ("EM BREVE")
};

static GameModule *make_rb1() { return new rb1::Rb1Game(); }

// The order the games are played in.
static const GameEntry kGames[] = {
	{"Red Ball", "17 fases", make_rb1},
	{"Red Ball 2", "", nullptr},
	{"Red Ball 3", "", nullptr},
	{"Red Ball 4", "Volume 1", nullptr},
	{"Red Ball 4", "Volume 2", nullptr},
	{"Red Ball 4", "Volume 3", nullptr},
};
static const int kCount = sizeof kGames / sizeof kGames[0];

enum State { LAUNCHER, LOGIN, LOGIN_LOADING, CONTINUE_PROMPT, LEVEL_SELECT, PLAYING, COUNTDOWN };

static State state = LAUNCHER;
static int sel = 0;
static std::unique_ptr<GameModule> game;
static int current = -1;
static int countdown_ticks = 0, next_game = 0;
static int message_ticks = 0;
static std::string message;
static int t = 0;
// the prompt shown before a game with progress: what it offers
static int prompt_saved = 0, prompt_levels = 0, level_sel = 0;
static bool prompt_select = false;
static const int kLevelCols = 6;
// the account menu: saves belong to the profile chosen there
static int login_sel = 0;
static int login_next = -1; // the game to go on to once the profile's saves are loaded; -1: back to the launcher
static ui::Tex sky, card_rb1, card_locked;
static const int kCountdown = 60 * 10; // ten seconds at 60 ticks/s

bool init() {
	bool ok = ui::font.load("common/ui") && ui::mono.load("common/mono");
	ui::load_texture("launcher/sky.png", sky);
	ui::load_texture("launcher/card_rb1.png", card_rb1);
	ui::load_texture("launcher/card_locked.png", card_locked);
	return ok;
}

static void flash(const std::string &m) {
	message = m;
	message_ticks = 150;
}

static std::string full_title(int i) {
	std::string s = kGames[i].title;
	if (kGames[i].subtitle[0] && kGames[i].make == nullptr) s += std::string(" - ") + kGames[i].subtitle;
	return s;
}

static void launch(int i, bool continue_progress, int level = 0) {
	game.reset(kGames[i].make());
	if (level > 0) game->choose_level(level);
	if (!game->start(continue_progress)) {
		game->stop();
		game.reset();
		flash("Arquivos de " + full_title(i) + " n\xC3\xA3o encontrados na pasta data");
		state = LAUNCHER;
		return;
	}
	current = i;
	sel = i;
	state = PLAYING;
}

static void select(int i) {
	if (!kGames[i].make) {
		flash(full_title(i) + " chega em breve!");
		return;
	}
	std::unique_ptr<GameModule> probe(kGames[i].make());
	prompt_saved = probe->saved_level();
	prompt_select = probe->level_select_unlocked() && probe->level_count() > 1;
	prompt_levels = probe->level_count();
	if (prompt_saved > 0 || prompt_select) {
		level_sel = prompt_saved > 0 ? prompt_saved - 1 : 0;
		state = CONTINUE_PROMPT;
		return;
	}
	launch(i, false);
}

static void open_login(int next) {
	login_next = next;
	login_sel = 0;
	std::vector<plat::Profile> list = plat::profiles();
	std::string cur = plat::profile_name();
	for (size_t i = 0; i < list.size(); i++)
		if (list[i].name == cur) login_sel = (int)i;
	state = LOGIN;
}

// A on a game's card: its saves are the player's, so a profile comes first
static void enter_game(int i) {
	if (kGames[i].make && plat::profile_state() != plat::PROFILE_READY) open_login(i);
	else select(i);
}

static void end_game() {
	bool done = game->completed();
	game->stop();
	game.reset();
	audio::stop_all();
	if (done && current + 1 < kCount) {
		next_game = current + 1;
		countdown_ticks = kCountdown;
		state = COUNTDOWN;
	} else {
		if (done) flash("Voc\xC3\xAA terminou todos os jogos!");
		state = LAUNCHER;
	}
}

void tick(const Input &in) {
	t++;
	if (message_ticks > 0) message_ticks--;
	plat::ProfileState profile = plat::profile_state(); // also moves the saves' loading and writing along
	if (plat::system_ui_open()) return;                // the Guide or the sign-in dialog has the controller
	switch (state) {
	case PLAYING:
		game->tick(in);
		if (game->wants_exit()) end_game();
		break;
	case LAUNCHER: {
		int col = sel % 3, row = sel / 3;
		if (in.hit(BTN_LEFT)) col = (col + 2) % 3;
		if (in.hit(BTN_RIGHT)) col = (col + 1) % 3;
		if (in.hit(BTN_UP) || in.hit(BTN_DOWN)) row = 1 - row;
		if (in.hit(BTN_LB)) sel = (sel + kCount - 1) % kCount;
		else if (in.hit(BTN_RB)) sel = (sel + 1) % kCount;
		else sel = row * 3 + col;
		if (in.hit(BTN_A) || in.hit(BTN_START)) enter_game(sel);
		else if (in.hit(BTN_Y)) open_login(-1);
		break;
	}
	case LOGIN: {
		std::vector<plat::Profile> list = plat::profiles();
		int n = (int)list.size();
		if (login_sel >= n) login_sel = n > 0 ? n - 1 : 0;
		if (n > 0 && in.hit(BTN_UP)) login_sel = (login_sel + n - 1) % n;
		if (n > 0 && in.hit(BTN_DOWN)) login_sel = (login_sel + 1) % n;
		if (in.hit(BTN_A) && n > 0) {
			plat::choose_profile(list[login_sel].slot);
			state = LOGIN_LOADING;
		} else if (in.hit(BTN_X) && plat::can_sign_in()) {
			plat::show_sign_in();
		} else if (in.hit(BTN_B) || in.hit(BTN_BACK)) {
			state = LAUNCHER;
		}
		break;
	}
	case LOGIN_LOADING:
		if (profile == plat::PROFILE_READY) {
			flash("Ol\xC3\xA1, " + plat::profile_name() + "!");
			if (login_next >= 0) select(login_next);
			else state = LAUNCHER;
		} else if (profile == plat::PROFILE_FAILED) {
			flash("N\xC3\xA3o foi poss\xC3\xADvel abrir o save dessa conta");
			state = LOGIN;
		} else if (profile == plat::PROFILE_NONE) {
			state = LOGIN;
		}
		break;
	case CONTINUE_PROMPT:
		if (in.hit(BTN_A)) launch(sel, prompt_saved > 0);
		else if (in.hit(BTN_X)) launch(sel, false);
		else if (in.hit(BTN_Y) && prompt_select) state = LEVEL_SELECT;
		else if (in.hit(BTN_B) || in.hit(BTN_BACK)) state = LAUNCHER;
		break;
	case LEVEL_SELECT: {
		int n = prompt_levels;
		if (in.hit(BTN_LEFT)) level_sel = (level_sel + n - 1) % n;
		if (in.hit(BTN_RIGHT)) level_sel = (level_sel + 1) % n;
		if (in.hit(BTN_UP) && level_sel - kLevelCols >= 0) level_sel -= kLevelCols;
		if (in.hit(BTN_DOWN)) level_sel = level_sel + kLevelCols < n ? level_sel + kLevelCols : n - 1;
		if (in.hit(BTN_LB)) level_sel = 0;
		if (in.hit(BTN_RB)) level_sel = n - 1;
		if (in.hit(BTN_A) || in.hit(BTN_START)) launch(sel, false, level_sel + 1);
		else if (in.hit(BTN_B) || in.hit(BTN_BACK)) state = CONTINUE_PROMPT;
		break;
	}
	case COUNTDOWN:
		if (in.hit(BTN_B) || in.hit(BTN_BACK)) {
			sel = next_game;
			state = LAUNCHER;
			break;
		}
		if (in.hit(BTN_A) || in.hit(BTN_START)) countdown_ticks = 0;
		if (--countdown_ticks <= 0) {
			sel = next_game;
			if (kGames[next_game].make) {
				launch(next_game, false);
			} else {
				flash(full_title(next_game) + " chega em breve! Fique ligado.");
				state = LAUNCHER;
			}
		}
		break;
	}
}

static void card(int i, float x, float y, float w, float h, bool focused) {
	const GameEntry &g = kGames[i];
	if (focused) {
		float pulse = 0.5f + 0.5f * sinf(t * 0.12f);
		draw_rect(x - 8, y - 8, w + 16, h + 16, 0xFFFFD000 | (unsigned)(155 + 100 * pulse) << 24);
	}
	draw_rect(x + 6, y + 8, w, h, 0x60000000);
	ui::draw_tex(g.make ? card_rb1 : card_locked, x, y, w, h);
	// title strip
	draw_rect(x, y + h - 62, w, 62, 0xC0101830);
	ui::font.draw(g.title, x + 16, y + h - 58, 34, 0xFFFFFFFF);
	if (g.subtitle[0]) ui::font.draw(g.subtitle, x + w - 16, y + h - 50, 26, 0xFFFFD27A, 2);
	char n[16];
	snprintf(n, sizeof n, "%d", i + 1);
	draw_rect(x, y, 46, 46, 0xE0D00000);
	ui::font.draw(n, x + 23, y + 2, 34, 0xFFFFFFFF, 1);
	if (!g.make) {
		draw_rect(x, y + h / 2 - 62, w, 64, 0xE0D00000);
		draw_rect(x, y + h / 2 - 62, w, 3, 0xFFFFFFFF);
		draw_rect(x, y + h / 2 - 1, w, 3, 0xFFFFFFFF);
		ui::font.draw("EM BREVE", x + w / 2, y + h / 2 - 60, 48, 0xFFFFFFFF, 1);
	}
}

static void launcher_screen() {
	ui::draw_tex(sky, 0, 0, 1280, 720);
	ui::font.draw("RED BALL", 640, 10, 72, 0xFFD00000, 1);
	ui::font.draw("360 Definitive Edition", 640, 82, 32, 0xFF1A2A55, 1);
	std::string who = plat::profile_name();
	if (!who.empty()) {
		ui::font.draw("Conta: " + who, 1250, 18, 30, 0xFF1A2A55, 2);
		ui::font.draw("(Y) Trocar de conta", 1250, 54, 24, 0xFF333333, 2);
	} else {
		ui::font.draw("Nenhuma conta", 1250, 18, 30, 0xFF1A2A55, 2);
		ui::font.draw("(Y) Escolher conta", 1250, 54, 24, 0xFF333333, 2);
	}
	const float w = 352, h = 220, gap = 42, x0 = (1280 - 3 * w - 2 * gap) / 2;
	for (int i = 0; i < kCount; i++) {
		float x = x0 + (i % 3) * (w + gap), y = 140 + (i / 3) * (h + 36);
		card(i, x, y, w, h, i == sel && state == LAUNCHER);
	}
	ui::font.draw("Os jogos seguem em ordem: ao terminar um, o pr\xC3\xB3ximo come\xC3\xA7" "a.", 640, 632, 26, 0xFF1A2A55, 1);
	ui::font.draw("(A) Jogar     Direcional: escolher", 640, 666, 28, 0xFF000000, 1);
}

void render() {
	if (state == PLAYING) {
		game->render();
		return;
	}
	gfx::begin_frame(0x3C8CE6);
	launcher_screen();
	if (state == LOGIN || state == LOGIN_LOADING) {
		draw_rect(0, 0, 1280, 720, 0x80000000);
		std::vector<plat::Profile> list = plat::profiles();
		int n = (int)list.size();
		float h = 250 + (n > 0 ? n : 1) * 58;
		float y0 = 360 - h / 2;
		ui::panel(290, y0, 700, h);
		ui::font.draw("Escolha a sua conta", 640, y0 + 20, 48, 0xFFD00000, 1);
		ui::font.draw("O progresso fica salvo na conta escolhida", 640, y0 + 78, 26, 0xFF333333, 1);
		if (state == LOGIN_LOADING) {
			ui::font.draw("Carregando o save...", 640, y0 + 130, 38, 0xFF1A2A55, 1);
		} else if (n == 0) {
			ui::font.draw("Nenhuma conta conectada", 640, y0 + 130, 38, 0xFF1A2A55, 1);
		}
		for (int i = 0; i < n && state == LOGIN; i++) {
			float y = y0 + 125 + i * 58;
			bool f = i == login_sel;
			if (f) draw_rect(360, y - 2, 560, 54, 0xFFD00000);
			char slot[32];
			snprintf(slot, sizeof slot, "Controle %d", list[i].slot + 1);
			ui::font.draw(list[i].name, 390, y + 4, 40, f ? 0xFFFFFFFF : 0xFF1A2A55);
			ui::font.draw(slot, 890, y + 12, 26, f ? 0xFFFFE0A0 : 0xFF555555, 2);
		}
		if (state == LOGIN) {
			std::string keys = n > 0 ? "(A) Usar esta conta   " : "";
			if (plat::can_sign_in()) keys += "(X) Entrar em outra   ";
			keys += "(B) Voltar";
			ui::font.draw(keys, 640, y0 + h - 56, 28, 0xFF333333, 1);
		}
	}
	if (state == CONTINUE_PROMPT) {
		draw_rect(0, 0, 1280, 720, 0x80000000);
		ui::panel(290, 220, 700, 280);
		ui::font.draw(full_title(sel), 640, 245, 52, 0xFFD00000, 1);
		char buf[96];
		if (prompt_saved > 0) snprintf(buf, sizeof buf, "(A) Continuar da fase %d", prompt_saved);
		else snprintf(buf, sizeof buf, "(A) Novo jogo");
		ui::font.draw(buf, 640, 318, 38, 0xFF1A2A55, 1);
		if (prompt_select) ui::font.draw("(Y) Escolher fase", 640, 370, 38, 0xFF1A2A55, 1);
		ui::font.draw(prompt_saved > 0 ? "(X) Novo jogo      (B) Voltar" : "(B) Voltar", 640, prompt_select ? 432 : 400, 34, 0xFF333333, 1);
	}
	if (state == LEVEL_SELECT) {
		draw_rect(0, 0, 1280, 720, 0x80000000);
		ui::panel(190, 120, 900, 480);
		ui::font.draw("Escolher fase", 640, 140, 52, 0xFFD00000, 1);
		const float cw = 110, ch = 84, gx = 20, gy = 22, x0 = 640 - (kLevelCols * cw + (kLevelCols - 1) * gx) / 2;
		for (int i = 0; i < prompt_levels; i++) {
			float x = x0 + (i % kLevelCols) * (cw + gx), y = 225 + (i / kLevelCols) * (ch + gy);
			bool f = i == level_sel;
			if (f) {
				float pulse = 0.5f + 0.5f * sinf(t * 0.12f);
				draw_rect(x - 6, y - 6, cw + 12, ch + 12, 0xFFFFD000 | (unsigned)(155 + 100 * pulse) << 24);
			}
			draw_rect(x, y, cw, ch, f ? 0xFFD00000 : 0xFF1A2A55);
			char n[16];
			snprintf(n, sizeof n, "%d", i + 1);
			ui::font.draw(n, x + cw / 2, y + 12, 52, 0xFFFFFFFF, 1);
		}
		ui::font.draw("(A) Jogar      (B) Voltar      Direcional: escolher", 640, 548, 28, 0xFF333333, 1);
	}
	if (state == COUNTDOWN) {
		draw_rect(0, 0, 1280, 720, 0xA0000000);
		ui::panel(240, 170, 800, 380);
		ui::font.draw(full_title(current) + " completo!", 640, 195, 50, 0xFFD00000, 1);
		ui::font.draw("Pr\xC3\xB3ximo jogo:", 640, 275, 34, 0xFF333333, 1);
		std::string next = full_title(next_game);
		if (kGames[next_game].subtitle[0] && kGames[next_game].make) next += std::string(" - ") + kGames[next_game].subtitle;
		ui::font.draw(next, 640, 318, 46, 0xFF1A2A55, 1);
		char n[16];
		snprintf(n, sizeof n, "%d", (countdown_ticks + 59) / 60);
		float pop = 1 + 0.25f * ((countdown_ticks % 60) / 60.0f);
		ui::font.draw(n, 640, 380 - 20 * (pop - 1), 90 * pop, 0xFFD00000, 1);
		ui::font.draw("(A) Come\xC3\xA7" "ar agora     (B) Voltar ao launcher", 640, 495, 28, 0xFF333333, 1);
	}
	if (message_ticks > 0) {
		float a = message_ticks > 20 ? 1 : message_ticks / 20.0f;
		float w = ui::font.measure(message, 34) + 60;
		draw_rect(640 - w / 2, 560, w, 56, (unsigned)(a * 220) << 24 | 0x101830);
		ui::font.draw(message, 640, 566, 34, (unsigned)(a * 255) << 24 | 0xFFFFFF, 1);
	}
	gfx::end_frame();
}

float frame_rate() { return state == PLAYING ? game->frame_rate() : 60; }
bool quit_requested() { return false; }
void shutdown() {
	if (game) game->stop();
	game.reset();
}

} // namespace app
