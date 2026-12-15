#include "display.h"
#include <iterator>
#include "gfx.h"
#include "settings.h"
#include "ui.h"
#include <algorithm>
#include <cmath>
#include <map>

static const float kRadToDeg = 57.29577951308232f;

DisplayObject::DisplayObject(Library *lib, Symbol *sym, int ratio) : lib_(lib), sym_(sym), ratio_(ratio) {
	if (sym_ && sym_->container) build_frame(0, true);
	if (sym_ && sym_->frames <= 1) playing_ = false;
	enter_frame(); // frame 1's script, as Flash runs it on construction
}

DisplayObject::~DisplayObject() {
	for (auto *c : children_) delete c;
}

DisplayObject *DisplayObject::create(Library *lib, int character, int ratio) {
	Symbol *s = lib->symbol(character);
	if (!s) return nullptr;
	return new DisplayObject(lib, s, ratio);
}

DisplayObject *DisplayObject::create_class(Library *lib, const std::string &cls) {
	Symbol *s = lib->by_class(cls);
	if (!s) return nullptr;
	return new DisplayObject(lib, s, 0);
}

float DisplayObject::rotation() const { return atan2f(m_.b, m_.a) * kRadToDeg; }
float DisplayObject::scale_x() const { return sqrtf(m_.a * m_.a + m_.b * m_.b); }
float DisplayObject::scale_y() const { return sqrtf(m_.c * m_.c + m_.d * m_.d); }

void DisplayObject::set_rotation(float deg) {
	float sx = scale_x(), sy = scale_y();
	float r = deg / kRadToDeg;
	float c = cosf(r), s = sinf(r);
	m_.a = c * sx;
	m_.b = s * sx;
	m_.c = -s * sy;
	m_.d = c * sy;
}

void DisplayObject::set_scale(float sx, float sy) {
	float r = rotation() / kRadToDeg;
	float c = cosf(r), s = sinf(r);
	m_.a = c * sx;
	m_.b = s * sx;
	m_.c = -s * sy;
	m_.d = c * sy;
}

// Rebuilds a container's children for a frame, keeping the ones at the same depth and character
// (as Flash keeps instances across frames).
void DisplayObject::build_frame(int frame, bool initial) {
	if (!sym_ || !sym_->container) return;
	const auto &dl = sym_->display[frame];
	std::vector<DisplayObject *> keep;
	std::vector<DisplayObject *> added_at_runtime;
	for (auto *c : children_) {
		if (c->depth < 0) {
			added_at_runtime.push_back(c);
			continue;
		}
		bool found = false;
		for (auto &p : dl)
			if (p.depth == c->depth && c->sym_ && p.character == c->sym_->id) found = true;
		if (found) keep.push_back(c);
		else delete c;
	}
	children_.clear();
	for (auto &p : dl) {
		DisplayObject *o = nullptr;
		for (auto *k : keep)
			if (k->depth == p.depth) o = k;
		if (!o) {
			Symbol *s = lib_->symbol(p.character);
			if (!s) continue;
			o = new DisplayObject(lib_, s, p.ratio);
			o->depth = p.depth;
			o->name = p.name;
			o->parent = this;
		}
		if (initial || !o->sym_ || true) {
			o->m_ = p.m;
			o->ratio_ = p.ratio;
			if (p.has_cx) {
				for (int i = 0; i < 3; i++) o->mul[i] = p.mul[i], o->add[i] = p.add[i];
				o->alpha = p.mul[3];
			}
		}
		children_.push_back(o);
	}
	for (auto *c : added_at_runtime) children_.push_back(c);
}

static std::map<const Symbol *, DisplayObject::FrameScript> &frame_scripts() {
	static std::map<const Symbol *, DisplayObject::FrameScript> m;
	return m;
}
void DisplayObject::set_frame_script(Symbol *sym, FrameScript fn) {
	if (sym) frame_scripts()[sym] = fn;
}
void DisplayObject::clear_frame_scripts() { frame_scripts().clear(); }

void DisplayObject::enter_frame() {
	static int depth = 0;
	if (!sym_ || depth > 8) return;
	auto &m = frame_scripts();
	if (m.empty()) return;
	auto it = m.find(sym_);
	if (it == m.end()) return;
	depth++;
	FrameScript fn = it->second;
	fn(this, frame_ + 1);
	depth--;
}

int DisplayObject::label_frame(const std::string &label) const {
	if (!sym_) return 0;
	for (size_t i = 0; i < sym_->labels.size(); i++)
		if (sym_->labels[i] == label) return (int)i + 1;
	return 0;
}

std::string DisplayObject::current_label() const {
	if (!sym_) return "";
	for (int i = std::min(frame_, (int)sym_->labels.size() - 1); i >= 0; i--)
		if (!sym_->labels[i].empty()) return sym_->labels[i];
	return "";
}

void DisplayObject::goto_and_stop(int frame) {
	int f = std::max(0, std::min(total_frames() - 1, frame - 1));
	playing_ = false;
	if (f != frame_) {
		frame_ = f;
		build_frame(frame_, false);
		enter_frame();
	}
}

void DisplayObject::goto_and_play(int frame) {
	int f = std::max(0, std::min(total_frames() - 1, frame - 1));
	playing_ = total_frames() > 1;
	if (f != frame_) {
		frame_ = f;
		build_frame(frame_, false);
		enter_frame();
	}
}

void DisplayObject::advance() {
	if (playing_ && total_frames() > 1) {
		frame_ = (frame_ + 1) % total_frames();
		build_frame(frame_, false);
		enter_frame();
	}
	bool any_dead = false;
	for (size_t i = 0; i < children_.size(); i++) {
		children_[i]->advance();
		any_dead |= children_[i]->dead_;
	}
	if (any_dead) {
		for (size_t i = 0; i < children_.size();) {
			if (children_[i]->dead_) {
				delete children_[i];
				children_.erase(children_.begin() + i);
			} else i++;
		}
	}
}

DisplayObject *DisplayObject::child(const std::string &n) const {
	for (auto *c : children_)
		if (c->name == n) return c;
	return nullptr;
}

void DisplayObject::add_child(DisplayObject *o) { add_child_at(o, (int)children_.size()); }

void DisplayObject::add_child_at(DisplayObject *o, int index) {
	if (o->parent) o->parent->detach_child(o);
	o->parent = this;
	o->depth = -1; // added by code: kept across frame changes
	index = std::max(0, std::min((int)children_.size(), index));
	children_.insert(children_.begin() + index, o);
}

DisplayObject *DisplayObject::detach_child(DisplayObject *o) {
	auto it = std::find(children_.begin(), children_.end(), o);
	if (it == children_.end()) return nullptr;
	children_.erase(it);
	o->parent = nullptr;
	return o;
}

void DisplayObject::remove_child(DisplayObject *o) {
	if (detach_child(o)) delete o;
}

int DisplayObject::child_index(DisplayObject *o) const {
	for (size_t i = 0; i < children_.size(); i++)
		if (children_[i] == o) return (int)i;
	return -1;
}

void DisplayObject::set_child_index(DisplayObject *o, int index) {
	auto it = std::find(children_.begin(), children_.end(), o);
	if (it == children_.end()) return;
	children_.erase(it);
	index = std::max(0, std::min((int)children_.size(), index));
	children_.insert(children_.begin() + index, o);
}

void DisplayObject::for_each(const std::function<void(DisplayObject *)> &f) {
	for (size_t i = 0; i < children_.size(); i++) f(children_[i]);
}

Matrix DisplayObject::concatenated() const {
	Matrix m = m_;
	for (const DisplayObject *p = parent; p; p = p->parent) m = p->m_ * m;
	return m;
}

void DisplayObject::local_to_global(float x, float y, float &gx, float &gy) const { concatenated().apply(x, y, gx, gy); }

void DisplayObject::global_to_local(float gx, float gy, float &x, float &y) const {
	concatenated().inverse().apply(gx, gy, x, y);
}

Rect DisplayObject::local_bounds() const {
	if (sym_) return sym_->bounds;
	Rect r;
	bool any = false;
	for (auto *c : children_) {
		Rect cb = c->local_bounds();
		if (cb.empty()) continue;
		float xs[4], ys[4];
		c->m_.apply(cb.x0, cb.y0, xs[0], ys[0]);
		c->m_.apply(cb.x1, cb.y0, xs[1], ys[1]);
		c->m_.apply(cb.x1, cb.y1, xs[2], ys[2]);
		c->m_.apply(cb.x0, cb.y1, xs[3], ys[3]);
		for (int i = 0; i < 4; i++) {
			if (!any) { r = {xs[i], ys[i], xs[i], ys[i]}; any = true; }
			r.x0 = std::min(r.x0, xs[i]); r.y0 = std::min(r.y0, ys[i]);
			r.x1 = std::max(r.x1, xs[i]); r.y1 = std::max(r.y1, ys[i]);
		}
	}
	return r;
}

Rect DisplayObject::global_bounds() const {
	Rect b = local_bounds();
	Matrix m = concatenated();
	float xs[4], ys[4];
	m.apply(b.x0, b.y0, xs[0], ys[0]);
	m.apply(b.x1, b.y0, xs[1], ys[1]);
	m.apply(b.x1, b.y1, xs[2], ys[2]);
	m.apply(b.x0, b.y1, xs[3], ys[3]);
	Rect r = {xs[0], ys[0], xs[0], ys[0]};
	for (int i = 1; i < 4; i++) {
		r.x0 = std::min(r.x0, xs[i]); r.y0 = std::min(r.y0, ys[i]);
		r.x1 = std::max(r.x1, xs[i]); r.y1 = std::max(r.y1, ys[i]);
	}
	return r;
}

bool DisplayObject::hit_test_object(const DisplayObject *o) const {
	if (!o) return false;
	return global_bounds().intersects(o->global_bounds());
}

bool DisplayObject::hit_local(float lx, float ly, bool shape) const {
	if (!sym_) return false;
	if (!sym_->container) {
		const Rect &b = sym_->bounds;
		if (lx < b.x0 || lx > b.x1 || ly < b.y0 || ly > b.y1) return false;
		if (!shape) return true;
		Image *im = frame_ < (int)sym_->images.size() ? sym_->images[frame_] : nullptr;
		if (!im) return true;
		if (im->mask.empty()) return true;
		int px = (int)((lx - im->ox) * im->zoom), py = (int)((ly - im->oy) * im->zoom);
		if (px < 0 || py < 0 || px >= im->pw || py >= im->ph) return false;
		return im->mask[(size_t)py * im->pw + px] > 40;
	}
	for (auto *c : children_) {
		float cx, cy;
		c->m_.inverse().apply(lx, ly, cx, cy);
		if (c->hit_local(cx, cy, shape)) return true;
	}
	return false;
}

bool DisplayObject::hit_test_point(float gx, float gy, bool shape) const {
	float lx, ly;
	global_to_local(gx, gy, lx, ly);
	if (!shape) {
		Rect b = global_bounds();
		return gx >= b.x0 && gx <= b.x1 && gy >= b.y0 && gy <= b.y1;
	}
	return hit_local(lx, ly, true);
}

// the screen box outside which nothing is drawn (DisplayObject::clip_bottom, a symbol's masks), while one is drawn
static Rect g_clip = {-1e30f, -1e30f, 1e30f, 1e30f};
static bool clipping() { return g_clip.x0 > -1e29f || g_clip.y0 > -1e29f || g_clip.x1 < 1e29f || g_clip.y1 < 1e29f; }
// the colour added (DisplayObject::add, composed through the parents) to what is being drawn
static float g_add[3] = {0, 0, 0};

// [l0, l1] of an image's local axis drawn at s = k * l + t, cut to the screen's [c0, c1]: false if nothing is left
static bool cut(float &l0, float &l1, float k, float t, float c0, float c1) {
	if (k == 0) return true;
	float a = (c0 - t) / k, b = (c1 - t) / k;
	if (a > b) std::swap(a, b);
	l0 = std::max(l0, a);
	l1 = std::min(l1, b);
	return l1 > l0;
}

void draw_image(Library *lib, const Image *im, const Matrix &m, float alpha, const float *mul) {
	if (!im || alpha <= 0.002f) return;
	float w = im->pw / im->zoom, h = im->ph / im->zoom;
	float lx0 = im->ox, ly0 = im->oy, lx1 = im->ox + w, ly1 = im->oy + h;
	// a clip cuts an image drawn unturned: fewer of its texels, over less of the screen
	if (clipping() && m.b == 0 && m.c == 0) {
		if (!cut(lx0, lx1, m.a, m.tx, g_clip.x0, g_clip.x1) || !cut(ly0, ly1, m.d, m.ty, g_clip.y0, g_clip.y1)) return;
	}
	float u0 = im->u0 + (im->u1 - im->u0) * (lx0 - im->ox) / w, u1 = im->u0 + (im->u1 - im->u0) * (lx1 - im->ox) / w;
	float v0 = im->v0 + (im->v1 - im->v0) * (ly0 - im->oy) / h, v1 = im->v0 + (im->v1 - im->v0) * (ly1 - im->oy) / h;
	float r = mul ? mul[0] : 1, g = mul ? mul[1] : 1, b = mul ? mul[2] : 1;
	gfx::Vertex v[4];
	m.apply(lx0, ly0, v[0].x, v[0].y);
	m.apply(lx1, ly0, v[1].x, v[1].y);
	m.apply(lx1, ly1, v[2].x, v[2].y);
	m.apply(lx0, ly1, v[3].x, v[3].y);
	v[0].u = u0; v[0].v = v0;
	v[1].u = u1; v[1].v = v0;
	v[2].u = u1; v[2].v = v1;
	v[3].u = u0; v[3].v = v1;
	for (auto &vx : v) {
		vx.r = r * alpha; vx.g = g * alpha; vx.b = b * alpha; vx.a = alpha;
		vx.ar = g_add[0] * alpha; vx.ag = g_add[1] * alpha; vx.ab = g_add[2] * alpha;
	}
	gfx::draw_quad(lib->page_texture(im->page), v);
}

void draw_rect(float x, float y, float w, float h, uint32_t argb) {
	float a = ((argb >> 24) & 255) / 255.0f;
	float r = ((argb >> 16) & 255) / 255.0f * a, g = ((argb >> 8) & 255) / 255.0f * a, b = (argb & 255) / 255.0f * a;
	gfx::Vertex v[4] = {{x, y, 0, 0, r, g, b, a}, {x + w, y, 0, 0, r, g, b, a}, {x + w, y + h, 0, 0, r, g, b, a}, {x, y + h, 0, 0, r, g, b, a}};
	gfx::draw_quad(0, v);
}

// A text field in the language chosen, laid out as Flash did: from the box's 2 px gutter, wrapped to its width. A
// field marked to fit (a comic's balloon) gets smaller until the translation stays inside its box.
static std::vector<std::string> wrap_lines(const Font &font, const std::string &s, float size, float width, bool wrap) {
	std::vector<std::string> lines;
	size_t start = 0;
	while (start <= s.size()) {
		size_t nl = s.find('\n', start);
		std::string para = s.substr(start, nl == std::string::npos ? std::string::npos : nl - start);
		start = nl == std::string::npos ? s.size() + 1 : nl + 1;
		if (!wrap || font.measure(para, size) <= width) {
			lines.push_back(para);
			continue;
		}
		std::string line;
		size_t i = 0;
		while (i < para.size()) {
			size_t sp = para.find(' ', i);
			std::string word = para.substr(i, sp == std::string::npos ? std::string::npos : sp - i);
			i = sp == std::string::npos ? para.size() : sp + 1;
			std::string tryline = line.empty() ? word : line + " " + word;
			if (!line.empty() && font.measure(tryline, size) > width) {
				lines.push_back(line);
				line = word;
			} else {
				line = tryline;
			}
		}
		lines.push_back(line);
	}
	return lines;
}

static void draw_text_field(const TextField &t, const Font &font, std::string s, const Matrix &mv, float a, const float *m3) {
	for (size_t p; (p = s.find("{jump}")) != std::string::npos;) s.replace(p, 6, jump_keys());
	float sc = sqrtf(mv.a * mv.a + mv.b * mv.b);
	float size = t.size * sc, width = (t.box.x1 - t.box.x0 - 4) * sc, height = (t.box.y1 - t.box.y0 - 4) * sc;
	std::vector<std::string> lines = wrap_lines(font, s, size, width, t.wrap);
	while (t.fit && size > 6 * sc) {
		float widest = 0;
		for (auto &l : lines) widest = std::max(widest, font.measure(l, size));
		float lh = font.line_height(size) + t.leading * sc;
		if (lines.size() * lh - t.leading * sc <= height && widest <= width) break;
		size *= 0.94f;
		lines = wrap_lines(font, s, size, width, t.wrap);
	}
	unsigned r = (unsigned)(((t.rgb >> 16) & 255) * m3[0]), g = (unsigned)(((t.rgb >> 8) & 255) * m3[1]),
			 b = (unsigned)((t.rgb & 255) * m3[2]);
	unsigned argb = (unsigned)(std::min(1.0f, a) * 255) << 24 | std::min(r, 255u) << 16 | std::min(g, 255u) << 8 | std::min(b, 255u);
	int align = t.align == 1 ? 2 : t.align == 2 ? 1 : 0; // Flash: 0 left, 1 right, 2 center
	float lh = font.line_height(size) + t.leading * sc;
	for (size_t i = 0; i < lines.size(); i++) {
		float lx = t.box.x0 + 2, ly = t.box.y0 + 2;
		if (align == 1) lx = (t.box.x0 + t.box.x1) / 2;
		if (align == 2) lx = t.box.x1 - 2;
		float x, y;
		mv.apply(lx, ly, x, y);
		font.draw(lines[i], x, y + i * lh, size, argb, align);
	}
}

void DisplayObject::render(const Matrix &view, float alpha_in, const float *mul_in) const {
	if (!visible) return;
	float a = alpha_in * alpha;
	if (a <= 0.002f) return;
	float m3[3];
	for (int i = 0; i < 3; i++) m3[i] = (mul_in ? mul_in[i] : 1) * mul[i];
	Matrix mv = view * m_;
	Rect clip_before = g_clip;
	float add_before[3] = {g_add[0], g_add[1], g_add[2]};
	for (int i = 0; i < 3; i++) g_add[i] = add[i] * (mul_in ? mul_in[i] : 1) + add_before[i];
	if (clip_bottom >= 0 && mv.b == 0 && mv.c == 0 && mv.d > 0) {
		float cx, cy;
		mv.apply(0, clip_bottom, cx, cy);
		g_clip.y1 = std::min(g_clip.y1, cy);
	}
	const TextField *tf = sym_ && lib_ ? lib_->text_field(sym_->id) : nullptr;
	if (tf && tf->has[settings().lang]) {
		draw_text_field(*tf, lib_->text_font() ? *lib_->text_font() : ui::font, tf->text[settings().lang], mv, a, m3);
	} else if (sym_ && !sym_->container) {
		Image *im = nullptr;
		// a morph shape placed at a ratio has an image per ratio; anything else, an image per frame (ratio_images
		// holds those too, keyed by frame, so a clip at ratio 0 must not look there: it would show frame 1 forever)
		if (ratio_ && sym_->ratio_images.count(ratio_)) {
			auto it = sym_->ratio_images.find(ratio_);
			if (it != sym_->ratio_images.end()) im = it->second;
		} else if (ratio_ && sym_->frames <= 1 && sym_->ratio_images.size() > 1) {
			// a morph baked at some of its ratios (build_assets.py --morph-max): the nearest
			auto hi = sym_->ratio_images.lower_bound(ratio_);
			if (hi == sym_->ratio_images.end()) --hi;
			else if (hi != sym_->ratio_images.begin()) {
				auto lo = std::prev(hi);
				if (ratio_ - lo->first < hi->first - ratio_) hi = lo;
			}
			im = hi->second;
		}
		if (!im && frame_ < (int)sym_->images.size()) im = sym_->images[frame_];
		draw_image(lib_, im, mv, a, m3);
	}
	if (sym_ && !sym_->masks.empty() && mv.b == 0 && mv.c == 0) {
		for (auto *c : children_) {
			Rect inside = g_clip;
			for (auto &mk : sym_->masks) {
				if (c->depth <= mk.depth || c->depth > mk.clip) continue;
				float x0, y0, x1, y1;
				mv.apply(mk.box.x0, mk.box.y0, x0, y0);
				mv.apply(mk.box.x1, mk.box.y1, x1, y1);
				g_clip.x0 = std::max(g_clip.x0, std::min(x0, x1)); g_clip.x1 = std::min(g_clip.x1, std::max(x0, x1));
				g_clip.y0 = std::max(g_clip.y0, std::min(y0, y1)); g_clip.y1 = std::min(g_clip.y1, std::max(y0, y1));
			}
			c->render(mv, a, m3);
			g_clip = inside;
		}
	} else {
		for (auto *c : children_) c->render(mv, a, m3);
	}
	g_clip = clip_before;
	for (int i = 0; i < 3; i++) g_add[i] = add_before[i];
}

void LineLayer::render(const Matrix &view, float alpha_in, const float *) const {
	if (!visible) return;
	Matrix mv = view * m_;
	for (auto &l : lines) {
		float x0, y0, x1, y1;
		mv.apply(l.x0, l.y0, x0, y0);
		mv.apply(l.x1, l.y1, x1, y1);
		float dx = x1 - x0, dy = y1 - y0, len = sqrtf(dx * dx + dy * dy);
		if (len < 0.001f) continue;
		float sc = sqrtf(mv.a * mv.a + mv.b * mv.b);
		float hw = std::max(0.5f, l.width * sc * 0.5f);
		float nx = -dy / len * hw, ny = dx / len * hw;
		float a = alpha_in * alpha;
		float r = ((l.rgb >> 16) & 255) / 255.0f * a, g = ((l.rgb >> 8) & 255) / 255.0f * a, b = (l.rgb & 255) / 255.0f * a;
		gfx::Vertex v[4] = {{x0 + nx, y0 + ny, 0, 0, r, g, b, a}, {x1 + nx, y1 + ny, 0, 0, r, g, b, a},
			{x1 - nx, y1 - ny, 0, 0, r, g, b, a}, {x0 - nx, y0 - ny, 0, 0, r, g, b, a}};
		gfx::draw_quad(0, v);
	}
}
