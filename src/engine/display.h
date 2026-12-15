// A small Flash-like display list: objects with a matrix, frames, children and hit tests,
// built from a Library's symbols. Coordinates are Flash stage pixels.
#pragma once
#include "library.h"
#include <functional>
#include <memory>
#include <string>
#include <vector>

class DisplayObject {
public:
	explicit DisplayObject(Library *lib = nullptr, Symbol *sym = nullptr, int ratio = 0);
	virtual ~DisplayObject();

	static DisplayObject *create(Library *lib, int character, int ratio = 0);
	static DisplayObject *create_class(Library *lib, const std::string &cls);

	// --- transform (Flash's properties)
	float x() const { return m_.tx; }
	float y() const { return m_.ty; }
	void set_x(float v) { m_.tx = v; }
	void set_y(float v) { m_.ty = v; }
	float rotation() const;            // degrees
	void set_rotation(float deg);
	float scale_x() const;
	float scale_y() const;
	void set_scale(float sx, float sy);
	const Matrix &matrix() const { return m_; }
	void set_matrix(const Matrix &m) { m_ = m; }
	float alpha = 1;
	bool visible = true;
	float mul[4] = {1, 1, 1, 1};
	// Flash colour transform's add term (0..1 a channel): drawn colour = texel * mul + add, through the parents'
	float add[3] = {0, 0, 0};
	// a mask Flash drew as a rectangle from this object's top down: only local y < clip_bottom is drawn (<0: no clip).
	// Kept simple: the object and its children must not be turned (Red Ball 2's rising water, levels 8 and 14)
	float clip_bottom = -1;
	std::string name;
	int depth = 0;
	DisplayObject *parent = nullptr;

	// --- timeline (frames are 1-based, as Flash's)
	int current_frame() const { return frame_ + 1; }
	int total_frames() const { return sym_ ? sym_->frames : 1; }
	void play() { playing_ = true; }
	void stop() { playing_ = false; }
	void goto_and_stop(int frame);
	void goto_and_play(int frame);
	bool is_playing() const { return playing_; }
	// frame labels: the frame a label names (1-based, 0 if none), and Flash's currentLabel (the label of this frame
	// or of the last labelled frame before it)
	int label_frame(const std::string &label) const;
	std::string current_label() const;
	void goto_and_stop(const std::string &label) { if (int f = label_frame(label)) goto_and_stop(f); }
	void goto_and_play(const std::string &label) { if (int f = label_frame(label)) goto_and_play(f); }
	virtual void advance(); // one frame of every timeline below it (called at 31 fps)
	// Frame scripts (addFrameScript): run when an instance of the symbol enters the frame (1-based), by its
	// timeline or by a goto. A script may remove its object with remove_later().
	using FrameScript = std::function<void(DisplayObject *, int frame)>;
	static void set_frame_script(Symbol *sym, FrameScript fn);
	static void clear_frame_scripts();
	void remove_later() { dead_ = true; }
	bool dead() const { return dead_; }

	// --- children
	DisplayObject *child(const std::string &name) const;
	DisplayObject *child_at(int i) const { return children_[i]; }
	int num_children() const { return (int)children_.size(); }
	void add_child(DisplayObject *o);              // on top, takes ownership
	void add_child_at(DisplayObject *o, int index);
	void remove_child(DisplayObject *o);           // deletes it
	DisplayObject *detach_child(DisplayObject *o); // gives ownership back
	int child_index(DisplayObject *o) const;
	void set_child_index(DisplayObject *o, int index);
	void for_each(const std::function<void(DisplayObject *)> &f);

	// --- geometry
	Matrix concatenated() const;            // to the root's space
	void local_to_global(float x, float y, float &gx, float &gy) const;
	void global_to_local(float gx, float gy, float &x, float &y) const;
	Rect local_bounds() const;              // own space
	Rect global_bounds() const;             // root space (what Flash's hitTestObject compares)
	float width() const { Rect r = local_bounds(); return (r.x1 - r.x0) * scale_x(); }
	bool hit_test_object(const DisplayObject *o) const;
	bool hit_test_point(float gx, float gy, bool shape) const;

	// --- drawing: view maps root space to screen pixels
	virtual void render(const Matrix &view, float alpha_in, const float *mul_in) const;

	Symbol *symbol() const { return sym_; }
	Library *library() const { return lib_; }

protected:
	void build_frame(int frame, bool initial);
	bool hit_local(float lx, float ly, bool shape) const;

	Library *lib_;
	Symbol *sym_;
	int ratio_;
	Matrix m_;
	int frame_ = 0;
	bool playing_ = true;
	bool dead_ = false;
	void enter_frame();
	std::vector<DisplayObject *> children_;
};

// A Flash Shape the code draws lines into (Level's joint lines).
class LineLayer : public DisplayObject {
public:
	struct Line { float x0, y0, x1, y1; uint32_t rgb; float width; };
	std::vector<Line> lines;
	void render(const Matrix &view, float alpha_in, const float *mul_in) const override;
};

// Draws a solid or textured rectangle in screen space (helpers for menus and HUD).
void draw_rect(float x, float y, float w, float h, uint32_t argb);
void draw_image(Library *lib, const Image *im, const Matrix &m, float alpha, const float *mul = nullptr);
