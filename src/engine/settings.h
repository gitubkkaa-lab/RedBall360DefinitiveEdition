// The player's settings (language, how to jump), kept for the whole console rather than per profile: the
// launcher shows them before anyone signs in.
#pragma once
#include "input.h"
#include <string>

enum Lang { LANG_PT, LANG_EN, LANG_ES, LANG_COUNT };

struct Settings {
	int lang = LANG_PT;
	bool jump_up = true;           // the stick or d-pad up jumps too
	Button jump_button = BTN_A;    // the button that jumps
	int music_volume = 10;         // 0..10
	int sfx_volume = 10;           // 0..10
};

Settings &settings();
void load_settings();
void save_settings();
void apply_audio_settings(); // the volumes to the mixer
const int kVolumeSteps = 10;

// The text in the language chosen.
inline const char *T(const char *pt, const char *en, const char *es) {
	int l = settings().lang;
	return l == LANG_EN ? en : l == LANG_ES ? es : pt;
}
// The buttons a jump may take, in the order the settings cycle through them.
extern const Button kJumpButtons[];
extern const int kJumpButtonCount;
const char *button_name(Button b);
// "A", or "A or Up" when up jumps too, in the language chosen.
std::string jump_keys();
const char *lang_name(int lang);
