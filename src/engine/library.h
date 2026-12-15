// A game's converted Flash library: atlas pages, images, symbols (see tools/assets/build_assets.py).
#pragma once
#include "font.h"
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

struct Matrix {
	float a = 1, b = 0, c = 0, d = 1, tx = 0, ty = 0;
	// Flash's convention: x' = a*x + c*y + tx, y' = b*x + d*y + ty
	void apply(float x, float y, float &ox, float &oy) const {
		ox = a * x + c * y + tx;
		oy = b * x + d * y + ty;
	}
	Matrix operator*(const Matrix &child) const; // this applied after child
	Matrix inverse() const;
};

struct Rect {
	float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
	bool empty() const { return x1 <= x0 || y1 <= y0; }
	bool intersects(const Rect &o) const { return x0 < o.x1 && o.x0 < x1 && y0 < o.y1 && o.y0 < y1; }
};

struct Image {
	int page = 0;
	int px = 0, py = 0, pw = 0, ph = 0; // pixels in the page
	float ox = 0, oy = 0;               // top left in symbol space
	float zoom = 1;                     // pixels per symbol unit
	float u0, v0, u1, v1;
	std::vector<uint8_t> mask;          // alpha, for small images (pixel hit tests)
};

struct Placement {
	int depth = 0;
	int character = 0;
	int ratio = 0;
	Matrix m;
	std::string name;
	bool has_cx = false;
	float mul[4] = {1, 1, 1, 1};
	float add[4] = {0, 0, 0, 0};
};

struct Symbol {
	int id = 0;
	bool container = false;
	int frames = 1;
	Rect bounds;
	std::string cls;
	std::vector<Image *> images;                  // baked: an image per frame (null if none)
	std::map<int, Image *> ratio_images;          // morph shapes by ratio
	std::vector<std::vector<Placement>> display;  // container: placements per frame
	std::vector<std::string> labels;
	// masks the engine draws as rectangles: the children at depths (depth, clip] are cut to the box (container space)
	struct Mask { int depth, clip; Rect box; };
	std::vector<Mask> masks;
};

// A text field of the SWF, which the engine draws itself in the language chosen instead of the baked image
// (dir/texts.txt, made by tools/assets/level_texts.py).
struct TextField {
	int align = 0;             // 0 left, 1 right, 2 center
	float size = 12;           // font height, stage pixels
	float leading = 2;
	Rect box;                  // symbol space, the 2 px gutter included
	unsigned rgb = 0x333333;
	bool wrap = true;
	bool fit = false;          // shrinks to stay inside the box (a comic's balloon)
	bool has[3] = {};          // a text for the language (else the original image shows)
	std::string text[3];       // "\n" breaks lines; "{jump}" is the jump buttons
};

class Library {
public:
	bool load(const std::string &dir); // "rb1": reads dir/scene.txt and dir/atlasN.png
	void unload();
	Symbol *symbol(int id);
	Symbol *by_class(const std::string &cls);
	int page_texture(int page) const { return page < (int)textures_.size() ? textures_[page] : 0; }
	const std::string &dir() const { return dir_; }
	// the font the game's text fields are drawn in (dir/textfont.png and .txt), if it has one; else ui::font
	const Font *text_font() const { return has_font_ ? &font_ : nullptr; }
	const TextField *text_field(int id) const {
		auto it = texts_.find(id);
		return it == texts_.end() ? nullptr : &it->second;
	}

private:
	std::string dir_;
	std::map<int, Symbol> symbols_;
	std::map<std::string, int> classes_;
	std::vector<std::unique_ptr<Image>> images_;
	std::vector<int> textures_;
	std::map<int, TextField> texts_;
	Font font_;
	bool has_font_ = false;
	void load_texts();
};

// Loads a PNG (premultiplying if asked) into RGBA8.
bool load_png(const std::string &path, int &w, int &h, std::vector<uint8_t> &rgba);
bool decode_png(const std::vector<uint8_t> &file, int &w, int &h, std::vector<uint8_t> &rgba); // thread-safe
