#include "app.h"
#include "../engine/audio.h"
#include "../engine/display.h"
#include "../engine/gfx.h"
#include "../engine/module.h"
#include "../engine/platform.h"
#include "../engine/settings.h"
#include "../engine/ui.h"
#include "../rb1/rb1_game.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

namespace app {

struct GameEntry {
	const char *title;
	int volume;            // Red Ball 4's volumes; 0: none
	GameModule *(*make)(); // nullptr: not ported yet ("EM BREVE")
};

static GameModule *make_rb1() { return new rb1::Rb1Game(); }

// The order the games are played in.
static const GameEntry kGames[] = {
	{"Red Ball", 0, make_rb1},
	{"Red Ball 2", 0, nullptr},
	{"Red Ball 3", 0, nullptr},
	{"Red Ball 4", 1, nullptr},
	{"Red Ball 4", 2, nullptr},
	{"Red Ball 4", 3, nullptr},
};
static const int kCount = sizeof kGames / sizeof kGames[0];

enum State { LAUNCHER, SETTINGS, SIGN_IN, LOGIN_LOADING, CONTINUE_PROMPT, LEVEL_SELECT, PLAYING, COUNTDOWN };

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
// the settings screen: language, jump with up, jump button, back
static int settings_sel = 0;
static const int kSettingsItems = 4;
// Saves belong to a profile: the console's own sign-in dialog picks it, and the launcher waits for it to close.
static int login_next = -1;      // the game to go on to once the profile's saves are loaded; -1: back to the launcher
static int sign_in_ticks = 0;    // since the dialog was asked for
static bool sign_in_seen = false; // the dialog was seen open
static std::string signed_before[4]; // who was signed in on each slot before it
static ui::Tex sky, card_rb1, card_locked;
static const int kCountdown = 60 * 10; // ten seconds at 60 ticks/s

bool init() {
	load_settings();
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

// The card's second line: Red Ball 1's levels, a Red Ball 4 volume
static std::string subtitle(int i) {
	char buf[48];
	if (kGames[i].volume) snprintf(buf, sizeof buf, "%s %d", T("Volume", "Volume", "Volumen"), kGames[i].volume);
	else if (i == 0) snprintf(buf, sizeof buf, "17 %s", T("fases", "levels", "niveles"));
	else buf[0] = 0;
	return buf;
}

static std::string full_title(int i) {
	std::string s = kGames[i].title;
	if (kGames[i].volume) s += " - " + subtitle(i);
	return s;
}

static void launch(int i, bool continue_progress, int level = 0) {
	game.reset(kGames[i].make());
	if (level > 0) game->choose_level(level);
	if (!game->start(continue_progress)) {
		game->stop();
		game.reset();
		flash(T("Arquivos de ", "Files of ", "No se encontraron los archivos de ") + full_title(i) +
			T(" n\xC3\xA3o encontrados na pasta data", " not found in the data folder", " en la carpeta data"));
		state = LAUNCHER;
		return;
	}
	current = i;
	sel = i;
	state = PLAYING;
}

static void select(int i) {
	if (!kGames[i].make) {
		flash(full_title(i) + T(" chega em breve!", " is coming soon!", " llega pronto!"));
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
	for (auto &n : signed_before) n.clear();
	for (const plat::Profile &p : plat::profiles())
		if (p.slot >= 0 && p.slot < 4) signed_before[p.slot] = p.name;
	sign_in_ticks = 0;
	sign_in_seen = false;
	state = SIGN_IN;
	if (!plat::show_sign_in()) sign_in_ticks = 1000; // no dialog: take who is signed in
}

// The dialog closed: the profile that just signed in (or switched in) is the one, else the one already chosen,
// else the first signed in.
static void after_sign_in() {
	std::vector<plat::Profile> list = plat::profiles();
	if (list.empty()) {
		flash(T("Entre numa conta para jogar", "Sign in to a profile to play", "Inicia sesi\xC3\xB3n en un perfil para jugar"));
		state = LAUNCHER;
		return;
	}
	int pick = -1;
	for (const plat::Profile &p : list)
		if (pick < 0 && p.slot >= 0 && p.slot < 4 && p.name != signed_before[p.slot]) pick = p.slot;
	for (const plat::Profile &p : list)
		if (pick < 0 && p.name == plat::profile_name()) pick = p.slot;
	if (pick < 0) pick = list[0].slot;
	plat::choose_profile(pick);
	state = LOGIN_LOADING;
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
		if (done) flash(T("Voc\xC3\xAA terminou todos os jogos!", "You finished every game!", "\xC2\xA1Terminaste todos los juegos!"));
		state = LAUNCHER;
	}
}

void tick(const Input &in) {
	t++;
	if (message_ticks > 0) message_ticks--;
	plat::ProfileState profile = plat::profile_state(); // also moves the saves' loading and writing along
	if (plat::system_ui_open()) {                      // the Guide or the sign-in dialog has the controller
		if (state == SIGN_IN) {
			sign_in_seen = true;
			sign_in_ticks = -15; // once it closes, a moment for the sign-in to show in the profiles
		}
		return;
	}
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
		else if (in.hit(BTN_X)) {
			settings_sel = 0;
			state = SETTINGS;
		}
		break;
	}
	case SETTINGS: {
		Settings &st = settings();
		if (in.hit(BTN_UP)) settings_sel = (settings_sel + kSettingsItems - 1) % kSettingsItems;
		if (in.hit(BTN_DOWN)) settings_sel = (settings_sel + 1) % kSettingsItems;
		int step = in.hit(BTN_RIGHT) || in.hit(BTN_A) ? 1 : in.hit(BTN_LEFT) ? -1 : 0;
		if (settings_sel == 0 && step) st.lang = (st.lang + LANG_COUNT + step) % LANG_COUNT;
		if (settings_sel == 1 && step) st.jump_up = !st.jump_up;
		if (settings_sel == 2 && step) {
			int k = 0;
			for (int i = 0; i < kJumpButtonCount; i++)
				if (kJumpButtons[i] == st.jump_button) k = i;
			st.jump_button = kJumpButtons[(k + kJumpButtonCount + step) % kJumpButtonCount];
		}
		if ((settings_sel == 3 && in.hit(BTN_A)) || in.hit(BTN_B) || in.hit(BTN_BACK) || in.hit(BTN_START)) {
			save_settings();
			state = LAUNCHER;
		}
		break;
	}
	case SIGN_IN:
		// XAM says the dialog is up a few tenths of a second after it's asked for; one never seen open is taken
		// as not shown after 2 s
		sign_in_ticks++;
		if ((sign_in_seen && sign_in_ticks > 0) || sign_in_ticks > 120) after_sign_in();
		break;
	case LOGIN_LOADING:
		if (profile == plat::PROFILE_READY) {
			flash(T("Ol\xC3\xA1, ", "Hi, ", "\xC2\xA1Hola, ") + plat::profile_name() + "!");
			if (login_next >= 0) select(login_next);
			else state = LAUNCHER;
		} else if (profile == plat::PROFILE_FAILED) {
			flash(T("N\xC3\xA3o foi poss\xC3\xADvel abrir o save dessa conta", "Couldn't open this profile's save",
				"No se pudo abrir la partida de este perfil"));
			state = LAUNCHER;
		} else if (profile == plat::PROFILE_NONE) {
			state = LAUNCHER;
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
				flash(full_title(next_game) + T(" chega em breve! Fique ligado.", " is coming soon! Stay tuned.", " llega pronto. \xC2\xA1" "Atento!"));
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
	std::string sub = subtitle(i);
	if (!sub.empty()) ui::font.draw(sub, x + w - 16, y + h - 50, 26, 0xFFFFD27A, 2);
	char n[16];
	snprintf(n, sizeof n, "%d", i + 1);
	draw_rect(x, y, 46, 46, 0xE0D00000);
	ui::font.draw(n, x + 23, y + 2, 34, 0xFFFFFFFF, 1);
	if (!g.make) {
		draw_rect(x, y + h / 2 - 62, w, 64, 0xE0D00000);
		draw_rect(x, y + h / 2 - 62, w, 3, 0xFFFFFFFF);
		draw_rect(x, y + h / 2 - 1, w, 3, 0xFFFFFFFF);
		const char *soon = T("EM BREVE", "COMING SOON", "PR\xC3\x93XIMAMENTE");
		float size = std::min(48.0f, 48.0f * (w - 30) / ui::font.measure(soon, 48));
		ui::font.draw(soon, x + w / 2, y + h / 2 - 60 + (48 - size) / 2, size, 0xFFFFFFFF, 1);
	}
}

static void launcher_screen() {
	ui::draw_tex(sky, 0, 0, 1280, 720);
	ui::font.draw("RED BALL", 640, 10, 72, 0xFFD00000, 1);
	ui::font.draw("360 Definitive Edition", 640, 82, 32, 0xFF1A2A55, 1);
	std::string who = plat::profile_name();
	if (!who.empty()) {
		ui::font.draw(T("Conta: ", "Profile: ", "Perfil: ") + who, 1250, 18, 30, 0xFF1A2A55, 2);
		ui::font.draw(T("(Y) Trocar de conta", "(Y) Switch profile", "(Y) Cambiar de perfil"), 1250, 54, 24, 0xFF333333, 2);
	} else {
		ui::font.draw(T("Nenhuma conta", "No profile", "Ning\xC3\xBAn perfil"), 1250, 18, 30, 0xFF1A2A55, 2);
		ui::font.draw(T("(Y) Escolher conta", "(Y) Choose profile", "(Y) Elegir perfil"), 1250, 54, 24, 0xFF333333, 2);
	}
	const float w = 352, h = 220, gap = 42, x0 = (1280 - 3 * w - 2 * gap) / 2;
	for (int i = 0; i < kCount; i++) {
		float x = x0 + (i % 3) * (w + gap), y = 140 + (i / 3) * (h + 36);
		card(i, x, y, w, h, i == sel && state == LAUNCHER);
	}
	ui::font.draw(T("Os jogos seguem em ordem: ao terminar um, o pr\xC3\xB3ximo come\xC3\xA7" "a.",
					  "The games go in order: when one ends, the next one starts.",
					  "Los juegos van en orden: al terminar uno, empieza el siguiente."), 640, 632, 26, 0xFF1A2A55, 1);
	ui::font.draw(T("(A) Jogar     (X) Configura\xC3\xA7\xC3\xB5" "es     Direcional: escolher", "(A) Play     (X) Settings     D-pad: choose",
					  "(A) Jugar     (X) Ajustes     Cruceta: elegir"), 640, 666, 28, 0xFF000000, 1);
}

void render() {
	if (state == PLAYING) {
		game->render();
		return;
	}
	gfx::begin_frame(0x3C8CE6);
	launcher_screen();
	if (state == SETTINGS) {
		const Settings &st = settings();
		draw_rect(0, 0, 1280, 720, 0x80000000);
		ui::panel(170, 110, 940, 500);
		ui::font.draw(T("Configura\xC3\xA7\xC3\xB5" "es", "Settings", "Ajustes"), 640, 130, 52, 0xFFD00000, 1);
		const char *labels[3] = {T("Idioma", "Language", "Idioma"),
			T("Pular apontando para cima", "Jump by pointing up", "Saltar apuntando arriba"),
			T("Bot\xC3\xA3o de pular", "Jump button", "Bot\xC3\xB3n de saltar")};
		std::string values[3] = {lang_name(st.lang), st.jump_up ? T("Sim", "Yes", "S\xC3\xAD") : T("N\xC3\xA3o", "No", "No"),
			button_name(st.jump_button)};
		for (int i = 0; i < kSettingsItems; i++) {
			float y = 215 + i * 72;
			bool f = i == settings_sel;
			if (f) draw_rect(210, y - 6, 860, 58, 0xFFD00000);
			unsigned c = f ? 0xFFFFFFFF : 0xFF1A2A55;
			if (i < 3) {
				ui::font.draw(labels[i], 235, y, 36, c);
				ui::font.draw(std::string("<  ") + values[i] + "  >", 1045, y, 36, f ? 0xFFFFE0A0 : 0xFFD00000, 2);
			} else {
				ui::font.draw(T("Voltar", "Back", "Volver"), 640, y, 36, c, 1);
			}
		}
		// what the jump settings mean, in a sentence
		std::string how = T("No jogo, pula com: ", "In the game, jump with: ", "En el juego, se salta con: ") + jump_keys();
		if (st.jump_up) how += T(" (anal\xC3\xB3gico ou direcional)", " (stick or D-pad)", " (stick o cruceta)");
		ui::font.draw(how, 640, 505, 28, 0xFF333333, 1);
		ui::font.draw(T("Direcional: escolher e mudar     (B) Voltar", "D-pad: choose and change     (B) Back",
						  "Cruceta: elegir y cambiar     (B) Volver"), 640, 552, 26, 0xFF555555, 1);
	}
	if (state == SIGN_IN || state == LOGIN_LOADING) {
		draw_rect(0, 0, 1280, 720, 0x80000000);
		ui::panel(340, 270, 600, 180);
		ui::font.draw(state == SIGN_IN ? T("Entre na sua conta", "Sign in to your profile", "Inicia sesi\xC3\xB3n en tu perfil")
									   : T("Carregando o save...", "Loading the save...", "Cargando la partida..."), 640, 300, 46, 0xFFD00000, 1);
		ui::font.draw(T("O progresso fica salvo na conta", "Progress is saved to the profile", "El progreso se guarda en el perfil"), 640, 370, 28, 0xFF333333, 1);
	}
	if (state == CONTINUE_PROMPT) {
		draw_rect(0, 0, 1280, 720, 0x80000000);
		ui::panel(290, 220, 700, 280);
		ui::font.draw(full_title(sel), 640, 245, 52, 0xFFD00000, 1);
		char buf[96];
		if (prompt_saved > 0) snprintf(buf, sizeof buf, "%s %d", T("(A) Continuar da fase", "(A) Continue from level", "(A) Continuar desde el nivel"), prompt_saved);
		else snprintf(buf, sizeof buf, "%s", T("(A) Novo jogo", "(A) New game", "(A) Nueva partida"));
		ui::font.draw(buf, 640, 318, 38, 0xFF1A2A55, 1);
		if (prompt_select) ui::font.draw(T("(Y) Escolher fase", "(Y) Choose level", "(Y) Elegir nivel"), 640, 370, 38, 0xFF1A2A55, 1);
		ui::font.draw(prompt_saved > 0 ? T("(X) Novo jogo      (B) Voltar", "(X) New game      (B) Back", "(X) Nueva partida      (B) Volver")
									   : T("(B) Voltar", "(B) Back", "(B) Volver"), 640, prompt_select ? 432 : 400, 34, 0xFF333333, 1);
	}
	if (state == LEVEL_SELECT) {
		draw_rect(0, 0, 1280, 720, 0x80000000);
		ui::panel(190, 120, 900, 480);
		ui::font.draw(T("Escolher fase", "Choose level", "Elegir nivel"), 640, 140, 52, 0xFFD00000, 1);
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
		ui::font.draw(T("(A) Jogar      (B) Voltar      Direcional: escolher", "(A) Play      (B) Back      D-pad: choose",
						  "(A) Jugar      (B) Volver      Cruceta: elegir"), 640, 548, 28, 0xFF333333, 1);
	}
	if (state == COUNTDOWN) {
		draw_rect(0, 0, 1280, 720, 0xA0000000);
		ui::panel(240, 170, 800, 380);
		ui::font.draw(full_title(current) + T(" completo!", " complete!", " completado!"), 640, 195, 50, 0xFFD00000, 1);
		ui::font.draw(T("Pr\xC3\xB3ximo jogo:", "Next game:", "Siguiente juego:"), 640, 275, 34, 0xFF333333, 1);
		std::string next = full_title(next_game);
		ui::font.draw(next, 640, 318, 46, 0xFF1A2A55, 1);
		char n[16];
		snprintf(n, sizeof n, "%d", (countdown_ticks + 59) / 60);
		float pop = 1 + 0.25f * ((countdown_ticks % 60) / 60.0f);
		ui::font.draw(n, 640, 380 - 20 * (pop - 1), 90 * pop, 0xFFD00000, 1);
		ui::font.draw(T("(A) Come\xC3\xA7" "ar agora     (B) Voltar ao launcher", "(A) Start now     (B) Back to the launcher",
						  "(A) Empezar ya     (B) Volver al launcher"), 640, 495, 28, 0xFF333333, 1);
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
