// Bitmap fonts baked by tools/assets/make_font.py.
#pragma once
#include <string>

class Font {
public:
	bool load(const std::string &base); // base.png + base.txt
	void unload();
	// Draws UTF-8 text at screen pixels; size in pixels; align 0 left, 1 center, 2 right.
	void draw(const std::string &text, float x, float y, float size, unsigned argb, int align = 0) const;
	float measure(const std::string &text, float size) const;
	float line_height(float size) const { return size * (asc_ + desc_) / (float)px_; }

private:
	struct Glyph { int x, y, w, h, bx, by; float adv; bool ok = false; };
	Glyph g_[256];
	int px_ = 32, asc_ = 32, desc_ = 8, tw_ = 1, th_ = 1;
	int tex_ = 0;
};
