#include "app.h"
#include "../engine/audio.h"
#include "../engine/display.h"
#include "../engine/gfx.h"
#include "../engine/module.h"
#include "../engine/platform.h"
#include "../engine/settings.h"
#include "../engine/settings_menu.h"
#include "../engine/ui.h"
#include "../rb1/rb1_game.h"
#include "../rb1/w2_game.h"
#include "../rb2/rb2_game.h"
#include "../rb3/rb3_game.h"
#include "../rb4/rb4_game.h"
#include "../rb4f/rb4f_game.h"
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
	int levels, bonus;     // shown on its card; 0: not known yet
	GameModule *(*make)(); // nullptr: not ported yet ("EM BREVE")
	void (*release)();     // frees its graphics and sounds: one game's are in memory at a time
};

// Red Ball's card plays World 1 or, once it is won, World 2 (Y on the card switches)
static int rb1_world = 1;
static GameModule *make_rb1() {
	if (rb1_world == 2) return new rb1::W2Game();
	return new rb1::Rb1Game();
}
static void release_rb1() {
	rb1::Rb1Game::release_assets();
	rb1::W2Game::release_assets();
}
static GameModule *make_rb2() { return new rb2::Rb2Game(); }
static GameModule *make_rb3() { return new rb3::Rb3Game(); }
// Red Ball 4's card plays one of its five volumes (15 levels each, src/rb4); Y on the card goes to the next one,
// open once the one before it is won. Volumes 1 and 2 are the Flash games' (src/rb4f), the others the phone game's
static int rb4_volume = 1;
static GameModule *make_rb4() {
	if (rb4_volume <= 2) return new rb4f::Rb4fGame(rb4_volume);
	return new rb4::Rb4Game(rb4_volume);
}
static void release_rb4() {
	rb4f::Rb4fGame::release_assets();
	rb4::Rb4Game::release_assets();
}

// The order the games are played in.
static const GameEntry kGames[] = {
	{"Red Ball", 0, 12, 5, make_rb1, release_rb1},
	{"Red Ball 2", 0, 20, 5, make_rb2, rb2::Rb2Game::release_assets},
	{"Red Ball 3", 0, 20, 0, make_rb3, rb3::Rb3Game::release_assets},
	{"Red Ball 4", 1, 15, 0, make_rb4, release_rb4},
};
static const int kCount = sizeof kGames / sizeof kGames[0];
static const int kRb4 = 3;  // Red Ball 4's card
static const int kCols = 2; // the launcher's cards: 2 a row

enum State { SPLASH, LAUNCHER, LOADING, SETTINGS, SIGN_IN, LOGIN_LOADING, CONTINUE_PROMPT, LEVEL_SELECT, PLAYING, COUNTDOWN };

static State state = SPLASH;
// the opening: the port's author, the ball bouncing in (ticks at 60 a second)
static int splash_t = 0;
static const int kSplashIn = 40, kSplashHold = 150, kSplashOut = 30;
static ui::Tex splash_ball;
static int sel = 0;
static std::unique_ptr<GameModule> game;
static int current = -1;
static int countdown_ticks = 0, next_game = 0;
static int message_ticks = 0;
static std::string message;
static int t = 0;
// the prompt shown before a game with progress: what it offers
static int prompt_saved = 0, prompt_levels = 0, prompt_bonus = 0, prompt_unlocked = 1, level_sel = 0;
static bool prompt_select = false;
// Red Ball 2's own level select (tools/launcher/make_rb2_select.py): its map, LevelButton's four frames, the flag, the crown
static ui::Tex rb2_map, rb2_btn[4], rb2_flag, rb2_crown;
// Red Ball 3's own (tools/launcher/make_rb3_select.py): selectlevel's scenery, LevelNum's frames, the glowing one
static ui::Tex rb3_map, rb3_btn[4], rb3_cur;
// Red Ball 4 Volumes 1 and 2's (tools/launcher/make_rb4_select.py, make_rb4_select2.py): the SelectLevel frame's
// scenery, the button (red, green, grey), the cups; [0] Volume 1's, [1] Volume 2's
static ui::Tex rb4_map[2], rb4_btn[2][3], rb4_medal[2][3];

// The level select's grid: the levels in rows, then the bonus levels in a row of their own under a "Bonus" label.
static const float kCellH = 84, kCellGapY = 22, kGridY = 215;
static int main_levels() { return prompt_levels - prompt_bonus; }
static int level_cols() { return main_levels() > 12 ? 10 : 6; }
static float cell_w() { return level_cols() > 6 ? 80 : 110; }
static float cell_gap() { return level_cols() > 6 ? 10 : 20; }
static int main_rows() { return (main_levels() + level_cols() - 1) / level_cols(); }
static float bonus_label_y() { return kGridY + main_rows() * (kCellH + kCellGapY) + 2; }
static int cell_row(int i) { return i < main_levels() ? i / level_cols() : main_rows(); }
static void cell_pos(int i, float &x, float &y) {
	int cols = level_cols();
	float cw = cell_w(), gx = cell_gap();
	if (i < main_levels()) {
		x = 640 - (cols * cw + (cols - 1) * gx) / 2 + (i % cols) * (cw + gx);
		y = kGridY + (i / cols) * (kCellH + kCellGapY);
	} else {
		int k = i - main_levels();
		x = 640 - (prompt_bonus * cw + (prompt_bonus - 1) * gx) / 2 + k * (cw + gx);
		y = bonus_label_y() + 40;
	}
}
static float grid_bottom() {
	float x, y;
	cell_pos(prompt_levels - 1, x, y);
	return y + kCellH;
}
// up or down a row: the cell there nearest across
static int cell_in_row(int row, float cx) {
	int best = -1;
	float bd = 1e9f;
	for (int i = 0; i < prompt_levels; i++) {
		if (cell_row(i) != row) continue;
		float x, y;
		cell_pos(i, x, y);
		float d = fabsf(x - cx);
		if (d < bd) bd = d, best = i;
	}
	return best;
}
// Red Ball 2's level select is its own: the map of its selectLevelMenu frame, a round button per level where the
// game put it (stage coordinates, on the screen as the stage is: ui::stage_view). Its bonus levels (the game
// started them all in a row from its main menu) are a column of the same buttons in the screen's left margin.
static bool rb2_select() { return sel == 1 && rb2_map.id; }
static const float kRb2Buttons[20][2] = {{36, 323}, {81, 277}, {81, 206}, {53, 149}, {79, 90}, {149, 82}, {216, 105},
	{286, 113}, {354, 106}, {420, 78}, {493, 72}, {517, 129}, {483, 183}, {445, 230}, {457, 291}, {424, 348},
	{353, 345}, {291, 320}, {233, 289}, {174, 312}};
static void rb2_pos(int i, float &x, float &y) {
	if (i < 20) {
		x = ui::kStageX + kRb2Buttons[i][0] * ui::kStageScale;
		y = kRb2Buttons[i][1] * ui::kStageScale;
	} else {
		x = ui::kStageX / 2;
		y = 250 + (i - 20) * 84;
	}
}
// the d-pad: the nearest button that way (nearer across than along, as the path winds)
static int rb2_step(int from, float dx, float dy) {
	float x0, y0;
	rb2_pos(from, x0, y0);
	int best = from;
	float bs = 1e9f;
	for (int i = 0; i < prompt_levels; i++) {
		if (i == from) continue;
		float x, y;
		rb2_pos(i, x, y);
		float along = (x - x0) * dx + (y - y0) * dy, across = fabsf((x - x0) * dy - (y - y0) * dx);
		if (along <= 1 || across > along * 2.5f) continue;
		float score = along + 2 * across;
		if (score < bs) bs = score, best = i;
	}
	return best;
}
// Red Ball 3's: two rows of ten LevelNum buttons where selectlevel placed them (it sat at -0.8, -7.8); the stage
// is 630x420, on the screen 720/420 to the pixel, centred. Positions are the button's registration point.
static bool rb3_select() { return sel == 2 && rb3_map.id; }
static const float kRb3Scale = 720.0f / 420.0f;
static void rb3_pos(int i, float &x, float &y) {
	x = 100 + (-0.8f + 22.85f + 60 * (i % 10)) * kRb3Scale;
	y = (-7.8f + (i < 10 ? 102.1f : 165.6f)) * kRb3Scale;
}
// Red Ball 4 Volumes 1 and 2's (the Flash games'): three rows of five buttons where SelectLevel placed them (the same
// in both), the stage 640x480 at 1.5 times, centred. Positions are the button's registration point.
static bool rb4_select() { return sel == kRb4 && rb4_volume <= 2 && rb4_map[rb4_volume - 1].id; }
static void rb4_pos(int i, float &x, float &y) {
	static const float kX[5] = {141.3f, 230.6f, 319.9f, 409.2f, 498.65f}, kY[3] = {139, 220.5f, 300.35f};
	x = 160 + kX[i % 5] * 1.5f;
	y = kY[std::min(i / 5, 2)] * 1.5f;
}
static SettingsMenu settings_menu;
// Saves belong to a profile: the console's own sign-in dialog picks it, and the launcher waits for it to close.
static int login_next = -1;      // the game to go on to once the profile's saves are loaded; -1: back to the launcher
static int sign_in_ticks = 0;    // since the dialog was asked for
static bool sign_in_seen = false; // the dialog was seen open
static std::string signed_before[4]; // who was signed in on each slot before it
static int pad_tried = -1;       // the controller whose signed-in profile was last looked for
static bool greet = false;       // a profile taken from the controller is loading: "Hi" once it's ready
static ui::Tex sky, card_rb1, card_rb2[3], card_rb3, card_rb4, card_locked; // card_rb2: pt, en, es (its balloon translated)
static const int kCountdown = 60 * 10; // ten seconds at 60 ticks/s

// Sounds (tools/launcher/make_launcher_sounds.py): a calm music loop while the launcher is up, and menu effects.
// A game's stop() unloads every sound, so they are loaded again after each game.
static struct {
	int move, select, back, open, launch, denied, tick, music;
} snd;
static int music_ch = 0;

static void load_sounds() {
	if (snd.music) return; // loaded once: nothing unloads them
	auto ld = [](const char *n) { return audio::load(std::string("launcher/sounds/") + n + ".wav"); };
	snd.move = ld("move");
	snd.select = ld("select");
	snd.back = ld("back");
	snd.open = ld("open");
	snd.launch = ld("launch");
	snd.denied = ld("denied");
	snd.tick = ld("tick");
	snd.music = ld("music");
	music_ch = 0;
	settings_menu.preview_sound = snd.select;
	settings_menu.move_sound = snd.move;
	settings_menu.change_sound = snd.move;
	settings_menu.close_sound = snd.back;
}

static void sfx(int sound, float volume = 0.8f) { audio::play(sound, volume); }

static void stop_music() {
	audio::stop(music_ch);
	music_ch = 0;
}

bool init() {
	load_settings();
	bool ok = ui::font.load("common/ui") && ui::mono.load("common/mono");
	ui::load_texture("launcher/sky.png", sky);
	ui::load_texture("launcher/card_rb1.png", card_rb1);
	ui::load_texture("launcher/card_rb2_pt.png", card_rb2[0]);
	ui::load_texture("launcher/card_rb2.png", card_rb2[1]);
	ui::load_texture("launcher/card_rb2_es.png", card_rb2[2]);
	ui::load_texture("launcher/card_rb3.png", card_rb3);
	ui::load_texture("launcher/card_rb4.png", card_rb4);
	ui::load_texture("launcher/card_locked.png", card_locked);
	ui::load_texture("launcher/rb2_select.png", rb2_map);
	for (int i = 0; i < 4; i++) ui::load_texture("launcher/rb2_btn" + std::to_string(i + 1) + ".png", rb2_btn[i]);
	ui::load_texture("launcher/rb2_flag.png", rb2_flag);
	ui::load_texture("launcher/rb2_crown.png", rb2_crown);
	ui::load_texture("launcher/rb3_select.png", rb3_map);
	for (int i = 0; i < 4; i++) ui::load_texture("launcher/rb3_btn" + std::to_string(i + 1) + ".png", rb3_btn[i]);
	ui::load_texture("launcher/rb3_btn_cur.png", rb3_cur);
	for (int v = 0; v < 2; v++) {
		std::string pre = v ? "launcher/rb4v2_" : "launcher/rb4_";
		ui::load_texture(pre + "select.png", rb4_map[v]);
		for (int i = 0; i < 3; i++) ui::load_texture(pre + "btn" + std::to_string(i + 1) + ".png", rb4_btn[v][i]);
		for (int i = 0; i < 3; i++) ui::load_texture(pre + "medal" + std::to_string(i + 1) + ".png", rb4_medal[v][i]);
	}
	ui::load_texture("launcher/splash_ball.png", splash_ball);
	if (plat::dev_mode && getenv("RB_NO_SPLASH")) state = LAUNCHER; // (the test scripts)
	load_sounds();
	return ok;
}

static void flash(const std::string &m) {
	message = m;
	message_ticks = 150;
}

// The card's second line: Red Ball 1's levels, a Red Ball 4 volume
static std::string subtitle(int i) {
	char buf[48];
	buf[0] = 0;
	if (i == 0) snprintf(buf, sizeof buf, "%s %d", T("Mundo", "World", "Mundo"), rb1_world);
	if (kGames[i].volume) snprintf(buf, sizeof buf, "%s %d", T("Volume", "Volume", "Volumen"), rb4_volume);
	return buf;
}

// "20 fases + 5 bonus"
static std::string levels_text(int i) {
	char buf[64];
	const GameEntry &g = kGames[i];
	if (i == 0 && rb1_world == 2) snprintf(buf, sizeof buf, "%d %s", rb1::W2Game::kLevels, T("fases", "levels", "niveles"));
	else if (g.bonus) snprintf(buf, sizeof buf, "%d %s + %d %s", g.levels, T("fases", "levels", "niveles"), g.bonus, T("b\xC3\xB4nus", "bonus", "extra"));
	else snprintf(buf, sizeof buf, "%d %s", g.levels, T("fases", "levels", "niveles"));
	return buf;
}

static std::string full_title(int i) {
	std::string s = kGames[i].title;
	if (kGames[i].volume || (i == 0 && rb1_world == 2)) s += " - " + subtitle(i);
	return s;
}

// Starting a game: the first time it loads its graphics and sounds, which takes a while, so a "Carregando..."
// screen is drawn first and the game starts on the tick after it (start_pending).
static int pending_game = -1, pending_level = 0;
static bool pending_continue = false;
static int loading_ticks = 0;

static void launch(int i, bool continue_progress, int level = 0) {
	stop_music();
	sfx(snd.launch, 0.7f); // plays on while the game loads (the mixer has a thread of its own)
	pending_game = i;
	pending_continue = continue_progress;
	pending_level = level;
	loading_ticks = 0;
	sel = i;
	state = LOADING;
}

static void start_pending() {
	int i = pending_game, level = pending_level;
	bool continue_progress = pending_continue;
	pending_game = -1;
	for (int k = 0; k < kCount; k++)
		if (k != i && kGames[k].release) kGames[k].release();
	game.reset(kGames[i].make());
	if (level > 0) game->choose_level(level);
	if (!game->start(continue_progress)) {
		game->stop();
		game.reset();
		load_sounds();
		sfx(snd.denied);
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
		sfx(snd.denied);
		flash(full_title(i) + T(" chega em breve!", " is coming soon!", " llega pronto!"));
		return;
	}
	std::unique_ptr<GameModule> probe(kGames[i].make());
	prompt_saved = probe->saved_level();
	prompt_levels = probe->level_count();
	prompt_bonus = std::max(0, std::min(prompt_levels - 1, probe->bonus_count()));
	prompt_select = prompt_levels > 1; // always offered: the levels not reached yet are locked
	prompt_unlocked = std::max(1, std::min(prompt_levels, probe->levels_unlocked()));
	if (prompt_saved > 0 || prompt_select) {
		level_sel = prompt_saved > 0 ? prompt_saved - 1 : 0;
		state = CONTINUE_PROMPT;
		sfx(snd.select);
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
	sfx(snd.open);
	if (!plat::show_sign_in()) sign_in_ticks = 1000; // no dialog: take who is signed in
}

// The dialog closed: the profile that just signed in (or switched in) is the one, else the one already chosen,
// else the first signed in.
static void after_sign_in() {
	std::vector<plat::Profile> list = plat::profiles();
	if (list.empty()) {
		sfx(snd.denied);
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

// The profile signed in on this controller, if there is one: chosen without the sign-in dialog
static bool profile_of_pad(int pad) {
	if (pad < 0) return false;
	for (const plat::Profile &p : plat::profiles())
		if (p.slot == pad) {
			plat::choose_profile(pad);
			return true;
		}
	return false;
}

// A on a game's card: its saves are the player's, so a profile comes first (the one on the controller pressing A,
// or the one already loading, or else the sign-in dialog)
static void enter_game(int i, int pad) {
	plat::ProfileState ps = plat::profile_state();
	if (greet && ps == plat::PROFILE_READY) flash(T("Ol\xC3\xA1, ", "Hi, ", "\xC2\xA1Hola, ") + plat::profile_name() + "!");
	greet = false;
	if (!kGames[i].make || ps == plat::PROFILE_READY) {
		select(i);
	} else if (ps == plat::PROFILE_LOADING || profile_of_pad(pad)) {
		login_next = i;
		state = LOGIN_LOADING;
	} else {
		open_login(i);
	}
}

static void end_game() {
	bool done = game->completed();
	game->stop();
	game.reset();
	audio::stop_all();
	load_sounds();
	if (done && current == kRb4 && rb4_volume < rb4::Rb4Game::kVolumes) {
		// a volume won: the next one, when it's here
		if (rb4_volume < rb4::Rb4Game::kVolumesPorted) {
			rb4_volume++;
			next_game = kRb4;
			countdown_ticks = kCountdown;
			state = COUNTDOWN;
		} else {
			char buf[96];
			snprintf(buf, sizeof buf, T("Red Ball 4 - Volume %d chega em breve!", "Red Ball 4 - Volume %d is coming soon!", "Red Ball 4 - Volumen %d llega pronto!"), rb4_volume + 1);
			flash(buf);
			state = LAUNCHER;
		}
	} else if (done && current + 1 < kCount) {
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
	if (state != PLAYING && state != LOADING && state != SPLASH && !audio::playing(music_ch)) music_ch = audio::play(snd.music, 0.6f, 0, 0, audio::GROUP_MUSIC);
	plat::ProfileState profile = plat::profile_state(); // also moves the saves' loading and writing along
	if (plat::system_ui_open()) {                      // the Guide or the sign-in dialog has the controller
		if (state == SIGN_IN) {
			sign_in_seen = true;
			sign_in_ticks = -15; // once it closes, a moment for the sign-in to show in the profiles
		}
		return;
	}
	// Coming into the launcher: the controller used already has a profile signed in? Then it's the player's, with
	// no sign-in dialog (each controller looked at once, while no profile is chosen)
	if ((state == SPLASH || state == LAUNCHER) && in.pad >= 0 && in.pad != pad_tried && profile == plat::PROFILE_NONE) {
		pad_tried = in.pad;
		if (profile_of_pad(in.pad)) greet = true;
	}
	if (greet && state == LAUNCHER) {
		if (profile == plat::PROFILE_READY) {
			flash(T("Ol\xC3\xA1, ", "Hi, ", "\xC2\xA1Hola, ") + plat::profile_name() + "!");
			greet = false;
		} else if (profile != plat::PROFILE_LOADING) {
			greet = false;
		}
	}
	switch (state) {
	case SPLASH:
		splash_t++;
		// (A), (B) or START skip it: to its fade out
		if (splash_t > 20 && splash_t < kSplashIn + kSplashHold && (in.hit(BTN_A) || in.hit(BTN_B) || in.hit(BTN_START)))
			splash_t = kSplashIn + kSplashHold;
		if (splash_t >= kSplashIn + kSplashHold + kSplashOut) state = LAUNCHER;
		break;
	case PLAYING:
		game->tick(in);
		if (game->wants_exit()) end_game();
		break;
	case LAUNCHER: {
		int col = sel % kCols, row = sel / kCols, before = sel;
		const int rows = (kCount + kCols - 1) / kCols;
		if (in.hit(BTN_LEFT)) col = (col + kCols - 1) % kCols;
		if (in.hit(BTN_RIGHT)) col = (col + 1) % kCols;
		if (in.hit(BTN_UP)) row = (row + rows - 1) % rows;
		if (in.hit(BTN_DOWN)) row = (row + 1) % rows;
		if (in.hit(BTN_LB)) sel = (sel + kCount - 1) % kCount;
		else if (in.hit(BTN_RB)) sel = (sel + 1) % kCount;
		else sel = std::min(kCount - 1, row * kCols + col);
		if (sel != before) sfx(snd.move);
		if (in.hit(BTN_A) || in.hit(BTN_START)) enter_game(sel, in.pad);
		else if (in.hit(BTN_Y) && sel == 0) {
			// World 2 opens once World 1 is won (the player's save says so)
			if (rb1_world == 1 && (plat::profile_state() != plat::PROFILE_READY || !rb1::W2Game::world1_finished())) {
				sfx(snd.denied);
				flash(T("Termine o Mundo 1 para liberar o Mundo 2", "Finish World 1 to unlock World 2", "Termina el Mundo 1 para desbloquear el Mundo 2"));
			} else {
				rb1_world = 3 - rb1_world;
				sfx(snd.move); // the card itself shows the world: no message
			}
		} else if (in.hit(BTN_Y) && sel == kRb4) {
			// the next volume opens once the one before is won; past the last one open, back to Volume 1
			int next = rb4_volume % rb4::Rb4Game::kVolumes + 1;
			bool open = plat::profile_state() == plat::PROFILE_READY && rb4::Rb4Game::volume_finished(next - 1);
			char buf[128];
			if (next != 1 && !open && rb4_volume == 1) {
				sfx(snd.denied);
				snprintf(buf, sizeof buf, T("Termine o Volume %d para liberar o Volume %d", "Finish Volume %d to unlock Volume %d",
					"Termina el Volumen %d para desbloquear el Volumen %d"), next - 1, next);
				flash(buf);
			} else if (next != 1 && open && next > rb4::Rb4Game::kVolumesPorted) {
				sfx(snd.denied);
				snprintf(buf, sizeof buf, T("Red Ball 4 - Volume %d chega em breve!", "Red Ball 4 - Volume %d is coming soon!", "Red Ball 4 - Volumen %d llega pronto!"), next);
				flash(buf);
				if (rb4_volume != 1) rb4_volume = 1, sfx(snd.move);
			} else {
				rb4_volume = open || next == 1 ? next : 1;
				sfx(snd.move);
			}
		} else if (in.hit(BTN_X)) {
			sfx(snd.open);
			settings_menu.open();
			state = SETTINGS;
		}
		break;
	}
	case LOADING:
		// one frame of the loading screen is on the TV before the load holds everything up
		if (++loading_ticks >= 2 && pending_game >= 0) start_pending();
		break;
	case SETTINGS:
		if (!settings_menu.tick(in)) state = LAUNCHER;
		break;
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
			sfx(snd.denied);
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
		else if (in.hit(BTN_Y) && prompt_select) {
			sfx(snd.open);
			state = LEVEL_SELECT;
		} else if (in.hit(BTN_B) || in.hit(BTN_BACK)) {
			sfx(snd.back);
			state = LAUNCHER;
		}
		break;
	case LEVEL_SELECT: {
		int n = prompt_levels, before = level_sel;
		if (rb2_select()) {
			if (in.hit(BTN_LEFT)) level_sel = rb2_step(level_sel, -1, 0);
			if (in.hit(BTN_RIGHT)) level_sel = rb2_step(level_sel, 1, 0);
			if (in.hit(BTN_UP)) level_sel = rb2_step(level_sel, 0, -1);
			if (in.hit(BTN_DOWN)) level_sel = rb2_step(level_sel, 0, 1);
			if (in.hit(BTN_LB)) level_sel = (level_sel + n - 1) % n; // along the path
			if (in.hit(BTN_RB)) level_sel = (level_sel + 1) % n;
		} else if (rb4_select()) { // five a row; the rows wrap
			if (in.hit(BTN_LEFT)) level_sel = (level_sel + n - 1) % n;
			if (in.hit(BTN_RIGHT)) level_sel = (level_sel + 1) % n;
			if (in.hit(BTN_UP)) level_sel = (level_sel + n - 5) % n;
			if (in.hit(BTN_DOWN)) level_sel = (level_sel + 5) % n;
			if (in.hit(BTN_LB)) level_sel = 0;
			if (in.hit(BTN_RB)) level_sel = n - 1;
		} else if (rb3_select()) { // the rows wrap; up and down go between them
			if (in.hit(BTN_LEFT)) level_sel = (level_sel + n - 1) % n;
			if (in.hit(BTN_RIGHT)) level_sel = (level_sel + 1) % n;
			if ((in.hit(BTN_UP) || in.hit(BTN_DOWN)) && n > 10) level_sel = (level_sel + 10) % 20 < n ? (level_sel + 10) % 20 : level_sel;
			if (in.hit(BTN_LB)) level_sel = 0;
			if (in.hit(BTN_RB)) level_sel = n - 1;
		} else {
		if (in.hit(BTN_LEFT)) level_sel = (level_sel + n - 1) % n;
		if (in.hit(BTN_RIGHT)) level_sel = (level_sel + 1) % n;
		float cx, cy;
		cell_pos(level_sel, cx, cy);
		int row = cell_row(level_sel), last_row = cell_row(n - 1);
		if (in.hit(BTN_UP) && row > 0) level_sel = cell_in_row(row - 1, cx);
		if (in.hit(BTN_DOWN) && row < last_row) level_sel = cell_in_row(row + 1, cx);
		if (in.hit(BTN_LB)) level_sel = 0;
		if (in.hit(BTN_RB)) level_sel = n - 1;
		}
		if (level_sel != before) sfx(snd.move);
		if ((in.hit(BTN_A) || in.hit(BTN_START)) && level_sel >= prompt_unlocked) {
			sfx(snd.denied);
			flash(T("Fase bloqueada: passe as fases anteriores primeiro", "Locked: beat the levels before it first",
				"Nivel bloqueado: supera antes los anteriores"));
		} else if (in.hit(BTN_A) || in.hit(BTN_START)) launch(sel, false, level_sel + 1);
		else if (in.hit(BTN_B) || in.hit(BTN_BACK)) {
			sfx(snd.back);
			state = CONTINUE_PROMPT;
		}
		break;
	}
	case COUNTDOWN:
		if (in.hit(BTN_B) || in.hit(BTN_BACK)) {
			sfx(snd.back);
			sel = next_game;
			state = LAUNCHER;
			break;
		}
		if (in.hit(BTN_A) || in.hit(BTN_START)) countdown_ticks = 0;
		if (countdown_ticks > 1 && countdown_ticks % 60 == 0) sfx(snd.tick, 0.6f);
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

// a padlock, centred at (cx, cy)
static void padlock(float cx, float cy, float k = 1) {
	const unsigned body = 0xFFF2C230, dark = 0xFF6B4E10;
	auto r = [&](float x, float y, float w, float h, unsigned c) { draw_rect(cx + x * k, cy + y * k, w * k, h * k, c); };
	// the shackle: an arch of three bars
	r(-13, -26, 5, 16, 0xFFD8D8D8);
	r(8, -26, 5, 16, 0xFFD8D8D8);
	r(-13, -30, 26, 5, 0xFFD8D8D8);
	r(-19, -11, 38, 30, body);
	r(-19, -11, 38, 3, 0xFFFFE07A);
	r(-3, -2, 6, 6, dark);
	r(-1.5f, 3, 3, 9, dark);
}

// Red Ball 4 Volumes 1 and 2's level select, as the Flash games drew it (SelectLevel): red buttons with their number in white,
// the cup a level won shows (gold: all its score, silver: three quarters, bronze: half); the levels not reached grey;
// the pointed-at one green (its rollover), a size bigger. Its title on the orange ribbon, translated.
static void rb4_select_screen() {
	const int v = rb4_volume - 1;
	ui::draw_tex(rb4_map[v], 0, 0, 1280, 720);
	const char *title = T("ESCOLHA A FASE", "SELECT LEVEL", "ELIGE EL NIVEL");
	const float tsz = std::min(50.0f, 50 * 300 / ui::font.measure(title, 50)); // within the ribbon
	ui::font.draw(title, 192, 84 - tsz * 0.56f + 3, tsz, 0x60000000, 0);
	ui::font.draw(title, 189, 84 - tsz * 0.56f, tsz, 0xFFFFFFFF, 0);
	for (int i = 0; i < prompt_levels; i++) {
		float x, y;
		rb4_pos(i, x, y);
		bool open = i < prompt_unlocked, f = i == level_sel;
		const ui::Tex &b = f ? rb4_btn[v][1] : open ? rb4_btn[v][0] : rb4_btn[v][2];
		float s = f ? 1.12f + 0.04f * (0.5f + 0.5f * sinf(t * 0.12f)) : 1;
		ui::draw_tex(b, x - 80 * s, y - 75 * s, b.w * s, b.h * s);
		char n[8];
		snprintf(n, sizeof n, "%d", i + 1);
		const float sz = 56 * s, cy = y - sz * 0.56f;
		ui::font.draw(n, x + 2, cy + 3, sz, 0x50000000, 1);
		ui::font.draw(n, x, cy, sz, open || f ? 0xFFFFFFFF : 0xFFE0E0E0, 1);
		if (!open) padlock(x + 30 * s, y + 30 * s, 0.7f);
		int m = open ? rb4f::Rb4fGame::medal(i + 1, rb4_volume) : 0;
		if (m) ui::draw_tex(rb4_medal[v][m - 1], x - 80 * s, y - 75 * s, 160 * s, 150 * s);
	}
	const char *help = T("(A) Jogar     (B) Voltar     LB / RB: primeira / \xC3\xBAltima",
		"(A) Play     (B) Back     LB / RB: first / last", "(A) Jugar     (B) Volver     LB / RB: primero / \xC3\xBAltimo");
	float w = ui::font.measure(help, 28) + 40;
	draw_rect(640 - w / 2, 618, w, 40, 0xA0101830);
	ui::font.draw(help, 640, 622, 28, 0xFFFFFFFF, 1);
	if (level_sel >= prompt_unlocked) {
		const char *m = T("Bloqueada: passe as fases anteriores", "Locked: beat the levels before it", "Bloqueado: supera los niveles anteriores");
		float w2 = ui::font.measure(m, 28) + 40;
		draw_rect(640 - w2 / 2, 666, w2, 44, 0xC0101830);
		ui::font.draw(m, 640, 671, 28, 0xFFFFFFFF, 1);
	}
}

// Red Ball 3's level select, as the game drew it (selectlevel_415, LevelNum): the levels reached open (frame 1),
// the rest locked (frame 4, the padlock), the one to play next glowing red inside; the pointed-at one is LevelNum's
// "over" frame, a size bigger. Its title is the game's red lettering, translated.
static void rb3_select_screen() {
	ui::draw_tex(rb3_map, 0, 0, 1280, 720);
	const char *title = T("Escolha a fase", "Select Level", "Elige el nivel");
	ui::font.draw(title, 643, 52, 62, 0xFF392812, 1);
	ui::font.draw(title, 640, 49, 62, 0xFFFF0000, 1);
	const int now = std::min(prompt_unlocked, prompt_levels); // Program.currentLevel
	for (int i = 0; i < prompt_levels; i++) {
		float x, y;
		rb3_pos(i, x, y);
		bool open = i < prompt_unlocked, f = i == level_sel;
		const ui::Tex &b = !open ? rb3_btn[3] : f ? rb3_btn[1] : i == now - 1 ? rb3_cur : rb3_btn[0];
		if (f) { // the d-pad's: a pulsing white ring behind it, the launcher's way
			float pulse = 0.5f + 0.5f * sinf(t * 0.12f), s = 1.16f + 0.05f * pulse;
			float cx = x + 39, cy = y + 42.5f, w = b.w * s, h = b.h * s;
			ui::draw_tex(rb3_btn[0], cx - (39 + 32) * s, cy - (42.5f + 32) * s, w, h, 0.9f, 0xFFFFFF);
		}
		ui::draw_tex(b, x - 32, y - 32, b.w, b.h);
		if (open) { // numText: red, outlined dark brown
			char n[8];
			snprintf(n, sizeof n, "%d", i + 1);
			const float sz = f ? 48 : 44, cx = x + 39, cy = y + 42.5f - sz * 0.55f;
			for (int dx = -2; dx <= 2; dx += 2)
				for (int dy = -2; dy <= 2; dy += 2)
					if (dx || dy) ui::font.draw(n, cx + dx, cy + dy, sz, 0xFF392812, 1);
			ui::font.draw(n, cx, cy, sz, 0xFFFF0000, 1);
		}
	}
	const char *help = T("(A) Jogar     (B) Voltar     LB / RB: primeira / \xC3\xBAltima",
		"(A) Play     (B) Back     LB / RB: first / last", "(A) Jugar     (B) Volver     LB / RB: primero / \xC3\xBAltimo");
	float w = ui::font.measure(help, 28) + 40;
	draw_rect(640 - w / 2, 618, w, 40, 0xA0101830);
	ui::font.draw(help, 640, 622, 28, 0xFFFFFFFF, 1);
	if (level_sel >= prompt_unlocked) {
		const char *m = T("Bloqueada: passe as fases anteriores", "Locked: beat the levels before it", "Bloqueado: supera los niveles anteriores");
		float w2 = ui::font.measure(m, 28) + 40;
		draw_rect(640 - w2 / 2, 666, w2, 44, 0xC0101830);
		ui::font.draw(m, 640, 671, 28, 0xFFFFFFFF, 1);
	}
}

// Red Ball 2's level select, as the game drew it (Game frame "selectLevelMenu", MainLoader.frame8): grey buttons
// for the levels not reached, yellow for the rest, the pointed-at one a shade darker (orange); the level to play
// next glows red under the flag, or, all of them won, the crown sits on the last one
static void rb2_select_screen() {
	ui::draw_tex(rb2_map, 0, 0, 1280, 720);
	const char *title = T("Escolha a fase", "Select Level", "Elige el nivel");
	ui::font.draw(title, 643, 21, 60, 0xFF7A3A00, 1);
	ui::font.draw(title, 640, 18, 60, 0xFFFF9C00, 1);
	int main_n = std::min(20, main_levels());
	int now = std::min(prompt_unlocked, main_n); // the level the flag is on
	const float bw = rb2_btn[0].w * 1.0f, bh = rb2_btn[0].h * 1.0f;
	if (prompt_bonus > 0) {
		float x, y;
		rb2_pos(main_n, x, y);
		ui::font.draw(T("B\xC3\xB4nus", "Bonus", "Extra"), x + 2, y - 82, 34, 0xFF7A3A00, 1);
		ui::font.draw(T("B\xC3\xB4nus", "Bonus", "Extra"), x, y - 84, 34, 0xFFFF9C00, 1);
	}
	for (int i = 0; i < prompt_levels; i++) {
		float x, y;
		rb2_pos(i, x, y);
		bool open = i < prompt_unlocked, f = i == level_sel;
		if (f) { // the one the d-pad is on: a pulsing ring, the launcher's way
			float pulse = 0.5f + 0.5f * sinf(t * 0.12f), s = bw + 14 + 4 * pulse;
			ui::draw_tex(rb2_btn[0], x - s / 2, y - s / 2, s, s, 0.9f, 0xFFFFFF);
		}
		if (i == now - 1 && prompt_unlocked <= main_n) // GlowFilter(0xFF0000, 1, 2, 2, 10)
			ui::draw_tex(rb2_btn[0], x - bw / 2 - 4, y - bh / 2 - 4, bw + 8, bh + 8, 1, 0xFF0000);
		ui::draw_tex(rb2_btn[open ? (f ? 3 : 2) : (f ? 1 : 0)], x - bw / 2, y - bh / 2, bw, bh);
		char n[16];
		if (i < main_n) snprintf(n, sizeof n, "%d", i + 1);
		else snprintf(n, sizeof n, "B%d", i - main_n + 1);
		ui::font.draw(n, x, y - 20, 36, open ? 0xFF333333 : 0xFF555555, 1);
		if (!open) padlock(x + 20, y + 20, 0.42f);
	}
	if (prompt_unlocked <= main_n) {
		float x, y;
		rb2_pos(now - 1, x, y);
		// levelFlag at the button's x + 4, y - 29
		ui::draw_tex(rb2_flag, x + 4 * ui::kStageScale - rb2_flag.w / 2, y - 29 * ui::kStageScale - rb2_flag.h / 2, rb2_flag.w, rb2_flag.h);
	} else {
		// levelCrown, where the menu placed it (171, 300.95)
		float x = ui::kStageX + 171 * ui::kStageScale, y = 300.95f * ui::kStageScale;
		ui::draw_tex(rb2_crown, x - rb2_crown.w / 2, y - rb2_crown.h / 2, rb2_crown.w, rb2_crown.h);
	}
	// the right margin: what the buttons do
	const float hx = 1280 - ui::kStageX / 2;
	ui::font.draw(T("(A) Jogar", "(A) Play", "(A) Jugar"), hx, 300, 28, 0xFF1A2A55, 1);
	ui::font.draw(T("(B) Voltar", "(B) Back", "(B) Volver"), hx, 340, 28, 0xFF1A2A55, 1);
	ui::font.draw("LB / RB", hx, 400, 26, 0xFF1A2A55, 1);
	ui::font.draw(T("anterior /", "previous /", "anterior /"), hx, 430, 22, 0xFF1A2A55, 1);
	ui::font.draw(T("pr\xC3\xB3xima", "next", "siguiente"), hx, 454, 22, 0xFF1A2A55, 1);
	if (level_sel >= prompt_unlocked) {
		const char *m = T("Bloqueada: passe as fases anteriores", "Locked: beat the levels before it", "Bloqueado: supera los niveles anteriores");
		float w = ui::font.measure(m, 28) + 40;
		draw_rect(640 - w / 2, 662, w, 44, 0xC0101830);
		ui::font.draw(m, 640, 667, 28, 0xFFFFFFFF, 1);
	}
}

static void card(int i, float x, float y, float w, float h, bool focused) {
	const GameEntry &g = kGames[i];
	if (focused) {
		float pulse = 0.5f + 0.5f * sinf(t * 0.12f);
		draw_rect(x - 8, y - 8, w + 16, h + 16, 0xFFFFD000 | (unsigned)(155 + 100 * pulse) << 24);
	}
	draw_rect(x + 6, y + 8, w, h, 0x60000000);
	ui::draw_tex(!g.make ? card_locked : i == 1 ? card_rb2[settings().lang] : i == 2 && card_rb3.id ? card_rb3 : g.volume && card_rb4.id ? card_rb4 : card_rb1, x, y, w, h);
	// title strip; the volume at its right, the levels in a badge at the top right
	draw_rect(x, y + h - 62, w, 62, 0xC0101830);
	// (smaller when the title and its subtitle don't fit side by side)
	bool sub = g.volume || i == 0;
	float ts = 34, ss = 26;
	if (sub && ui::font.measure(g.title, ts) + ui::font.measure(subtitle(i), ss) + 44 > w) ts = 28, ss = 22;
	ui::font.draw(g.title, x + 16, y + h - 58 + (34 - ts) * 0.6f, ts, 0xFFFFFFFF);
	if (sub) ui::font.draw(subtitle(i), x + w - 16, y + h - 50 + (26 - ss) * 0.6f, ss, 0xFFFFD27A, 2);
	if ((i == 0 || i == kRb4) && focused) {
		const char *m = i == 0 ? T("(Y) Trocar mundo", "(Y) Switch world", "(Y) Cambiar mundo") : T("(Y) Trocar volume", "(Y) Switch volume", "(Y) Cambiar volumen");
		float mw = ui::font.measure(m, 22) + 16;
		draw_rect(x + w - mw, y + 40, mw, 30, 0xE0101830);
		ui::font.draw(m, x + w - 8, y + 43, 22, 0xFFFFFFFF, 2);
	}
	if (g.levels) {
		std::string lv = levels_text(i);
		float bw = ui::font.measure(lv, 24) + 20;
		draw_rect(x + w - bw, y, bw, 36, 0xE0101830);
		ui::font.draw(lv, x + w - 10, y + 4, 24, 0xFFFFD27A, 2);
	}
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
	} else {
		ui::font.draw(T("Nenhuma conta", "No profile", "Ning\xC3\xBAn perfil"), 1250, 18, 30, 0xFF1A2A55, 2);
	}
	const float w = 352, h = 220, gap = 42, x0 = (1280 - kCols * w - (kCols - 1) * gap) / 2;
	for (int i = 0; i < kCount; i++) {
		float x = x0 + (i % kCols) * (w + gap), y = 136 + (i / kCols) * (h + 32);
		card(i, x, y, w, h, i == sel && state == LAUNCHER);
	}
	ui::font.draw(T("Os jogos seguem em ordem: ao terminar um, o pr\xC3\xB3ximo come\xC3\xA7" "a.",
					  "The games go in order: when one ends, the next one starts.",
					  "Los juegos van en orden: al terminar uno, empieza el siguiente."), 640, 632, 26, 0xFF1A2A55, 1);
	ui::font.draw(T("(A) Jogar     (X) Configura\xC3\xA7\xC3\xB5" "es     Direcional: escolher", "(A) Play     (X) Settings     D-pad: choose",
					  "(A) Jugar     (X) Ajustes     Cruceta: elegir"), 640, 666, 28, 0xFF000000, 1);
}

static void splash_screen() {
	gfx::begin_frame(0x000000);
	float a = 1;
	if (splash_t < 20) a = splash_t / 20.0f;
	else if (splash_t > kSplashIn + kSplashHold) a = 1 - (splash_t - kSplashIn - kSplashHold) / (float)kSplashOut;
	a = std::max(0.0f, std::min(1.0f, a));
	// the ball falls in and bounces to rest, squashing a little where it lands
	const float rest = 255, size = 210;
	float y = rest, sx = 1, sy = 1;
	if (splash_t < kSplashIn) {
		float u = splash_t / (float)kSplashIn; // 0..1: a fall, then two smaller hops
		if (u < 0.5f) y = rest - 420 * (1 - (u / 0.5f) * (u / 0.5f));
		else if (u < 0.8f) { float v = (u - 0.5f) / 0.3f; y = rest - 90 * 4 * v * (1 - v); }
		else { float v = (u - 0.8f) / 0.2f; y = rest - 25 * 4 * v * (1 - v); }
		if (rest - y < 6) sx = 1.12f, sy = 0.88f;
	}
	float w = size * sx, h = size * sy;
	ui::draw_tex(splash_ball, 640 - w / 2, y - h / 2 + (size - h) / 2, w, h, a);
	unsigned al = (unsigned)(a * 255) << 24;
	// the name: red with a dark edge, under the ball
	const char *name = "BimaaDev";
	for (int dx = -3; dx <= 3; dx += 3)
		for (int dy = -3; dy <= 3; dy += 3)
			if (dx || dy) ui::font.draw(name, 640 + dx, 430 + dy, 120, al | 0x3A0000, 1);
	ui::font.draw(name, 640, 430, 120, al | 0xE01010, 1);
	ui::font.draw(T("Port feito por", "Port by", "Port hecho por"), 640, 405 - 12, 34, al | 0xC8C8C8, 1);
	ui::font.draw("Red Ball 360 Definitive Edition", 640, 580, 30, (unsigned)(a * 180) << 24 | 0xFFFFFF, 1);
	gfx::end_frame();
}

void render() {
	if (state == PLAYING) {
		game->render();
		return;
	}
	if (state == SPLASH) {
		splash_screen();
		return;
	}
	gfx::begin_frame(0x3C8CE6);
	launcher_screen();
	if (state == SETTINGS) settings_menu.render();
	if (state == LOADING) {
		draw_rect(0, 0, 1280, 720, 0x80000000);
		ui::panel(390, 290, 500, 140);
		ui::font.draw(T("Carregando...", "Loading...", "Cargando..."), 640, 315, 52, 0xFFD00000, 1);
		ui::font.draw(full_title(sel), 640, 375, 28, 0xFF333333, 1);
	}
	// while the console's own sign-in dialog is up, and while the profile's save opens, the launcher just stays as
	// it is: no window of its own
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
	if (state == LEVEL_SELECT && rb2_select()) rb2_select_screen();
	else if (state == LEVEL_SELECT && rb3_select()) rb3_select_screen();
	else if (state == LEVEL_SELECT && rb4_select()) rb4_select_screen();
	else if (state == LEVEL_SELECT) {
		draw_rect(0, 0, 1280, 720, 0x80000000);
		const float bottom = grid_bottom();
		ui::panel(160, 100, 960, bottom + 96 - 100);
		ui::font.draw(full_title(sel) + T(": escolher fase", ": choose level", ": elegir nivel"), 640, 112, 48, 0xFFD00000, 1);
		ui::font.draw(levels_text(sel), 640, 166, 28, 0xFF1A2A55, 1);
		if (prompt_bonus > 0)
			ui::font.draw(T("Fases b\xC3\xB4nus", "Bonus levels", "Niveles extra"), 640, bonus_label_y(), 32, 0xFFB07800, 1);
		const float cw = cell_w(), ch = kCellH;
		for (int i = 0; i < prompt_levels; i++) {
			float x, y;
			cell_pos(i, x, y);
			bool locked = i >= prompt_unlocked;
			bool bonus = i >= main_levels();
			bool f = i == level_sel;
			if (f) {
				float pulse = 0.5f + 0.5f * sinf(t * 0.12f);
				draw_rect(x - 6, y - 6, cw + 12, ch + 12, 0xFFFFD000 | (unsigned)(155 + 100 * pulse) << 24);
			}
			draw_rect(x, y, cw, ch, locked ? (f ? 0xFF8A5050 : 0xFF6A6F7A) : f ? 0xFFD00000 : bonus ? 0xFFB07800 : 0xFF1A2A55);
			char n[16];
			if (bonus) snprintf(n, sizeof n, "B%d", i - main_levels() + 1);
			else snprintf(n, sizeof n, "%d", i + 1);
			if (locked) {
				ui::font.draw(n, x + 8, y + 2, 26, 0xC0FFFFFF);
				padlock(x + cw / 2 + 8, y + ch / 2 + 12);
			} else {
				ui::font.draw(n, x + cw / 2, y + (bonus ? 18 : 12), bonus ? 42 : 52, 0xFFFFFFFF, 1);
			}
		}
		if (level_sel >= prompt_unlocked)
			ui::font.draw(T("Bloqueada: passe as fases anteriores", "Locked: beat the levels before it", "Bloqueado: supera los niveles anteriores"),
				640, bottom + 12, 26, 0xFF8A2020, 1);
		ui::font.draw(T("(A) Jogar      (B) Voltar      Direcional: escolher", "(A) Play      (B) Back      D-pad: choose",
						  "(A) Jugar      (B) Volver      Cruceta: elegir"), 640, bottom + 46, 28, 0xFF333333, 1);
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
