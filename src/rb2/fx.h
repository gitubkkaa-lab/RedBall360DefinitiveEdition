// What Red Ball 2 took from libraries: caurina's Tweener (useFrames tweens of a clip's properties), the Pulse
// particle engine's MovieClipEmitter, and a Sprite's vector drawing (the ropes and nails Level draws each frame).
#pragma once
#include "../engine/display.h"
#include <string>
#include <vector>

namespace rb2 {

// ---- Tweener
namespace Tweener {
enum Prop { X, Y, SCALE_X, SCALE_Y, ALPHA, ROTATION, PROP_COUNT };
enum Ease { LINEAR, EASE_OUT_EXPO, EASE_OUT_QUART, EASE_OUT_ELASTIC, EASE_IN_CUBIC };
struct To {
	Prop prop;
	float value;
};
// A tween of a property replaces the one running on the same property of the same clip.
void add(DisplayObject *o, std::initializer_list<To> to, int frames, Ease ease);
void update();       // one frame
void remove_all();
void remove(DisplayObject *o); // a clip going away
void pause_all();
void resume_all();
float ease(Ease e, float t, float b, float c, float d);
} // namespace Tweener

// ---- a Sprite's graphics, as the level draws them (cleared each frame), under its children
class Graphics : public DisplayObject {
public:
	struct Poly {
		std::vector<float> pts; // x, y pairs, convex
		unsigned fill;          // argb, 0: none
		float line;             // line width, 0: none
		unsigned line_argb;
	};
	std::vector<Poly> polys;
	void clear() { polys.clear(); }
	void quad(float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, unsigned fill, float line, unsigned line_argb);
	void line(float x0, float y0, float x1, float y1, float width, unsigned argb);
	void circle(float x, float y, float r, unsigned fill, float line, unsigned line_argb);
	void render(const Matrix &view, float alpha_in, const float *mul_in) const override;
};

// ---- particles
struct EmitterConfig {
	float pps = 10;
	float width = 1, height = 1;
	float size = 1;
	unsigned color = 0xFFFFFF;
	bool movement = false, rotate_to_angle = false;
	float speed[2] = {0, 0};
	float angle[2] = {0, 0}; // degrees
	float start_scale[2] = {1, 1};
	bool has_scale = false;
	float accel = 0;
	bool has_accel = false;
	float fade = 0, lifespan = 0, gravity = 0;
	float x_osc[2] = {0, 0};
	bool has_osc = false;
	int limit = 0;
	std::string clip; // a class to emit ("Star"); empty: dots
	static EmitterConfig parse(const std::string &s);
};

class Particle : public DisplayObject {
public:
	float speed = 0, angle = 0; // px/s, radians
	float size = 1;
	unsigned color = 0xFFFFFF;
	int age_ms = 0;
	const EmitterConfig *cfg = nullptr;
	DisplayObject *clip_child = nullptr; // a clip particle's clip; null: a dot
	~Particle() override { delete clip_child; }
	void advance() override;
	void render(const Matrix &view, float alpha_in, const float *mul_in) const override;
};

// The emitter: an invisible child; particles go into its parent, at the emitter's place.
class Emitter : public DisplayObject {
public:
	Emitter(Library *lib, const EmitterConfig &cfg) : DisplayObject(lib, nullptr), cfg_(cfg) { running_ = true; }
	void start() {
		running_ = true;
		count_ = 0;
	}
	void stop() { running_ = false; }
	bool running() const { return running_; }
	void advance() override;
	void render(const Matrix &, float, const float *) const override {}
	// the emitter rect clips its particles (the holder's mask in the SWF)
	bool clip_to_rect = false;

private:
	EmitterConfig cfg_;
	bool running_ = true;
	float acc_ = 0;
	int count_ = 0;
};

// The emitter a clip holds (its "emiter" child in the SWF), null if none.
Emitter *emitter_of(DisplayObject *holder);
// Sets up the emitters of the SWF's particle clips found under root (their config was in the clips' constructors).
void attach_emitters(Library *lib, DisplayObject *root);

float frandom(); // Math.random()

} // namespace rb2
