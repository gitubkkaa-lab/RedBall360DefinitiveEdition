#include "settings.h"
#include "audio.h"
#include "platform.h"
#include <cstdio>
#include <cstring>

static Settings g_settings;

Settings &settings() { return g_settings; }

// X restarts and Y switches the sound in the games, so neither may jump.
const Button kJumpButtons[] = {BTN_A, BTN_B, BTN_LB, BTN_RB};
const int kJumpButtonCount = sizeof kJumpButtons / sizeof kJumpButtons[0];

const char *button_name(Button b) {
	switch (b) {
	case BTN_A: return "A";
	case BTN_B: return "B";
	case BTN_X: return "X";
	case BTN_Y: return "Y";
	case BTN_LB: return "LB";
	case BTN_RB: return "RB";
	case BTN_START: return "START";
	case BTN_BACK: return "BACK";
	default: return "?";
	}
}

std::string jump_keys() {
	std::string s = button_name(settings().jump_button);
	if (settings().jump_up) s += T(" ou para cima", " or Up", " o arriba");
	return s;
}

const char *lang_name(int lang) {
	switch (lang) {
	case LANG_EN: return "English";
	case LANG_ES: return "Espa\xC3\xB1ol";
	default: return "Portugu\xC3\xAAs (Brasil)";
	}
}

void load_settings() {
	std::string s;
	if (!plat::load_config(s)) return;
	int lang = g_settings.lang, up = g_settings.jump_up, button = g_settings.jump_button;
	int music = g_settings.music_volume, sfx = g_settings.sfx_volume;
	const char *p;
	if ((p = strstr(s.c_str(), "lang="))) sscanf(p, "lang=%d", &lang);
	if ((p = strstr(s.c_str(), "jump_up="))) sscanf(p, "jump_up=%d", &up);
	if ((p = strstr(s.c_str(), "jump_button="))) sscanf(p, "jump_button=%d", &button);
	if ((p = strstr(s.c_str(), "music="))) sscanf(p, "music=%d", &music);
	if ((p = strstr(s.c_str(), "sfx="))) sscanf(p, "sfx=%d", &sfx);
	if (music >= 0 && music <= kVolumeSteps) g_settings.music_volume = music;
	if (sfx >= 0 && sfx <= kVolumeSteps) g_settings.sfx_volume = sfx;
	if (lang >= 0 && lang < LANG_COUNT) g_settings.lang = lang;
	g_settings.jump_up = up != 0;
	apply_audio_settings();
	for (int i = 0; i < kJumpButtonCount; i++)
		if (kJumpButtons[i] == button) g_settings.jump_button = kJumpButtons[i];
}

void save_settings() {
	char buf[128];
	snprintf(buf, sizeof buf, "lang=%d\njump_up=%d\njump_button=%d\nmusic=%d\nsfx=%d\n", g_settings.lang,
		g_settings.jump_up ? 1 : 0, (int)g_settings.jump_button, g_settings.music_volume, g_settings.sfx_volume);
	plat::store_config(buf);
}

// Each step is a like step in loudness: the gain falls off as a square, not a line.
static float gain(int steps) {
	float v = steps / (float)kVolumeSteps;
	return v * v;
}

void apply_audio_settings() {
	audio::set_group_volume(audio::GROUP_MUSIC, gain(g_settings.music_volume));
	audio::set_group_volume(audio::GROUP_SFX, gain(g_settings.sfx_volume));
}
