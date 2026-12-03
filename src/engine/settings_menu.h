// The settings screen, the same in the launcher and in a game's pause menu: language, music and effects volumes,
// and how to jump. Changes apply at once; closing it saves them.
#pragma once
#include "input.h"

class SettingsMenu {
public:
	void open() { open_ = true; sel_ = 0; }
	bool is_open() const { return open_; }
	// One tick of input while open; false once it closed (B, BACK, START or "Voltar").
	bool tick(const Input &in);
	void render() const;
	int preview_sound = 0; // played at the effects volume when that changes (0: none)
	// menu sounds (0: none): moving between items, changing one, closing
	int move_sound = 0, change_sound = 0, close_sound = 0;

private:
	bool open_ = false;
	int sel_ = 0;
};
