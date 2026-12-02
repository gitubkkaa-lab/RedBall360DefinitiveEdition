// Shared fonts and screen helpers.
#pragma once
#include "font.h"
#include "library.h"

namespace ui {
extern Font font;  // game style (Kronika, from Red Ball's SWF)
extern Font mono;  // the clock
// The Flash stage (550x400) as drawn on the 1280x720 screen: scaled to its height, centred.
constexpr float kStageScale = 720.0f / 400.0f;
constexpr float kStageX = (1280.0f - 550.0f * kStageScale) / 2;
inline Matrix stage_view() {
	Matrix m;
	m.a = m.d = kStageScale;
	m.tx = kStageX;
	return m;
}
struct Tex {
	int id = 0, w = 0, h = 0;
};
bool load_texture(const std::string &path, Tex &t); // png, premultiplied on load
void draw_tex(const Tex &t, float x, float y, float w, float h, float alpha = 1, unsigned rgb = 0xFFFFFF);
void panel(float x, float y, float w, float h, unsigned argb = 0xE0FFFFFF);
} // namespace ui
