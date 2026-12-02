#include "ui.h"
#include "display.h"
#include "gfx.h"
#include <vector>

namespace ui {
Font font;
Font mono;

bool load_texture(const std::string &path, Tex &t) {
	std::vector<uint8_t> px;
	if (!load_png(path, t.w, t.h, px)) return false;
	for (size_t i = 0; i < px.size(); i += 4) {
		unsigned a = px[i + 3];
		for (int k = 0; k < 3; k++) px[i + k] = (uint8_t)(px[i + k] * a / 255);
	}
	t.id = gfx::create_texture(t.w, t.h, px.data());
	return t.id != 0;
}

void draw_tex(const Tex &t, float x, float y, float w, float h, float alpha, unsigned rgb) {
	float r = ((rgb >> 16) & 255) / 255.0f * alpha, g = ((rgb >> 8) & 255) / 255.0f * alpha, b = (rgb & 255) / 255.0f * alpha;
	gfx::Vertex v[4] = {{x, y, 0, 0, r, g, b, alpha}, {x + w, y, 1, 0, r, g, b, alpha}, {x + w, y + h, 1, 1, r, g, b, alpha}, {x, y + h, 0, 1, r, g, b, alpha}};
	gfx::draw_quad(t.id, v);
}

void panel(float x, float y, float w, float h, unsigned argb) {
	draw_rect(x + 6, y + 6, w, h, 0x50000000);
	draw_rect(x, y, w, h, argb);
	draw_rect(x, y, w, 3, 0xFF333333);
	draw_rect(x, y + h - 3, w, 3, 0xFF333333);
	draw_rect(x, y, 3, h, 0xFF333333);
	draw_rect(x + w - 3, y, 3, h, 0xFF333333);
}
} // namespace ui
