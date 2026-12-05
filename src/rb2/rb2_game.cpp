#include "rb2_game.h"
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

namespace rb2 {

// continue, restart, settings, quit
static const int kPauseItems = 4;

static Library &library() {
	static Library lib;
	return lib;
}
static int trace_ = 0;
static bool loaded = false; // the library and the sounds, kept between plays of this game

void Rb2Game::release_assets() {
	if (!loaded) return;
	DisplayObject::clear_frame_scripts();
	sound.unload();
	library().unload();
	loaded = false;
}

// ------------------------------------------------------------------------------------------------ save
// level: where "continue" starts; max: the furthest level reached (the level select opens up to it); score
static bool read_save(int &level, int &max, int &score) {
	std::string s;
	level = 0;
	max = 1;
	score = 0;
	if (!plat::load_save("rb2", s)) return false;
	const char *p;
	if ((p = strstr(s.c_str(), "level="))) level = atoi(p + 6);
	if ((p = strstr(s.c_str(), "max="))) max = atoi(p + 4);
	if ((p = strstr(s.c_str(), "score="))) score = atoi(p + 6);
	max = std::max(1, std::min(max, Rb2Game::kLevels + Rb2Game::kBonus));
	return true;
}

int Rb2Game::saved_level() const {
	int level, max, sc;
	read_save(level, max, sc);
	return level > 1 && level <= kLevels + kBonus ? level : 0;
}

int Rb2Game::levels_unlocked() const {
	int level, max, sc;
	read_save(level, max, sc);
	return std::max(max, level);
}

void Rb2Game::load_save() {
	int level, sc;
	read_save(level, max_, sc);
	max_ = std::max(max_, level);
}

void Rb2Game::save_progress() {
	char buf[96];
	int level = m_currId > kLevels + kBonus ? 1 : m_currId;
	snprintf(buf, sizeof buf, "level=%d\nmax=%d\nscore=%d\n", level, max_, score);
	plat::store_save("rb2", buf);
}

// ------------------------------------------------------------------------------------------------ comics
// The comics' texts are drawn in their pages (in English): shown translated under the page.
static const char *const kComicText[3][6][3] = {
	{
		{"Um dia a Red Ball, Rei da Monarquia das Bolas, passeava pelo seu pa\xC3\xADs com a sua coroa.", "", "Un d\xC3\xAD" "a la Red Ball, Rey de la Monarqu\xC3\xAD" "a de las Bolas, paseaba por su pa\xC3\xADs con su corona."},
		{"Era um dia muito quente e a Red Ball estava muito feliz.  - Ei! Que dia incr\xC3\xADvel!", "", "Era un d\xC3\xAD" "a muy caluroso y la Red Ball estaba muy feliz.  - \xC2\xA1" "Eh! \xC2\xA1Qu\xC3\xA9 d\xC3\xAD" "a tan genial!"},
		{"De repente, um vento forte veio do nada e pegou a Red Ball de surpresa...", "", "De repente, un fuerte viento sali\xC3\xB3 de la nada y sorprendi\xC3\xB3 a la Red Ball..."},
		{"A Red Ball ficou muito preocupada.  - Cad\xC3\xAA a minha coroa? Como v\xC3\xA3o me tratar sem a minha coroa?", "", "La Red Ball se preocup\xC3\xB3 mucho.  - \xC2\xBF" "D\xC3\xB3nde est\xC3\xA1 mi corona? \xC2\xBF" "C\xC3\xB3mo me tratar\xC3\xA1n sin mi corona?"},
		{"Ela come\xC3\xA7ou a procurar, mas sem sucesso.  - Coroa? Algu\xC3\xA9m viu a minha coroa???", "", "Empez\xC3\xB3 a buscar, pero sin \xC3\xA9xito.  - \xC2\xBF" "Corona? \xC2\xBF" "Alguien ha visto mi corona???"},
		{"Claramente ela precisa da sua ajuda... que comece a aventura!  - EU PRECISO ACHAR A MINHA COROA!", "", "Est\xC3\xA1 claro que necesita tu ayuda... \xC2\xA1que empiece la aventura!  - \xC2\xA1TENGO QUE ENCONTRAR MI CORONA!"},
	},
	{
		{"A Red Ball est\xC3\xA1 muito feliz por achar a sua coroa.  - Ei! Obrigado pela ajuda!", "", "La Red Ball est\xC3\xA1 muy feliz de encontrar su corona.  - \xC2\xA1" "Eh! \xC2\xA1Gracias por tu ayuda!"},
		{"Mas ela est\xC3\xA1 triste por se despedir de voc\xC3\xAA, e vai sentir falta da sua companhia.  - Vou ficar entediada sem voc\xC3\xAA!", "", "Pero est\xC3\xA1 triste por despedirse de ti, y echar\xC3\xA1 de menos tu compa\xC3\xB1\xC3\xAD" "a.  - \xC2\xA1Me aburrir\xC3\xA9 sin ti!"},
		{"Mas... not\xC3\xAD" "cias de mais aventuras a animaram!  - Quer jogar 5 fases b\xC3\xB4nus?", "", "Pero... \xC2\xA1noticias de m\xC3\xA1s aventuras la animaron!  - \xC2\xBFQuieres jugar 5 niveles extra?"},
	},
	{
		{"Obrigado por jogar! Isto n\xC3\xA3o \xC3\xA9 o fim...  - Red & Blue Balls em breve!", "", "\xC2\xA1Gracias por jugar! Esto no es el final...  - \xC2\xA1Red & Blue Balls muy pronto!"},
	},
};

void Rb2Game::OpenComic(Comic c) {
	CloseComic();
	comic_ = c;
	const char *cls = c == PRE_GAME ? "PreGameComics" : c == AFTER_GAME ? "AfterGameComics" : "AfterBonusLevelsComics";
	comic_clip_ = DisplayObject::create_class(&library(), cls);
	pages_ = c == PRE_GAME ? 6 : c == AFTER_GAME ? 3 : 1;
	turn_last_ = c != AFTER_BONUS; // (bonusAvailable: the after-game comic's last page starts the bonus levels)
	page_no_ = 1;
	page_ = nullptr;
	pre_frame_time_ = 0;
	page_t_ = 0;
	end_delay_ = -1;
	if (comic_clip_) {
		// the King.com buttons of the last pages lead nowhere here
		for (int i = 0; i < comic_clip_->num_children(); i++)
			if (comic_clip_->child_at(i)->name == "skipButton") comic_clip_->child_at(i)->visible = false;
	}
	sound.StopLoop();
	sound.PlayLoop(1);
}

void Rb2Game::CloseComic() {
	delete comic_clip_;
	comic_clip_ = nullptr;
	page_ = nullptr;
	comic_ = NONE;
}

void Rb2Game::TickComic(const Input &in) {
	pre_frame_time_++;
	if (comic_clip_) comic_clip_->advance();
	// the page turning away: x to -300, half as wide, sheared (15 frames, easeInCubic)
	if (page_) {
		page_t_++;
		float k = Tweener::ease(Tweener::EASE_IN_CUBIC, (float)std::min(page_t_, 15), 0, 1, 15);
		Matrix m;
		m.a = 1 - 0.5f * k;
		m.b = -0.25f * k;
		m.d = 1;
		m.tx = page_x0_ - 300 * k;
		page_->set_matrix(m);
		if (page_t_ >= 15) {
			page_->visible = false;
			page_ = nullptr;
		}
	}
	bool skip = comic_ == PRE_GAME && (in.hit(BTN_B) || in.hit(BTN_START) || in.hit(BTN_BACK));
	bool turn = in.hit(BTN_A) || in.hit(BTN_RIGHT);
	if (comic_ == AFTER_BONUS) {
		// the last page stays (its "main menu" button): here A ends the game
		if (pre_frame_time_ > 10 && (turn || in.hit(BTN_B) || in.hit(BTN_START) || in.hit(BTN_BACK))) {
			sound.Play(SND_MENU_SELECT);
			completed_ = true;
			exit_ = true;
		}
		return;
	}
	if (end_delay_ < 0 && turn && pre_frame_time_ > 10 && page_no_ <= pages_ && comic_clip_) {
		if (page_) page_->visible = false;
		page_ = comic_clip_->child("comicsFrame" + std::to_string(page_no_));
		if (page_) {
			page_x0_ = page_->x();
			page_t_ = 0;
			page_no_++;
			pre_frame_time_ = 0;
			sound.Play(SND_TURN_PAGE);
		}
		if (page_no_ > pages_) end_delay_ = comic_ == PRE_GAME ? 15 : 3; // lastFrameDelayTime, in frames
	}
	if (skip) {
		sound.Play(SND_MENU_SELECT);
		end_delay_ = 0;
	}
	if (end_delay_ >= 0 && end_delay_-- == 0) {
		Comic c = comic_;
		CloseComic();
		sound.StopLoop();
		sound.PlayRandomLoop();
		if (c == PRE_GAME) {
			SetLevel(m_currId);
		} else if (c == AFTER_GAME) {
			// StartBonusGame
			Level::bonusPlaying = true;
			m_currId = kLevels + 1;
			SetLevel(m_currId);
		}
		jump_lock_ = true;
	}
}

// ------------------------------------------------------------------------------------------------ game
bool Rb2Game::start(bool continue_progress) {
	if (!loaded) {
		if (!library().load("rb2")) return false;
		sound.load();
		loaded = true;
	}
	SetupFrameScripts(&library());
	load_save();
	completed_ = exit_ = pause_ = quit_ = false;
	Level::bonusPlaying = false;
	ResetLevelsInfo();
	Level::instructions[3] = false;
	Level::fullRunFlag = false;
	int saved = saved_level();
	m_currId = continue_progress && saved ? saved : 1;
	if (!continue_progress && chosen_level_ >= 1 && chosen_level_ <= kLevels + kBonus) m_currId = chosen_level_;
	bool from_start = !continue_progress && chosen_level_ == 0;
	chosen_level_ = 0;
	entered = m_currId;
	Level::bonusPlaying = m_currId > kLevels;
	if (!continue_progress) score = 0;
	else {
		int l, m;
		read_save(l, m, score);
	}
	if (plat::dev_mode && getenv("RB_LEVEL")) {
		m_currId = atoi(getenv("RB_LEVEL"));
		from_start = false;
	}
	entered = m_currId;
	Level::bonusPlaying = m_currId > kLevels;
	if (plat::dev_mode && getenv("RB_CHECKPOINT")) Level::lastCheckNum = atoi(getenv("RB_CHECKPOINT"));
	clockDisp.lastLevelCompleted = 0;
	clockDisp.reset();
	if (entered != 1) clockDisp.unpause();
	Level::beginFlag = entered == 1;
	if (from_start && !(plat::dev_mode && getenv("RB_NO_COMICS"))) {
		OpenComic(PRE_GAME);
	} else {
		sound.StopLoop();
		sound.PlayRandomLoop();
		SetLevel(m_currId);
	}
	jump_lock_ = true;
	return true;
}

void Rb2Game::stop() {
	CloseComic();
	delete level_;
	level_ = nullptr;
	Tweener::remove_all();
	sound.StopAll();
	audio::stop_all();
}

void Rb2Game::ResetLevelsInfo() {
	Level::lastCheckNum = 0;
	Level::starsCollected = 0;
	Level::diesOnThisLevel = 0;
	Level::starsCollectedNumbers.clear();
	bool i3 = Level::instructions[3];
	for (bool &b : Level::instructions) b = false;
	Level::instructions[3] = i3;
}

void Rb2Game::SetLevel(int id) {
	sound.StopFX();
	Tweener::remove_all();
	delete level_;
	level_ = nullptr;
	m_currId = id;
	if (m_currId == 21 && !Level::fullRunFlag && Level::lastCheckNum == 0) {
		clockDisp.reset();
		clockDisp.unpause();
	}
	if (m_currId != 21) Level::fullRunFlag = false;
	level_ = CreateLevel(&library(), id);
}

// R: the level again, from its last checkpoint
void Rb2Game::Restart() {
	if (m_currId == entered && Level::lastCheckNum == 0) {
		clockDisp.reset();
		if (m_currId != 1) clockDisp.unpause();
		Level::beginFlag = true;
	}
	score -= 100;
	++Level::diesOnThisLevel;
	SetLevel(m_currId);
}

void Rb2Game::Pause(bool p) {
	pause_ = p;
	menu_sel_ = 0;
	if (pause_) {
		Tweener::pause_all();
		sound.StopFX();
	} else {
		Tweener::resume_all();
		jump_lock_ = true;
	}
	sound.Play(SND_PAUSE);
}

void Rb2Game::Won() {
	plat::log("rb2: level %d won at %s, score %d", m_currId, clockDisp.text.c_str(), score);
	++m_currId;
	ResetLevelsInfo();
	if (m_currId <= kLevels + kBonus) max_ = std::max(max_, m_currId);
	if (m_currId <= kLevels) {
		// (the original went back to its level menu after levels 4, 9 and 14: here the game goes on)
		save_progress();
		SetLevel(m_currId);
		return;
	}
	if (Level::bonusPlaying) {
		if (m_currId <= kLevels + kBonus) {
			save_progress();
			SetLevel(m_currId);
			return;
		}
		save_progress();
		delete level_;
		level_ = nullptr;
		OpenComic(AFTER_BONUS);
		return;
	}
	max_ = std::max(max_, kLevels + 1);
	save_progress();
	delete level_;
	level_ = nullptr;
	OpenComic(AFTER_GAME);
}

void Rb2Game::tick(const Input &in) {
	sound.Update();
	audio::stream_update();
	if (comic_ != NONE) {
		TickComic(in);
		return;
	}
	if (!level_) return;
	if (quit_) {
		if (in.hit(BTN_A)) {
			exit_ = true;
			ResetLevelsInfo();
		}
		if (in.hit(BTN_B) || in.hit(BTN_BACK)) {
			quit_ = false;
			Tweener::resume_all();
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
		if (menu_sel_ != before) sound.Play(SND_MENU_MOVE);
		int choose = in.hit(BTN_A) ? menu_sel_ : -1;
		if (in.hit(BTN_START) || in.hit(BTN_B)) choose = 0;
		if (in.hit(BTN_X)) choose = 1;
		if (in.hit(BTN_BACK)) choose = 3;
		if (choose == 2) {
			sound.Play(SND_MENU_SELECT);
			settings_menu_.preview_sound = sound.sound_id(SND_STAR_COLLECT);
			settings_menu_.open();
		}
		if (choose == 0) Pause(false);
		if (choose == 1) {
			Pause(false);
			Restart();
		}
		if (choose == 3) {
			sound.Play(SND_MENU_SELECT);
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
		Tweener::pause_all();
		sound.StopFX();
		quit_ = true;
		return;
	}
	if (in.hit(BTN_X)) {
		Restart();
		sound.Play(SND_MENU_SELECT);
	}
	play_tick(in);
}

void Rb2Game::play_tick(const Input &in) {
	Button jump_button = settings().jump_button;
	bool jump_up = settings().jump_up;
	bool jump_held = in.held(jump_button) || (jump_up && in.held(BTN_UP));
	bool jump_hit = in.hit(jump_button) || (jump_up && in.hit(BTN_UP));
	if (jump_lock_ && !jump_held) jump_lock_ = false;
	bool jump_now = !jump_lock_ && jump_held;
	// key events as the level listened for them (and key repeat while held)
	if (in.hit(BTN_LEFT) || in.held(BTN_LEFT)) level_->KeyDown(Level::KEY_LEFT);
	if (in.hit(BTN_RIGHT) || in.held(BTN_RIGHT)) level_->KeyDown(Level::KEY_RIGHT);
	if (in.hit(BTN_DOWN) || in.held(BTN_DOWN)) level_->KeyDown(Level::KEY_DOWN);
	if ((jump_hit && jump_now) || jump_now) level_->KeyDown(Level::KEY_UP);
	if (!in.held(BTN_LEFT)) level_->KeyUp(Level::KEY_LEFT);
	if (!in.held(BTN_RIGHT)) level_->KeyUp(Level::KEY_RIGHT);
	if (!in.held(BTN_DOWN)) level_->KeyUp(Level::KEY_DOWN);
	if (!jump_now) level_->KeyUp(Level::KEY_UP);

	// a frame: the timelines, the tweens, Game.Update, then the clock's frame timers
	level_->m_sprite->advance();
	Tweener::update();
	level_->Update();
	level_->WaterWaves();
	clockDisp.Update();
	level_->incrementTimers();
	if (plat::dev_mode && getenv("RB_TRACE") && ++trace_ % atoi(getenv("RB_TRACE")) == 0)
		plat::log("rb2 trace: sprite %.1f,%.1f player %.1f,%.1f v %.2f live %d status %d", level_->m_sprite->x(), level_->m_sprite->y(),
			level_->player->x(), level_->player->y(), level_->player->body->GetLinearVelocity().y, level_->player->Live(), level_->GetStatus());
	if (level_->GetStatus() == LevelStatus::WIN || (plat::dev_mode && in.hit(BTN_RB))) {
		Won();
	} else if (level_->GetStatus() == LevelStatus::LOSE) {
		plat::log("rb2: level %d lost", m_currId);
		score -= 100;
		++Level::diesOnThisLevel;
		SetLevel(m_currId);
	}
}

// ------------------------------------------------------------------------------------------------ drawing
static void hud_box(float x, float y, const std::string &text, int align) {
	float w = ui::font.measure(text, 30) + 28;
	float bx = align == 2 ? x - w : x;
	draw_rect(bx, y, w, 44, 0x90FFFFFF);
	ui::font.draw(text, bx + 14, y + 4, 30, 0xFF000000);
}

void Rb2Game::render() {
	gfx::begin_frame(0x000000);
	Matrix view = ui::stage_view();
	if (comic_ != NONE) {
		if (comic_clip_) comic_clip_->render(view, 1, nullptr);
		draw_rect(0, 0, ui::kStageX, 720, 0xFF000000);
		draw_rect(1280 - ui::kStageX, 0, ui::kStageX, 720, 0xFF000000);
		int lang = settings().lang;
		int ci = comic_ == PRE_GAME ? 0 : comic_ == AFTER_GAME ? 1 : 2;
		int page = std::min(page_no_, pages_) - 1;
		if (lang != LANG_EN && page >= 0) {
			const char *text = kComicText[ci][page][lang == LANG_PT ? 0 : 2];
			if (text && *text) {
				// two lines at most, over the page's lower part
				std::string s = text;
				float size = 28;
				std::string l1 = s, l2;
				if (ui::font.measure(s, size) > 1180) {
					size_t cut = s.find("  - ");
					if (cut == std::string::npos) cut = s.rfind(' ', s.size() / 2 + 10);
					l1 = s.substr(0, cut);
					l2 = s.substr(cut + 2);
				}
				float h = l2.empty() ? 50 : 88;
				draw_rect(40, 712 - h - 50, 1200, h, 0xD0101830);
				ui::font.draw(l1, 640, 712 - h - 44, size, 0xFFFFFFFF, 1);
				if (!l2.empty()) ui::font.draw(l2, 640, 712 - h - 6, size, 0xFFFFE070, 1);
			}
		}
		const char *hint = comic_ == PRE_GAME ? T("(A) Virar p\xC3\xA1gina     (B) Pular", "(A) Turn the page     (B) Skip", "(A) Pasar p\xC3\xA1gina     (B) Saltar")
						 : comic_ == AFTER_GAME ? T("(A) Virar p\xC3\xA1gina", "(A) Turn the page", "(A) Pasar p\xC3\xA1gina")
												: T("(A) Voltar ao launcher", "(A) Back to the launcher", "(A) Volver al launcher");
		ui::font.draw(hint, 640, 684, 24, 0xFFFFFFFF, 1);
		gfx::end_frame();
		return;
	}
	if (level_) {
		level_->m_sprite->render(view, (pause_ || quit_) ? 0.5f : 1.0f, nullptr);
		// the ball's help text (HelpText), at its right
		Player *p = level_->player;
		if (p->hasHelp && p->helpAlpha > 0.01f) {
			float sx, sy, gx, gy;
			level_->m_sprite->matrix().apply(p->x() + 14, p->y() - 4, sx, sy);
			view.apply(sx, sy, gx, gy);
			std::string text = tr(p->helpText);
			float size = 26, w = ui::font.measure(text, size) + 24;
			gx = std::min(gx, 1270 - w);
			unsigned a = (unsigned)(std::min(1.0f, p->helpAlpha / 0.7f) * 255);
			draw_rect(gx, gy - 20, w, 40, (unsigned)(a * 0.85f) << 24 | 0xFFFFFF);
			ui::font.draw(text, gx + 12, gy - 18, size, a << 24 | 0x202020);
		}
	}
	// the board: clock, level, stars, score
	draw_rect(20, 18, ui::mono.measure(clockDisp.text, 30) + 28, 46, 0x90FFFFFF);
	ui::mono.draw(clockDisp.text, 34, 24, 30, 0xFF000000);
	char buf[64];
	if (m_currId > kLevels) snprintf(buf, sizeof buf, "%s %d/%d", T("B\xC3\xB4nus", "Bonus", "Extra"), m_currId - kLevels, kBonus);
	else snprintf(buf, sizeof buf, "%s %02d", T("Fase", "Level", "Nivel"), m_currId);
	hud_box(1260, 18, buf, 2);
	if (level_) {
		snprintf(buf, sizeof buf, "%s %d/%d", T("Estrelas", "Stars", "Estrellas"), Level::starsCollected, level_->starsNeed);
		hud_box(1260, 70, buf, 2);
	}
	snprintf(buf, sizeof buf, "%s %05d", T("Pontos", "Score", "Puntos"), std::max(0, score));
	hud_box(20, 70, buf, 0);
	std::string hint = T("Pular: ", "Jump: ", "Saltar: ") + jump_keys() +
		T("    Baixo: frear    X: reiniciar    START: pausa    BACK: sair", "    Down: brake    X: restart    START: pause    BACK: quit",
		  "    Abajo: frenar    X: reiniciar    START: pausa    BACK: salir");
	ui::font.draw(hint, 640, 690, 22, 0x99222222, 1);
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
	gfx::end_frame();
}

} // namespace rb2
