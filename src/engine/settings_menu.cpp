#include "settings_menu.h"
#include "audio.h"
#include "display.h"
#include "settings.h"
#include "ui.h"
#include <string>

enum { ITEM_LANG, ITEM_MUSIC, ITEM_SFX, ITEM_JUMP_UP, ITEM_JUMP_BUTTON, ITEM_BACK, ITEM_COUNT };

static void step_volume(int &v, int step) {
	v += step;
	if (v < 0) v = 0;
	if (v > kVolumeSteps) v = kVolumeSteps;
}

bool SettingsMenu::tick(const Input &in) {
	if (!open_) return false;
	Settings &st = settings();
	if (in.hit(BTN_UP)) sel_ = (sel_ + ITEM_COUNT - 1) % ITEM_COUNT;
	if (in.hit(BTN_DOWN)) sel_ = (sel_ + 1) % ITEM_COUNT;
	if ((in.hit(BTN_UP) || in.hit(BTN_DOWN)) && move_sound) audio::play(move_sound);
	int step = in.hit(BTN_RIGHT) ? 1 : in.hit(BTN_LEFT) ? -1 : 0;
	// A changes the switches too (and goes round the volumes)
	if (in.hit(BTN_A) && sel_ != ITEM_BACK) step = 1;
	if (step) {
		if (change_sound && sel_ != ITEM_SFX) audio::play(change_sound);
		switch (sel_) {
		case ITEM_LANG: st.lang = (st.lang + LANG_COUNT + step) % LANG_COUNT; break;
		case ITEM_MUSIC:
			if (in.hit(BTN_A) && st.music_volume == kVolumeSteps) st.music_volume = 0;
			else step_volume(st.music_volume, step);
			apply_audio_settings();
			break;
		case ITEM_SFX:
			if (in.hit(BTN_A) && st.sfx_volume == kVolumeSteps) st.sfx_volume = 0;
			else step_volume(st.sfx_volume, step);
			apply_audio_settings();
			if (preview_sound) audio::play(preview_sound);
			break;
		case ITEM_JUMP_UP: st.jump_up = !st.jump_up; break;
		case ITEM_JUMP_BUTTON: {
			int k = 0;
			for (int i = 0; i < kJumpButtonCount; i++)
				if (kJumpButtons[i] == st.jump_button) k = i;
			st.jump_button = kJumpButtons[(k + kJumpButtonCount + step) % kJumpButtonCount];
			break;
		}
		}
	}
	if ((sel_ == ITEM_BACK && in.hit(BTN_A)) || in.hit(BTN_B) || in.hit(BTN_BACK) || in.hit(BTN_START)) {
		save_settings();
		open_ = false;
		if (close_sound) audio::play(close_sound);
	}
	return open_;
}

// A volume as ten blocks, the ones it reaches filled.
static void draw_volume(int v, float right, float y, bool focused) {
	const float bw = 20, gap = 5, bh = 30;
	float x0 = right - 40 - kVolumeSteps * (bw + gap);
	unsigned on = focused ? 0xFFFFE0A0 : 0xFFD00000, off = focused ? 0x60FFFFFF : 0x401A2A55;
	ui::font.draw("<", x0 - 30, y, 36, on);
	for (int i = 0; i < kVolumeSteps; i++) draw_rect(x0 + i * (bw + gap), y + 6, bw, bh, i < v ? on : off);
	ui::font.draw(">", right, y, 36, on, 2);
}

void SettingsMenu::render() const {
	if (!open_) return;
	const Settings &st = settings();
	draw_rect(0, 0, 1280, 720, 0x80000000);
	ui::panel(150, 60, 980, 600);
	ui::font.draw(T("Configura\xC3\xA7\xC3\xB5" "es", "Settings", "Ajustes"), 640, 76, 52, 0xFFD00000, 1);
	const char *labels[ITEM_COUNT] = {T("Idioma", "Language", "Idioma"), T("M\xC3\xBAsica", "Music", "M\xC3\xBAsica"),
		T("Efeitos sonoros", "Sound effects", "Efectos de sonido"),
		T("Pular apontando para cima", "Jump by pointing up", "Saltar apuntando arriba"),
		T("Bot\xC3\xA3o de pular", "Jump button", "Bot\xC3\xB3n de saltar"), T("Voltar", "Back", "Volver")};
	std::string values[ITEM_COUNT] = {lang_name(st.lang), "", "",
		st.jump_up ? T("Sim", "Yes", "S\xC3\xAD") : T("N\xC3\xA3o", "No", "No"), button_name(st.jump_button), ""};
	for (int i = 0; i < ITEM_COUNT; i++) {
		float y = 158 + i * 64;
		bool f = i == sel_;
		if (f) draw_rect(190, y - 6, 900, 56, 0xFFD00000);
		unsigned c = f ? 0xFFFFFFFF : 0xFF1A2A55;
		if (i == ITEM_BACK) {
			ui::font.draw(labels[i], 640, y, 36, c, 1);
		} else {
			ui::font.draw(labels[i], 215, y, 36, c);
			if (i == ITEM_MUSIC) draw_volume(st.music_volume, 1065, y, f);
			else if (i == ITEM_SFX) draw_volume(st.sfx_volume, 1065, y, f);
			else ui::font.draw(std::string("<  ") + values[i] + "  >", 1065, y, 36, f ? 0xFFFFE0A0 : 0xFFD00000, 2);
		}
	}
	// what the jump settings mean, in a sentence
	std::string how = T("No jogo, pula com: ", "In the game, jump with: ", "En el juego, se salta con: ") + jump_keys();
	if (st.jump_up) how += T(" (anal\xC3\xB3gico ou direcional)", " (stick or D-pad)", " (stick o cruceta)");
	ui::font.draw(how, 640, 552, 28, 0xFF333333, 1);
	ui::font.draw(T("Direcional: escolher e mudar     (B) Voltar", "D-pad: choose and change     (B) Back",
					  "Cruceta: elegir y cambiar     (B) Volver"), 640, 600, 26, 0xFF555555, 1);
}
