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

enum State { LAUNCHER, CONTINUE_PROMPT, PLAYING, COUNTDOWN };

static State state = LAUNCHER;
static int sel = 0;
static std::unique_ptr<GameModule> game;
static int current = -1;
static int countdown_ticks = 0, next_game = 0;
static int message_ticks = 0;
static std::string message;
static int t = 0;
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

static void launch(int i, bool continue_progress) {
	game.reset(kGames[i].make());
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
	if (probe->saved_level() > 0) {
		state = CONTINUE_PROMPT;
		return;
	}
	launch(i, false);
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
		if (in.hit(BTN_A) || in.hit(BTN_START)) select(sel);
		break;
	}
	case CONTINUE_PROMPT:
		if (in.hit(BTN_A)) launch(sel, true);
		else if (in.hit(BTN_X)) launch(sel, false);
		else if (in.hit(BTN_B) || in.hit(BTN_BACK)) state = LAUNCHER;
		break;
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
	char n[8];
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
	if (state == CONTINUE_PROMPT) {
		draw_rect(0, 0, 1280, 720, 0x80000000);
		ui::panel(290, 220, 700, 280);
		ui::font.draw(full_title(sel), 640, 245, 52, 0xFFD00000, 1);
		std::unique_ptr<GameModule> probe(kGames[sel].make());
		char buf[96];
		snprintf(buf, sizeof buf, "(A) Continuar da fase %d", probe->saved_level());
		ui::font.draw(buf, 640, 330, 38, 0xFF1A2A55, 1);
		ui::font.draw("(X) Novo jogo      (B) Voltar", 640, 400, 34, 0xFF333333, 1);
	}
	if (state == COUNTDOWN) {
		draw_rect(0, 0, 1280, 720, 0xA0000000);
		ui::panel(240, 170, 800, 380);
		ui::font.draw(full_title(current) + " completo!", 640, 195, 50, 0xFFD00000, 1);
		ui::font.draw("Pr\xC3\xB3ximo jogo:", 640, 275, 34, 0xFF333333, 1);
		std::string next = full_title(next_game);
		if (kGames[next_game].subtitle[0] && kGames[next_game].make) next += std::string(" - ") + kGames[next_game].subtitle;
		ui::font.draw(next, 640, 318, 46, 0xFF1A2A55, 1);
		char n[8];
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
