#include "font.h"
#include "gfx.h"
#include "library.h"
#include "platform.h"
#include <cstdio>
#include <sstream>

bool Font::load(const std::string &base) {
	std::vector<uint8_t> txt;
	if (!plat::read_file(base + ".txt", txt)) return false;
	std::istringstream is(std::string(txt.begin(), txt.end()));
	std::string line;
	while (std::getline(is, line)) {
		if (line[0] == 'F') sscanf(line.c_str(), "F %d %d %d %d %d", &px_, &asc_, &desc_, &tw_, &th_);
		if (line[0] == 'G') {
			int c; Glyph g;
			sscanf(line.c_str(), "G %d %d %d %d %d %d %d %f", &c, &g.x, &g.y, &g.w, &g.h, &g.bx, &g.by, &g.adv);
			g.ok = true;
			if (c >= 0 && c < 256) g_[c] = g;
		}
	}
	int w, h;
	std::vector<uint8_t> px;
	if (!load_png(base + ".png", w, h, px)) return false;
	tex_ = gfx::create_texture(w, h, px.data());
	return true;
}

void Font::unload() {
	if (tex_) gfx::destroy_texture(tex_);
	tex_ = 0;
}

static int next_char(const std::string &s, size_t &i) {
	unsigned char c = s[i++];
	if (c < 0x80) return c;
	if ((c & 0xE0) == 0xC0 && i < s.size()) return ((c & 0x1F) << 6) | (s[i++] & 0x3F);
	while (i < s.size() && (s[i] & 0xC0) == 0x80) i++;
	return '?';
}

float Font::measure(const std::string &t, float size) const {
	float k = size / px_, w = 0;
	for (size_t i = 0; i < t.size();) {
		int c = next_char(t, i);
		if (c < 256 && g_[c].ok) w += g_[c].adv * k;
	}
	return w;
}

void Font::draw(const std::string &t, float x, float y, float size, unsigned argb, int align) const {
	float k = size / px_;
	if (align == 1) x -= measure(t, size) / 2;
	if (align == 2) x -= measure(t, size);
	float a = ((argb >> 24) & 255) / 255.0f;
	float r = ((argb >> 16) & 255) / 255.0f * a, gg = ((argb >> 8) & 255) / 255.0f * a, b = (argb & 255) / 255.0f * a;
	for (size_t i = 0; i < t.size();) {
		int c = next_char(t, i);
		if (c >= 256 || !g_[c].ok) continue;
		const Glyph &g = g_[c];
		if (c != ' ') {
			float x0 = x + g.bx * k, y0 = y + g.by * k, x1 = x0 + g.w * k, y1 = y0 + g.h * k;
			float u0 = g.x / (float)tw_, v0 = g.y / (float)th_, u1 = (g.x + g.w) / (float)tw_, v1 = (g.y + g.h) / (float)th_;
			gfx::Vertex v[4] = {{x0, y0, u0, v0, r, gg, b, a}, {x1, y0, u1, v0, r, gg, b, a}, {x1, y1, u1, v1, r, gg, b, a}, {x0, y1, u0, v1, r, gg, b, a}};
			gfx::draw_quad(tex_, v);
		}
		x += g.adv * k;
	}
}
