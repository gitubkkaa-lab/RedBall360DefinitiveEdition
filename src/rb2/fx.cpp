#include "fx.h"
#include "../engine/gfx.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <map>
#include <random>

namespace rb2 {

static const float kPi = 3.14159265358979f;

float frandom() {
	static std::mt19937 rng(20090726);
	return (float)(rng() / 4294967296.0);
}

// ---------------------------------------------------------------------------------------------------- Tweener
namespace Tweener {

namespace {
struct Tw {
	DisplayObject *o;
	Prop prop;
	float b, c;
	int t, d;
	Ease ease;
};
std::vector<Tw> tweens;
bool paused = false;

float get(DisplayObject *o, Prop p) {
	switch (p) {
	case X: return o->x();
	case Y: return o->y();
	case SCALE_X: return o->scale_x();
	case SCALE_Y: return o->scale_y();
	case ALPHA: return o->alpha;
	case ROTATION: return o->rotation();
	default: return 0;
	}
}
void set(DisplayObject *o, Prop p, float v) {
	switch (p) {
	case X: o->set_x(v); break;
	case Y: o->set_y(v); break;
	case SCALE_X: o->set_scale(v, o->scale_y()); break;
	case SCALE_Y: o->set_scale(o->scale_x(), v); break;
	case ALPHA: o->alpha = v; break;
	case ROTATION: o->set_rotation(v); break;
	default: break;
	}
}
} // namespace

float ease(Ease e, float t, float b, float c, float d) {
	switch (e) {
	case LINEAR: return c * t / d + b;
	case EASE_OUT_EXPO: return t == d ? b + c : c * 1.001f * (-powf(2, -10 * t / d) + 1) + b;
	case EASE_OUT_QUART:
		t = t / d - 1;
		return -c * (t * t * t * t - 1) + b;
	case EASE_IN_CUBIC:
		t /= d;
		return c * t * t * t + b;
	case EASE_OUT_ELASTIC: {
		if (t == 0) return b;
		t /= d;
		if (t == 1) return b + c;
		float p = d * 0.3f, s = p / 4;
		return c * powf(2, -10 * t) * sinf((t * d - s) * (2 * kPi) / p) + c + b;
	}
	}
	return b + c;
}

void add(DisplayObject *o, std::initializer_list<To> to, int frames, Ease e) {
	if (!o) return;
	for (const To &x : to) {
		tweens.erase(std::remove_if(tweens.begin(), tweens.end(), [&](const Tw &w) { return w.o == o && w.prop == x.prop; }),
			tweens.end());
		float b = get(o, x.prop);
		tweens.push_back({o, x.prop, b, x.value - b, 0, std::max(1, frames), e});
	}
}

void update() {
	if (paused) return;
	for (size_t i = 0; i < tweens.size();) {
		Tw &w = tweens[i];
		w.t++;
		if (w.t >= w.d) {
			set(w.o, w.prop, w.b + w.c);
			tweens.erase(tweens.begin() + i);
			continue;
		}
		set(w.o, w.prop, ease(w.ease, (float)w.t, w.b, w.c, (float)w.d));
		i++;
	}
}

void remove_all() {
	tweens.clear();
	paused = false;
}
void remove(DisplayObject *o) {
	tweens.erase(std::remove_if(tweens.begin(), tweens.end(), [&](const Tw &w) { return w.o == o; }), tweens.end());
}
void pause_all() { paused = true; }
void resume_all() { paused = false; }

} // namespace Tweener

// ---------------------------------------------------------------------------------------------------- Graphics
static void solid(const Matrix &mv, const std::vector<float> &p, unsigned argb, float alpha) {
	float a = ((argb >> 24) & 255) / 255.0f * alpha;
	if (a <= 0.002f || p.size() < 6) return;
	float r = ((argb >> 16) & 255) / 255.0f * a, g = ((argb >> 8) & 255) / 255.0f * a, b = (argb & 255) / 255.0f * a;
	float x0, y0;
	mv.apply(p[0], p[1], x0, y0);
	// a fan of triangles (each a quad with its last corner doubled)
	for (size_t i = 2; i + 3 < p.size(); i += 2) {
		gfx::Vertex v[4];
		float x1, y1, x2, y2;
		mv.apply(p[i], p[i + 1], x1, y1);
		mv.apply(p[i + 2], p[i + 3], x2, y2);
		v[0] = {x0, y0, 0, 0, r, g, b, a};
		v[1] = {x1, y1, 0, 0, r, g, b, a};
		v[2] = {x2, y2, 0, 0, r, g, b, a};
		v[3] = v[2];
		gfx::draw_quad(0, v);
	}
}

static void stroke(const Matrix &mv, float x0, float y0, float x1, float y1, float width, unsigned argb, float alpha) {
	float a = ((argb >> 24) & 255) / 255.0f * alpha;
	if (a <= 0.002f) return;
	float r = ((argb >> 16) & 255) / 255.0f * a, g = ((argb >> 8) & 255) / 255.0f * a, b = (argb & 255) / 255.0f * a;
	float ax, ay, bx, by;
	mv.apply(x0, y0, ax, ay);
	mv.apply(x1, y1, bx, by);
	float dx = bx - ax, dy = by - ay, len = sqrtf(dx * dx + dy * dy);
	if (len < 0.001f) return;
	float sc = sqrtf(mv.a * mv.a + mv.b * mv.b);
	float hw = std::max(0.5f, width * sc * 0.5f);
	float nx = -dy / len * hw, ny = dx / len * hw;
	gfx::Vertex v[4] = {{ax + nx, ay + ny, 0, 0, r, g, b, a}, {bx + nx, by + ny, 0, 0, r, g, b, a},
		{bx - nx, by - ny, 0, 0, r, g, b, a}, {ax - nx, ay - ny, 0, 0, r, g, b, a}};
	gfx::draw_quad(0, v);
}

void Graphics::quad(float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, unsigned fill, float line,
	unsigned line_argb) {
	polys.push_back({{x0, y0, x1, y1, x2, y2, x3, y3}, fill, line, line_argb});
}

void Graphics::line(float x0, float y0, float x1, float y1, float width, unsigned argb) {
	polys.push_back({{x0, y0, x1, y1}, 0, width, argb});
}

void Graphics::circle(float x, float y, float r, unsigned fill, float line, unsigned line_argb) {
	Poly p{{}, fill, line, line_argb};
	int n = r > 3 ? 16 : 10;
	for (int i = 0; i < n; i++) {
		float a = 2 * kPi * i / n;
		p.pts.push_back(x + r * cosf(a));
		p.pts.push_back(y + r * sinf(a));
	}
	polys.push_back(p);
}

void Graphics::render(const Matrix &view, float alpha_in, const float *mul_in) const {
	if (!visible) return;
	Matrix mv = view * m_;
	float a = alpha_in * alpha;
	for (const Poly &p : polys) {
		if (p.pts.size() == 4) {
			stroke(mv, p.pts[0], p.pts[1], p.pts[2], p.pts[3], p.line, p.line_argb, a);
			continue;
		}
		if (p.fill) solid(mv, p.pts, p.fill, a);
		if (p.line > 0) {
			size_t n = p.pts.size() / 2;
			for (size_t i = 0; i < n; i++) {
				size_t j = (i + 1) % n;
				stroke(mv, p.pts[2 * i], p.pts[2 * i + 1], p.pts[2 * j], p.pts[2 * j + 1], p.line, p.line_argb, a);
			}
		}
	}
	for (int i = 0; i < num_children(); i++) child_at(i)->render(mv, a, mul_in);
}

// ---------------------------------------------------------------------------------------------------- particles
// "{pps:30,x:0, y:0, width:1, height:1,size:15, color:16777215, movement:true, speed:[55.7,88.2] , ...}"
EmitterConfig EmitterConfig::parse(const std::string &s) {
	EmitterConfig c;
	size_t i = 0;
	auto skip = [&]() { while (i < s.size() && strchr(" \t{},", s[i])) i++; };
	while (i < s.size()) {
		skip();
		size_t k0 = i;
		while (i < s.size() && (isalnum((unsigned char)s[i]) || s[i] == '_')) i++;
		std::string key = s.substr(k0, i - k0);
		if (key.empty()) { i++; continue; }
		while (i < s.size() && s[i] != ':') i++;
		i++;
		while (i < s.size() && s[i] == ' ') i++;
		float v[2] = {0, 0};
		bool arr = false, b = false, bval = false;
		if (i < s.size() && s[i] == '[') {
			arr = true;
			i++;
			v[0] = (float)strtod(s.c_str() + i, nullptr);
			while (i < s.size() && s[i] != ',') i++;
			i++;
			v[1] = (float)strtod(s.c_str() + i, nullptr);
			while (i < s.size() && s[i] != ']') i++;
			i++;
		} else if (!s.compare(i, 4, "true")) {
			b = bval = true;
			i += 4;
		} else if (!s.compare(i, 5, "false")) {
			b = true;
			i += 5;
		} else {
			v[0] = (float)strtod(s.c_str() + i, nullptr);
			while (i < s.size() && s[i] != ',' && s[i] != '}') i++;
		}
		(void)arr;
		if (key == "pps") c.pps = v[0];
		else if (key == "width") c.width = v[0];
		else if (key == "height") c.height = v[0];
		else if (key == "size") c.size = v[0];
		else if (key == "color") c.color = (unsigned)v[0];
		else if (key == "movement") c.movement = bval;
		else if (key == "rotateToAngle") c.rotate_to_angle = bval;
		else if (key == "speed") { c.speed[0] = v[0]; c.speed[1] = v[1]; }
		else if (key == "angle") { c.angle[0] = v[0]; c.angle[1] = v[1]; }
		else if (key == "startScale") { c.start_scale[0] = v[0]; c.start_scale[1] = v[1]; c.has_scale = true; }
		else if (key == "accel") { c.accel = v[0]; c.has_accel = true; }
		else if (key == "fade") c.fade = v[0];
		else if (key == "lifespan") c.lifespan = v[0];
		else if (key == "gravity") c.gravity = v[0];
		else if (key == "xOscillate") { c.x_osc[0] = v[0]; c.x_osc[1] = v[1]; c.has_osc = true; }
		else if (key == "limit") c.limit = (int)v[0];
		(void)b;
	}
	return c;
}

// The engine ticked every 30 ms; a frame here is 1/30 s.
static const float kTicks = (1000.0f / 30) / 30.0f;

void Particle::advance() {
	if (!cfg) return;
	age_ms += 1000 / 30;
	const EmitterConfig &c = *cfg;
	if (c.gravity != 0) {
		float vx = cosf(angle) * speed, vy = sinf(angle) * speed + c.gravity * kTicks;
		angle = atan2f(vy, vx);
		if (angle < 0) angle += 2 * kPi;
		speed = sqrtf(vx * vx + vy * vy);
	}
	if (c.has_accel) {
		speed += c.accel * kTicks;
		if (c.accel < 0 && speed < 0) speed = 0;
	}
	if (c.movement) {
		float d = speed / 30.0f;
		set_x(x() + cosf(angle) * d);
		set_y(y() + sinf(angle) * d);
	}
	if (c.has_osc) set_x(x() + cosf(age_ms / c.x_osc[1]) * c.x_osc[0] * kTicks);
	if (c.rotate_to_angle) set_rotation(angle * 180 / kPi);
	if (c.fade > 0) alpha = age_ms > c.fade ? alpha : 1 - age_ms / c.fade;
	if (c.lifespan > 0 && age_ms > c.lifespan) remove_later();
	if (clip_child) clip_child->advance();
}

void Particle::render(const Matrix &view, float alpha_in, const float *mul_in) const {
	if (!visible || age_ms == 0) return; // new particles show from the engine's next tick
	Matrix mv = view * m_;
	float a = alpha_in * alpha;
	if (clip_child) {
		clip_child->render(mv, a, mul_in);
		return;
	}
	float x0, y0;
	mv.apply(0, 0, x0, y0);
	float sc = sqrtf(mv.a * mv.a + mv.b * mv.b);
	float r = size * sc;
	if (r < 0.35f) return;
	float aa = a;
	float cr = ((color >> 16) & 255) / 255.0f * aa, cg = ((color >> 8) & 255) / 255.0f * aa, cb = (color & 255) / 255.0f * aa;
	int n = r > 6 ? 14 : (r > 2.5f ? 10 : 6);
	for (int i = 0; i < n; i++) {
		float a0 = 2 * kPi * i / n, a1 = 2 * kPi * (i + 1) / n;
		gfx::Vertex v[4] = {{x0, y0, 0, 0, cr, cg, cb, aa}, {x0 + r * cosf(a0), y0 + r * sinf(a0), 0, 0, cr, cg, cb, aa},
			{x0 + r * cosf(a1), y0 + r * sinf(a1), 0, 0, cr, cg, cb, aa}, {x0 + r * cosf(a1), y0 + r * sinf(a1), 0, 0, cr, cg, cb, aa}};
		gfx::draw_quad(0, v);
	}
}

void Emitter::advance() {
	if (!parent) return;
	if (clip_to_rect) {
		// the holder's mask: particles show only inside the emitter's rectangle
		for (int i = 0; i < parent->num_children(); i++) {
			auto *p = dynamic_cast<Particle *>(parent->child_at(i));
			if (!p) continue;
			p->visible = p->x() >= x() && p->x() <= x() + cfg_.width && p->y() >= y() && p->y() <= y() + cfg_.height;
		}
	}
	if (!running_) return;
	acc_ += cfg_.pps / 30.0f;
	while (acc_ >= 1) {
		acc_ -= 1;
		if (cfg_.limit > 0 && ++count_ > cfg_.limit) {
			running_ = false;
			return;
		}
		Particle *p = new Particle();
		p->cfg = &cfg_;
		if (!cfg_.clip.empty()) {
			p->clip_child = DisplayObject::create_class(lib_, cfg_.clip);
			if (p->clip_child) p->clip_child->parent = p;
		}
		p->size = cfg_.size;
		p->color = cfg_.color;
		p->set_x(x() + frandom() * cfg_.width);
		p->set_y(y() + frandom() * cfg_.height);
		p->speed = roundf(cfg_.speed[0] + frandom() * (cfg_.speed[1] - cfg_.speed[0]));
		p->angle = (cfg_.angle[0] + frandom() * (cfg_.angle[1] - cfg_.angle[0])) * kPi / 180;
		if (cfg_.has_scale) {
			float s = cfg_.start_scale[0] + frandom() * (cfg_.start_scale[1] - cfg_.start_scale[0]);
			p->set_scale(s, s);
		}
		parent->add_child(p); // newParticlesOnTop
	}
}

Emitter *emitter_of(DisplayObject *holder) {
	if (!holder) return nullptr;
	for (int i = 0; i < holder->num_children(); i++)
		if (auto *e = dynamic_cast<Emitter *>(holder->child_at(i))) return e;
	return nullptr;
}

// The configs the SWF's clips set in their constructors (movie_fla/*.as, WaterSpray.as, ToxicSpray.as).
static const struct {
	const char *cls;
	const char *config;
	const char *clip;
	bool masked;
} kEmitters[] = {
	{"movie_fla.Bubbles_104", "{pps:30,x:0, y:0, width:1, height:1,size:15, color:16777215, movement:true, speed:[55.7,88.2] , angle:[274.2,267.95] , startScale:[0,0.1] , accel:0.95, fade:1190, xOscillate:[0.25,100], lifespan:840}", "", false},
	{"movie_fla.Flare_199", "{pps:80,x:0, y:0, width:1, height:1,size:15, color:16737792, movement:true, speed:[33.35,37.15] , angle:[246.1,295.6] , startScale:[0,0.15] , fade:420, lifespan:570}", "", false},
	{"movie_fla.UpBounce1_87", "{pps:25,x:0, y:0, width:50, height:116, movement:true, speed:[24.9,51.9] , angle:[271.15,268.8] , startScale:[0,0.4] , accel:0.2, rotateToAngle:true, lifespan:900}", "Star", true},
	{"movie_fla.UpBounce_131", "{pps:17,x:0, y:0, width:25, height:91, movement:true, speed:[24.9,51.9] , angle:[271.15,268.8] , startScale:[0,0.4] , accel:0.2, rotateToAngle:true, lifespan:1200}", "Star", true},
	{"movie_fla.UpBounce_157", "{pps:30,x:0, y:0, width:98, height:149, movement:true, speed:[24.9,51.9] , angle:[271.15,268.8] , startScale:[0,0.4] , accel:0.2, rotateToAngle:true, lifespan:3000}", "Star", true},
	{"movie_fla.UpBounce_222", "{pps:30,x:0, y:0, width:79, height:111, movement:true, speed:[24.9,51.9] , angle:[271.15,268.8] , startScale:[0,0.4] , accel:0.2, rotateToAngle:true,lifespan:2000}", "Star", true},
	{"movie_fla.UpBounce_246", "{pps:25,x:0, y:0, width:77, height:81, movement:true, speed:[24.9,51.9] , angle:[271.15,268.8] , startScale:[0,0.4] , accel:0.2, rotateToAngle:true, lifespan:1500}", "Star", true},
	{"movie_fla.UpBounce_59", "{pps:30,x:0, y:0, width:82, height:165, movement:true, speed:[24.9,51.9] , angle:[271.15,268.8] , startScale:[0,0.4] , accel:0.2, rotateToAngle:true, lifespan:3000}", "Star", true},
	{"movie_fla.UpBounce_77", "{pps:30, x:0, y:0, width:89, height:200, movement:true, speed:[24.9,51.9] , angle:[271.15,268.8] , startScale:[0,0.4] , accel:0.2, rotateToAngle:true, lifespan:1500}", "Star", true},
	{"movie_fla.UpBounce_97", "{pps:150,x:0, y:0, width:500, height:1000, movement:true, speed:[24.9,51.9] , angle:[271.15,268.8] , startScale:[0,0.4] , accel:0.2, rotateToAngle:true,lifespan:10000}", "Star", true},
	{"movie_fla.WaterFromPipe_125", "{pps:60,x:418, y:251, width:1, height:1,size:15, color:2588900, movement:true, speed:[143.05,161.2] , angle:[0,12.7] , startScale:[0,0.15] , gravity:9, fade:1230, lifespan:1070}", "", false},
	{"movie_fla.WaterFromPipe_249", "{pps:60,x:418, y:251, width:1, height:1,size:15, color:2588900, movement:true, speed:[143.05,161.2] , angle:[0,12.7] , startScale:[0,0.15] , gravity:9, fade:1230, lifespan:1070}", "", false},
	{"WaterSpray", "{pps:75,x:0, y:0, width:15, height:1,size:1, circle:true, color:3381708, movement:true, speed:[97.9,234.2] , angle:[339.5,205] , startScale:[0.7,1.5] , limit:20, gravity:18, lifespan:400}", "", false},
	{"ToxicSpray", "{pps:75,x:0, y:0, width:15, height:1,size:1, circle:true, color:65280, movement:true, speed:[97.9,234.2] , angle:[339.5,205] , startScale:[0.7,1.5] , limit:20, gravity:18, lifespan:400}", "", false},
};

void attach_emitters(Library *lib, DisplayObject *root) {
	if (!root) return;
	Symbol *s = root->symbol();
	if (s && !s->cls.empty()) {
		for (auto &e : kEmitters) {
			if (s->cls != e.cls) continue;
			// the MovieClipEmitter child (invisible) gives the place; the emitter takes it over
			for (int i = 0; i < root->num_children(); i++) {
				DisplayObject *c = root->child_at(i);
				if (!c->symbol() || c->symbol()->cls != "com.roguedevelopment.pulse.emitter.MovieClipEmitter") continue;
				c->visible = false;
				if (emitter_of(root)) break;
				EmitterConfig cfg = EmitterConfig::parse(e.config);
				cfg.clip = e.clip;
				Emitter *em = new Emitter(lib, cfg);
				em->set_x(c->x());
				em->set_y(c->y());
				em->clip_to_rect = e.masked;
				root->add_child(em);
				break;
			}
		}
	}
	for (int i = 0; i < root->num_children(); i++) attach_emitters(lib, root->child_at(i));
}

} // namespace rb2
