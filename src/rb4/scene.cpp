#include "scene.h"
#include "../engine/audio.h"
#include "../engine/gfx.h"
#include "../engine/platform.h"
#include <algorithm>
#include <cmath>
#include <cstring>

using namespace b24;

namespace rb4 {
static std::map<std::string, int> g_sound_ids; // the game's sounds by name
void release_sounds();

static const float kDeg = 3.14159265358979f / 180;

// ------------------------------------------------------------------ math
float Vec2::len() const { return sqrtf(x * x + y * y); }
Vec2 Vec2::norm() const {
	float l = len();
	return l > 1e-6f ? Vec2(x / l, y / l) : Vec2();
}
float Vec2::angle(const Vec2 &a, const Vec2 &b) {
	float d = sqrtf((a.x * a.x + a.y * a.y) * (b.x * b.x + b.y * b.y));
	if (d < 1e-15f) return 0;
	float c = std::max(-1.0f, std::min(1.0f, dot(a, b) / d));
	return acosf(c) / kDeg;
}
float Vec2::signed_angle(const Vec2 &a, const Vec2 &b) {
	float u = angle(a, b);
	return a.x * b.y - a.y * b.x < 0 ? -u : u;
}

Affine Affine::operator*(const Affine &o) const {
	Affine r;
	r.a = a * o.a + c * o.b;
	r.b = b * o.a + d * o.b;
	r.c = a * o.c + c * o.d;
	r.d = b * o.c + d * o.d;
	r.tx = a * o.tx + c * o.ty + tx;
	r.ty = b * o.tx + d * o.ty + ty;
	return r;
}
Affine Affine::inverse() const {
	float det = a * d - b * c;
	if (fabsf(det) < 1e-12f) det = 1e-12f;
	Affine r;
	r.a = d / det;
	r.b = -b / det;
	r.c = -c / det;
	r.d = a / det;
	r.tx = -(r.a * tx + r.c * ty);
	r.ty = -(r.b * tx + r.d * ty);
	return r;
}
Affine Affine::trs(float x, float y, float deg, float sx, float sy) {
	float cs = cosf(deg * kDeg), sn = sinf(deg * kDeg);
	Affine r;
	r.a = cs * sx;
	r.b = sn * sx;
	r.c = -sn * sy;
	r.d = cs * sy;
	r.tx = x;
	r.ty = y;
	return r;
}

// ------------------------------------------------------------------ components
bool Component::active_and_enabled() const { return enabled && go && !go->destroyed && go->activeInHierarchy(); }

Vec2 Rigidbody2D::velocity() const { return body ? Vec2(body->GetLinearVelocity()) : Vec2(); }
void Rigidbody2D::set_velocity(const Vec2 &v) {
	if (body) body->SetLinearVelocity(v);
}
float Rigidbody2D::angular_velocity() const { return body ? body->GetAngularVelocity() / kDeg : 0; }
void Rigidbody2D::set_angular_velocity(float deg) {
	if (body) body->SetAngularVelocity(deg * kDeg);
}
Vec2 Rigidbody2D::position() const { return body ? Vec2(body->GetPosition()) : go->position(); }
float Rigidbody2D::rotation() const { return body ? body->GetAngle() / kDeg : go->rotation(); }
void Rigidbody2D::move_position(const Vec2 &p) {
	if (!body) return;
	if (bodyType == 1) {
		// a kinematic body is moved by velocity to arrive there at the step's end (Unity's MovePosition)
		Vec2 d = p - Vec2(body->GetPosition());
		body->SetLinearVelocity(d * (1 / scene()->dt));
		return;
	}
	body->SetTransform(p, body->GetAngle());
}
void Rigidbody2D::move_rotation(float deg) {
	if (!body) return;
	if (bodyType == 1) {
		float d = deg * kDeg - body->GetAngle();
		body->SetAngularVelocity(d / scene()->dt);
		return;
	}
	body->SetTransform(body->GetPosition(), deg * kDeg);
}
void Rigidbody2D::add_force(const Vec2 &f) {
	if (body && bodyType == 0) body->ApplyForceToCenter(f, true);
}
void Rigidbody2D::add_force_at(const Vec2 &f, const Vec2 &p) {
	if (body && bodyType == 0) body->ApplyForce(f, p, true);
}
void Rigidbody2D::add_impulse(const Vec2 &i) {
	if (body && bodyType == 0) body->ApplyLinearImpulseToCenter(i, true);
}
void Rigidbody2D::add_torque(float t) {
	if (body && bodyType == 0) body->ApplyTorque(t, true);
}
float Rigidbody2D::get_mass() const { return body ? body->GetMass() : mass; }
void Rigidbody2D::set_body_type(int t) {
	bodyType = t;
	if (body) body->SetType(t == 0 ? b2_dynamicBody : t == 1 ? b2_kinematicBody : b2_staticBody);
}
void Rigidbody2D::set_simulated(bool s) {
	simulated = s;
	if (body) body->SetEnabled(s);
}
bool Rigidbody2D::sleeping() const { return body && !body->IsAwake(); }
void Rigidbody2D::wake() {
	if (body) body->SetAwake(true);
}
void Rigidbody2D::set_gravity_scale(float g) {
	gravityScale = g;
	if (body) body->SetGravityScale(g);
}

Vec2 Collider2D::world_center() const {
	Vec2 lo, hi;
	bounds(lo, hi);
	return (lo + hi) * 0.5f;
}
void Collider2D::bounds(Vec2 &lo, Vec2 &hi) const {
	lo = Vec2(1e9f, 1e9f);
	hi = Vec2(-1e9f, -1e9f);
	for (auto *f : fixtures) {
		for (int i = 0; i < f->GetShape()->GetChildCount(); i++) {
			const b2AABB &bb = f->GetAABB(i);
			lo.x = std::min(lo.x, bb.lowerBound.x);
			lo.y = std::min(lo.y, bb.lowerBound.y);
			hi.x = std::max(hi.x, bb.upperBound.x);
			hi.y = std::max(hi.y, bb.upperBound.y);
		}
	}
	if (fixtures.empty()) lo = hi = go->position();
}
float Collider2D::bounds_min_y() const {
	Vec2 lo, hi;
	bounds(lo, hi);
	return lo.y;
}
float Collider2D::bounds_max_y() const {
	Vec2 lo, hi;
	bounds(lo, hi);
	return hi.y;
}
bool Collider2D::overlap_point(const Vec2 &p) const {
	for (auto *f : fixtures)
		if (f->TestPoint(p)) return true;
	return false;
}

void AudioSource::play() {
	stop();
	if (sound.empty()) return;
	int id = audio::load("rb4/sounds/" + sound + ".wav");
	if (id) channel = audio::play(id, volume, loop ? 0 : 1);
}
void AudioSource::stop() {
	if (channel) audio::stop(channel);
	channel = 0;
}
bool AudioSource::playing() const { return channel && audio::playing(channel); }

void Behaviour::set_enabled(bool e) {
	if (e == enabled) return;
	enabled = e;
	if (!go->activeInHierarchy()) return;
	if (e) {
		if (!awoken) {
			awoken = true;
			Awake();
		}
		OnEnable();
		if (!started) scene()->to_start_.push_back(this);
	} else
		OnDisable();
}
GameObject *Behaviour::field_go(const char *k) const {
	const Json &r = field(k);
	return go->scene->ref_go(r, go->base);
}
Component *Behaviour::field_comp(const char *k) const {
	const Json &r = field(k);
	return go->scene->ref_comp(r, go->base);
}

// ------------------------------------------------------------------ PlayMaker
const Json *Fsm::stateJ() const {
	const Json &st = (*j)["states"];
	for (size_t i = 0; i < st.size(); i++)
		if (st[i]["n"].s() == state) return &st[i];
	return nullptr;
}
void Fsm::Start() {
	if (state.empty()) SetState((*j)["start"].s());
}
void Fsm::SetState(const std::string &s) {
	state = s;
	waitTimer = -1;
	enter();
}
void Fsm::enter() {
	const Json *sj = stateJ();
	if (!sj) return;
	std::string st = state;
	const Json &acts = (*sj)["acts"];
	bool every = false;
	for (size_t i = 0; i < acts.size(); i++) {
		const Json &a = acts[i];
		if (!a["on"].b(true)) continue;
		const std::string &an = a["a"].s();
		if (an == "CallMethod") {
			if (auto *b = dynamic_cast<Behaviour *>(go->scene->ref_comp(a["behaviour"], go->base))) {
				b->Call(a["methodName"].s());
				if (state != st) return; // the method moved the machine on
			}
			if (a["everyFrame"].b()) every = true;
		} else if (an == "Wait") {
			const Json &t = a["time"];
			waitTimer = t.is_num() ? t.f() : 0;
			waitEvent = a["finishEvent"].s();
			every = true;
		}
	}
	if (!every && state == st) SendEvent("FINISHED");
}
void Fsm::run_every(int updateType) {
	const Json *sj = stateJ();
	if (!sj) return;
	std::string st = state;
	const Json &acts = (*sj)["acts"];
	for (size_t i = 0; i < acts.size(); i++) {
		const Json &a = acts[i];
		if (!a["on"].b(true) || a["a"].s() != "CallMethod" || !a["everyFrame"].b()) continue;
		if (a["updateType"].i() != updateType) continue;
		if (auto *b = dynamic_cast<Behaviour *>(go->scene->ref_comp(a["behaviour"], go->base))) {
			if (!b->active_and_enabled()) continue;
			b->Call(a["methodName"].s());
			if (state != st) return;
		}
	}
}
void Fsm::Update() {
	run_every(0);
	if (waitTimer >= 0) {
		waitTimer -= go->scene->dt * go->scene->timeScale;
		if (waitTimer < 0) {
			std::string e = waitEvent.empty() ? "FINISHED" : waitEvent;
			SendEvent(e);
		}
	}
}
void Fsm::FixedUpdate() { run_every(2); }
void Fsm::SendEvent(const std::string &ev) {
	const Json *sj = stateJ();
	if (sj) {
		const Json &tr = (*sj)["tr"];
		for (size_t i = 0; i < tr.size(); i++)
			if (tr[i][(size_t)0].s() == ev) {
				SetState(tr[i][1].s());
				return;
			}
	}
	const Json &gl = (*j)["global"];
	for (size_t i = 0; i < gl.size(); i++)
		if (gl[i][(size_t)0].s() == ev) {
			SetState(gl[i][1].s());
			return;
		}
}
bool Fsm::Call(const std::string &method) {
	(void)method;
	return false;
}

// ------------------------------------------------------------------ GameObject
bool GameObject::activeInHierarchy() const {
	for (const GameObject *g = this; g; g = g->parent)
		if (!g->activeSelf || g->destroyed) return false;
	return true;
}
Affine GameObject::world() const { return parent ? parent->world() * local() : local(); }
Vec2 GameObject::position() const {
	Affine w = world();
	return Vec2(w.tx, w.ty);
}
float GameObject::rotation() const {
	float r = lrot;
	for (GameObject *p = parent; p; p = p->parent) r += p->lrot;
	return r;
}
float GameObject::z() const {
	float z = lz;
	for (GameObject *p = parent; p; p = p->parent) z += p->lz;
	return z;
}
Vec2 GameObject::lossy_scale() const {
	Vec2 s = lscale;
	for (GameObject *p = parent; p; p = p->parent) s = Vec2(s.x * p->lscale.x, s.y * p->lscale.y);
	return s;
}
void GameObject::set_position(const Vec2 &p) {
	if (parent) {
		Affine inv = parent->world().inverse();
		lpos = inv.apply(p);
	} else
		lpos = p;
	transform_changed();
}
void GameObject::set_rotation(float deg) {
	lrot = deg - (parent ? parent->rotation() : 0);
	transform_changed();
}
void GameObject::set_local_position(const Vec2 &p) {
	lpos = p;
	transform_changed();
}
void GameObject::set_local_rotation(float deg) {
	lrot = deg;
	transform_changed();
}
void GameObject::set_local_scale(const Vec2 &s) {
	lscale = s;
	transform_changed();
}
void GameObject::set_parent(GameObject *p, bool keepWorld) {
	Affine w = world();
	float r = rotation();
	if (parent) parent->children.erase(std::remove(parent->children.begin(), parent->children.end(), this), parent->children.end());
	parent = p;
	if (p) p->children.push_back(this);
	if (keepWorld) {
		Affine inv = p ? p->world().inverse() : Affine();
		lpos = inv.apply(Vec2(w.tx, w.ty));
		lrot = r - (p ? p->rotation() : 0);
	}
}
GameObject *GameObject::child(const std::string &n) const {
	for (auto *c : children)
		if (c->name == n && !c->destroyed) return c;
	return nullptr;
}
GameObject *GameObject::find(const std::string &path) const {
	const GameObject *g = this;
	size_t s = 0;
	while (g && s <= path.size()) {
		size_t e = path.find('/', s);
		std::string part = path.substr(s, e == std::string::npos ? std::string::npos : e - s);
		g = g->child(part);
		if (e == std::string::npos) break;
		s = e + 1;
	}
	return const_cast<GameObject *>(g);
}
Behaviour *GameObject::behaviour(const std::string &cls) const {
	for (auto &c : comps)
		if (auto *b = dynamic_cast<Behaviour *>(c.get()))
			if (b->cls == cls) return b;
	return nullptr;
}
void GameObject::SendMessage(const std::string &method) {
	for (auto &c : comps)
		if (auto *b = dynamic_cast<Behaviour *>(c.get()))
			if (b->active_and_enabled()) b->Call(method);
}
void GameObject::transform_changed() {
	// bodies under it go where their transforms now are
	std::function<void(GameObject *)> rec = [&](GameObject *g) {
		Vec2 p = g->position();
		float r = g->rotation() * kDeg;
		if (g->rb && g->rb->body) g->rb->body->SetTransform(p, r);
		for (auto &c : g->comps)
			if (auto *col = dynamic_cast<Collider2D *>(c.get()))
				if (col->staticBody) col->staticBody->SetTransform(p, r);
		for (auto *ch : g->children) rec(ch);
	};
	rec(this);
}

// ------------------------------------------------------------------ Scene
static Json g_common;
static Library g_common_lib;
static bool g_common_loaded = false;
Json &Scene::common() { return g_common; }
Library &Scene::common_lib() { return g_common_lib; }
bool Scene::load_common() {
	if (g_common_loaded) return true;
	std::vector<uint8_t> txt;
	if (!plat::read_file("rb4/common/level.json", txt)) return false;
	if (!Json::parse(std::string(txt.begin(), txt.end()), g_common)) return false;
	if (!g_common_lib.load("rb4/common")) return false;
	g_common_loaded = true;
	return true;
}
void Scene::release_common() {
	g_common = Json();
	g_common_lib.unload();
	g_common_loaded = false;
	release_sounds();
}

void release_sounds() {
	for (auto &kv : g_sound_ids)
		if (kv.second) audio::unload(kv.second);
	g_sound_ids.clear();
}

Scene::Scene() {
	for (auto &l : physics.layers) l = 0xffffffff;
}

Scene::~Scene() {
	for (auto &g : objs)
		for (auto &c : g->comps)
			if (auto *a = dynamic_cast<AudioSource *>(c.get())) a->stop();
	objs.clear();
	delete world;
	lib.unload();
}

bool Scene::load(const std::string &d) {
	dir = d;
	if (!load_common()) {
		plat::log("rb4: no rb4/common");
		return false;
	}
	std::vector<uint8_t> txt;
	if (!plat::read_file(d + "/level.json", txt)) return false;
	if (!Json::parse(std::string(txt.begin(), txt.end()), data)) {
		plat::log("rb4: bad %s/level.json", d.c_str());
		return false;
	}
	txt.clear();
	if (!lib.load(d)) return false;
	const Json &ph = common()["physics"];
	physics.gravity = Vec2(ph["gravity"][(size_t)0].f(), ph["gravity"][1].f(-15));
	physics.velIt = ph["vel"].i(8);
	physics.posIt = ph["pos"].i(3);
	for (int i = 0; i < 32; i++) physics.layers[i] = (unsigned)ph["layers"][i].num;
	world = new b2World(physics.gravity);
	world->SetContactListener(this);
	world->SetContactFilter(this);
	std::vector<GameObject *> made;
	int base = 0;
	build(data["gos"], &lib, made, base, nullptr, data);
	for (auto *g : made)
		if (g->activeInHierarchy()) create_physics(g);
	// Master Audio's sound groups: each a GameObject whose children's AudioSources hold its sounds
	for (auto &g : objs) {
		if (!g->behaviour("DynamicSoundGroup")) continue;
		std::vector<AudioSource *> as;
		g->get_all_in_children(as, true);
		for (auto *a : as)
			if (!a->sound.empty()) soundGroups[g->name].push_back(a->sound);
	}
	return true;
}

void Scene::build(const Json &gos, Library *l, std::vector<GameObject *> &made, int &base, GameObject *parent, const Json &root) {
	base = (int)objs.size();
	size_t n = gos.size();
	for (size_t i = 0; i < n; i++) {
		auto g = std::make_unique<GameObject>();
		const Json &gj = gos[i];
		g->idx = (int)objs.size();
		g->base = base;
		g->root = &root;
		g->scene = this;
		g->name = gj["n"].s();
		g->tag = gj["tag"].s();
		g->layer = gj["l"].i();
		g->activeSelf = gj["a"].b(true);
		g->lpos = Vec2(gj["pos"][(size_t)0].f(), gj["pos"][1].f());
		g->lz = gj["pos"][2].f();
		g->lrot = gj["rot"].f();
		g->lscale = Vec2(gj["sc"][(size_t)0].f(1), gj["sc"][1].f(1));
		int p = gj["p"].i(-1);
		if (p >= 0) {
			g->parent = objs[base + p].get();
			g->parent->children.push_back(g.get());
		} else if (parent) {
			g->parent = parent;
			parent->children.push_back(g.get());
		}
		made.push_back(g.get());
		objs.push_back(std::move(g));
	}
	for (size_t i = 0; i < n; i++) {
		GameObject *g = objs[base + i].get();
		const Json &cs = gos[i]["c"];
		for (size_t k = 0; k < cs.size(); k++) {
			Component *c = make_component(g, cs[k], l, root);
			c->go = g;
			c->j = &cs[k];
			g->comps.emplace_back(c);
			if (auto *r = dynamic_cast<Rigidbody2D *>(c)) g->rb = r;
		}
	}
}

Component *Scene::make_component(GameObject *g, const Json &c, Library *l, const Json &root) {
	(void)g;
	const std::string &t = c["t"].s();
	auto v2 = [](const Json &a) { return Vec2(a[(size_t)0].f(), a[1].f()); };
	if (t == "SR") {
		auto *s = new SpriteRenderer;
		s->lib = l;
		s->sym = c["sym"].i();
		for (int i = 0; i < 4; i++) s->color[i] = c["col"][i].f(1);
		s->flipX = c["fx"].b();
		s->flipY = c["fy"].b();
		s->layer = c["lay"].i();
		s->order = c["ord"].i();
		s->enabled = c["en"].b(true);
		s->type = t;
		return s;
	}
	if (t == "RB") {
		auto *r = new Rigidbody2D;
		r->bodyType = c["type"].i();
		r->simulated = c["sim"].b(true);
		r->autoMass = c["auto"].b(true);
		r->mass = c["mass"].f(1);
		r->linearDrag = c["ld"].f();
		r->angularDrag = c["ad"].f();
		r->gravityScale = c["gs"].f(1);
		r->constraints = c["cons"].i();
		if (c["mat"].is_arr()) {
			r->friction = c["mat"][(size_t)0].f();
			r->bounciness = c["mat"][1].f();
		}
		r->type = t;
		return r;
	}
	if (t == "Box" || t == "Circle" || t == "Polygon" || t == "Edge" || t == "Capsule") {
		auto *k = new Collider2D;
		k->type = t;
		k->enabled = c["en"].b(true);
		k->trigger = c["trig"].b();
		k->usedByEffector = c["eff"].b();
		k->offset = v2(c["off"]);
		k->density = c["dens"].f(1);
		if (c["mat"].is_arr()) {
			k->hasMaterial = true;
			k->friction = c["mat"][(size_t)0].f();
			k->bounciness = c["mat"][1].f();
		}
		if (t == "Box") {
			k->kind = Collider2D::BOX;
			k->size = v2(c["size"]);
			k->edgeRadius = c["er"].f();
		} else if (t == "Circle") {
			k->kind = Collider2D::CIRCLE;
			k->radius = c["r"].f(0.5f);
		} else if (t == "Capsule") {
			k->kind = Collider2D::CAPSULE;
			k->size = v2(c["size"]);
			k->radius = c["dir"].i(); // 0 vertical, 1 horizontal
		} else if (t == "Polygon") {
			k->kind = Collider2D::POLYGON;
			const Json &cv = c["convex"];
			for (size_t i = 0; i < cv.size(); i++) {
				std::vector<Vec2> poly;
				for (size_t q = 0; q < cv[i].size(); q++) poly.push_back(v2(cv[i][q]));
				k->polys.push_back(poly);
			}
		} else {
			k->kind = Collider2D::EDGE;
			const Json &pts = c["pts"];
			for (size_t i = 0; i < pts.size(); i++) k->points.push_back(v2(pts[i]));
			k->edgeRadius = c["er"].f();
		}
		return k;
	}
	if (t.size() > 0 && (t == "Hinge" || t == "Distance" || t == "Slider" || t == "Spring" || t == "Fixed" || t == "Wheel" ||
	                     t == "Relative" || t == "Friction" || t == "Target")) {
		auto *jn = new Joint2D;
		jn->type = t;
		jn->enabled = c["en"].b(true);
		return jn;
	}
	if (t.find("Effector2D") != std::string::npos) {
		auto *e = new Effector2D;
		e->type = t;
		e->enabled = c["Enabled"].b(true);
		return e;
	}
	if (t == "AS") {
		auto *a = new AudioSource;
		a->type = t;
		a->enabled = c["en"].b(true);
		a->sound = c["snd"].s();
		a->volume = c["vol"].f(1);
		a->pitch = c["pitch"].f(1);
		a->loop = c["loop"].b();
		a->playOnAwake = c["awake"].b();
		return a;
	}
	if (t == "FSM") {
		auto *f = new Fsm;
		f->type = t;
		f->cls = "PlayMakerFSM";
		f->name = c["name"].s();
		f->enabled = c["en"].b(true);
		return f;
	}
	if (t == "MB") {
		const std::string &cls = c["c"].s();
		Behaviour *b = make_behaviour(cls);
		if (!b) b = new Behaviour;
		b->type = "MB:" + cls;
		b->cls = cls;
		b->enabled = c["en"].b(true);
		return b;
	}
	(void)root;
	auto *x = new Component;
	x->type = t;
	return x;
}

const Json &Scene::asset(const std::string &key) const {
	const Json &a = data["assets"][key];
	if (!a.is_null()) return a;
	return common()["assets"][key];
}
const Json &Scene::asset(const Json &ref) const {
	if (!ref.is_obj() || !ref.has("a")) return Json::null();
	return asset(ref["a"].s());
}
const Clip *Scene::clip(const Json &ref) {
	if (!ref.is_obj() || !ref.has("a")) return nullptr;
	const std::string &key = ref["a"].s();
	auto it = clips.find(key);
	if (it != clips.end()) return &it->second;
	const Json &a = asset(key);
	if (a["t"].s() != "Clip") return nullptr;
	Clip &c = clips[key];
	c.name = a["n"].s();
	for (size_t i = 0; i < a["frames"].size(); i++) c.frames.push_back(a["frames"][i].i());
	c.length = a["len"].f();
	c.loop = a["loop"].b();
	const Json &t = a["times"];
	if (t.size())
		for (size_t i = 0; i < t.size(); i++) {
			int k = t[i][1].i();
			if (k >= 0 && k < (int)c.frames.size()) c.keys.push_back({t[i][(size_t)0].f(), c.frames[k]});
		}
	else
		for (size_t i = 0; i < c.frames.size(); i++) c.keys.push_back({c.length * i / c.frames.size(), c.frames[i]});
	return &c;
}

int Clip::sym_at(float t) const {
	if (keys.empty()) return 0;
	if (loop && length > 0) t = fmodf(t, length);
	int s = keys[0].second;
	for (auto &k : keys) {
		if (k.first > t + 1e-5f) break;
		s = k.second;
	}
	return s;
}

GameObject *Scene::ref_go(const Json &ref, int base) const {
	if (!ref.is_obj() || !ref.has("g")) return nullptr;
	int i = base + ref["g"].i();
	return i >= 0 && i < (int)objs.size() ? objs[i].get() : nullptr;
}
Component *Scene::ref_comp(const Json &ref, int base) const {
	GameObject *g = ref_go(ref, base);
	if (!g) return nullptr;
	if (!ref.has("k")) return nullptr;
	int k = ref["k"].i();
	return k >= 0 && k < (int)g->comps.size() ? g->comps[k].get() : nullptr;
}

GameObject *Scene::instantiate(const Json &prefab, Library *l, const Vec2 &pos, float rot, GameObject *parent) {
	std::vector<GameObject *> made;
	int base = 0;
	const Json &root = l == &common_lib() ? common() : data;
	build(prefab["gos"], l, made, base, parent, root);
	if (made.empty()) return nullptr;
	GameObject *g = made[0];
	g->lpos = pos;
	g->lrot = rot;
	if (parent) g->set_position(pos);
	for (auto *m : made)
		if (m->activeInHierarchy()) create_physics(m);
	for (auto *m : made)
		if (m->activeInHierarchy()) awake(m);
	return g;
}

GameObject *Scene::instantiate_named(const std::string &name, const Vec2 &pos, float rot) {
	const Json &p = common()["prefabs"][name];
	if (p.is_null()) return nullptr;
	return instantiate(p, &common_lib(), pos, rot);
}

void Scene::awake(GameObject *g) {
	for (auto &c : g->comps) {
		auto *b = dynamic_cast<Behaviour *>(c.get());
		if (!b || !b->enabled) continue;
		if (!b->awoken) {
			b->awoken = true;
			b->Awake();
		}
	}
	for (auto &c : g->comps) {
		auto *b = dynamic_cast<Behaviour *>(c.get());
		if (!b || !b->enabled) continue;
		b->OnEnable();
		if (!b->started) to_start_.push_back(b);
	}
	for (auto &c : g->comps)
		if (auto *a = dynamic_cast<AudioSource *>(c.get()))
			if (a->enabled && a->playOnAwake) a->play();
}

void Scene::start() {
	for (auto &g : objs)
		if (g->activeInHierarchy()) awake(g.get());
}

std::vector<Behaviour *> Scene::behaviours() const {
	std::vector<Behaviour *> out;
	for (auto &g : objs) {
		if (g->destroyed || !g->activeInHierarchy()) continue;
		for (auto &c : g->comps)
			if (auto *b = dynamic_cast<Behaviour *>(c.get()))
				if (b->enabled) out.push_back(b);
	}
	return out;
}

// ------------------------------------------------------------------ physics objects
void Scene::create_physics(GameObject *g) {
	if (g->rb && !g->rb->body) create_body(g->rb);
	for (auto &c : g->comps)
		if (auto *k = dynamic_cast<Collider2D *>(c.get()))
			if (!k->created && k->enabled) create_collider(k);
	if (g->rb && g->rb->body && !g->rb->autoMass) {
		b2MassData md;
		g->rb->body->GetMassData(&md);
		if (md.mass > 0) md.I *= g->rb->mass / md.mass;
		md.mass = g->rb->mass;
		g->rb->body->SetMassData(&md);
	}
	for (auto &c : g->comps)
		if (auto *jn = dynamic_cast<Joint2D *>(c.get()))
			if (!jn->joint && jn->enabled) later.push_back([this, jn]() {
				if (!jn->joint && jn->go->activeInHierarchy() && !jn->go->destroyed) create_joint(jn);
			});
}

void Scene::create_body(Rigidbody2D *r) {
	GameObject *g = r->go;
	b2BodyDef bd;
	bd.type = r->bodyType == 0 ? b2_dynamicBody : r->bodyType == 1 ? b2_kinematicBody : b2_staticBody;
	bd.position = g->position();
	bd.angle = g->rotation() * kDeg;
	bd.linearDamping = r->linearDrag;
	bd.angularDamping = r->angularDrag;
	bd.gravityScale = r->gravityScale;
	bd.fixedRotation = (r->constraints & 4) != 0;
	bd.bullet = r->j && (*r->j)["cont"].i() == 1;
	int sleep = r->j ? (*r->j)["sleep"].i(1) : 1;
	bd.allowSleep = sleep != 0;
	bd.awake = sleep != 2;
	bd.enabled = r->simulated;
	bd.userData.pointer = (uintptr_t)r;
	r->body = world->CreateBody(&bd);
	// colliders below it that have no rigidbody of their own are on it
	std::function<void(GameObject *)> rec = [&](GameObject *c) {
		for (auto *ch : c->children) {
			if (ch->rb || !ch->activeInHierarchy()) continue;
			for (auto &cc : ch->comps)
				if (auto *k = dynamic_cast<Collider2D *>(cc.get()))
					if (k->created && !k->attached) {
						for (auto *f : k->fixtures) f->GetBody()->DestroyFixture(f);
						k->fixtures.clear();
						if (k->staticBody) world->DestroyBody(k->staticBody);
						k->staticBody = nullptr;
						k->created = false;
						create_collider(k);
					}
			rec(ch);
		}
	};
	rec(g);
}

void Scene::create_collider(Collider2D *k) {
	GameObject *g = k->go;
	Rigidbody2D *rb = nullptr;
	for (GameObject *p = g; p; p = p->parent)
		if (p->rb) {
			rb = p->rb;
			break;
		}
	b2Body *body;
	if (rb && rb->body) {
		body = rb->body;
		k->attached = rb;
	} else {
		b2BodyDef bd;
		bd.type = b2_staticBody;
		bd.position = g->position();
		bd.angle = g->rotation() * kDeg;
		bd.userData.pointer = 0;
		k->staticBody = body = world->CreateBody(&bd);
		k->attached = nullptr;
	}
	// the collider's space to its body's
	b2Transform bt = body->GetTransform();
	Affine gw = g->world();
	auto toBody = [&](const Vec2 &p) {
		Vec2 w = gw.apply(p + k->offset);
		return b2MulT(bt, b2Vec2(w.x, w.y));
	};
	Vec2 ls = g->lossy_scale();
	float smax = std::max(fabsf(ls.x), fabsf(ls.y));
	b2FixtureDef fd;
	fd.isSensor = k->trigger;
	fd.density = k->density;
	float fr = 0.4f, bo = 0;
	if (rb && rb->friction >= 0) {
		fr = rb->friction;
		bo = rb->bounciness;
	}
	if (k->hasMaterial) {
		fr = k->friction;
		bo = k->bounciness;
	}
	fd.friction = fr;
	fd.restitution = bo;
	fd.restitutionThreshold = 1;
	fd.userData.pointer = (uintptr_t)k;
	auto add = [&](const b2Shape &s) {
		fd.shape = &s;
		k->fixtures.push_back(body->CreateFixture(&fd));
	};
	auto poly = [&](const std::vector<Vec2> &pts) {
		if (pts.size() < 3) return;
		b2Vec2 v[b2_maxPolygonVertices];
		int n = std::min((int)pts.size(), (int)b2_maxPolygonVertices);
		for (int i = 0; i < n; i++) v[i] = toBody(pts[i]);
		// too small a polygon (Box2D refuses one under its slop): skip
		b2PolygonShape s;
		float area = 0;
		for (int i = 0; i < n; i++) area += v[i].x * v[(i + 1) % n].y - v[(i + 1) % n].x * v[i].y;
		if (fabsf(area) < 1e-5f) return;
		// Box2D 2.4 turns a hull it can't make (points closer than its slop) into a unit box: weld them first
		b2Vec2 w[b2_maxPolygonVertices];
		int m = 0;
		for (int i = 0; i < n; i++) {
			bool dup = false;
			for (int q = 0; q < m; q++)
				if (b2DistanceSquared(v[i], w[q]) < 0.25f * b2_linearSlop * b2_linearSlop) dup = true;
			if (!dup) w[m++] = v[i];
		}
		if (m < 3) return;
		s.Set(w, m);
		add(s);
	};
	switch (k->kind) {
	case Collider2D::BOX: {
		float hx = k->size.x / 2, hy = k->size.y / 2;
		poly({Vec2(-hx, -hy), Vec2(hx, -hy), Vec2(hx, hy), Vec2(-hx, hy)});
		break;
	}
	case Collider2D::CIRCLE: {
		b2CircleShape s;
		s.m_p = toBody(Vec2());
		s.m_radius = k->radius * smax;
		add(s);
		break;
	}
	case Collider2D::CAPSULE: {
		bool horiz = k->radius != 0;
		float w = k->size.x, h = k->size.y;
		float r = (horiz ? h : w) / 2;
		float half = std::max(0.0f, (horiz ? w : h) / 2 - r);
		if (horiz) poly({Vec2(-half, -r), Vec2(half, -r), Vec2(half, r), Vec2(-half, r)});
		else poly({Vec2(-r, -half), Vec2(r, -half), Vec2(r, half), Vec2(-r, half)});
		for (int e = -1; e <= 1; e += 2) {
			b2CircleShape s;
			s.m_p = toBody(horiz ? Vec2(e * half, 0) : Vec2(0, e * half));
			s.m_radius = r * smax;
			add(s);
		}
		break;
	}
	case Collider2D::POLYGON:
		for (auto &p : k->polys) poly(p);
		break;
	case Collider2D::EDGE:
		for (size_t i = 0; i + 1 < k->points.size(); i++) {
			b2EdgeShape s;
			b2Vec2 a = toBody(k->points[i]), b = toBody(k->points[i + 1]);
			if (b2DistanceSquared(a, b) < 1e-8f) continue;
			s.SetTwoSided(a, b);
			add(s);
		}
		break;
	}
	k->created = true;
}

static Vec2 v2of(const Json &a) { return Vec2(a["x"].f(), a["y"].f()); }

void Scene::create_joint(Joint2D *jn) {
	GameObject *g = jn->go;
	const Json &c = *jn->j;
	Rigidbody2D *ra = g->rb;
	if (!ra || !ra->body) return;
	jn->connected = dynamic_cast<Rigidbody2D *>(ref_comp(c["ConnectedRigidBody"], g->base));
	b2Body *bb = nullptr;
	if (jn->connected && jn->connected->body) bb = jn->connected->body;
	else {
		// anchored to the world: a static body at the origin
		b2BodyDef bd;
		bb = world->CreateBody(&bd);
	}
	Vec2 ls = g->lossy_scale();
	Vec2 anchor = v2of(c["Anchor"]);
	anchor = Vec2(anchor.x * ls.x, anchor.y * ls.y);
	Vec2 wa = ra->body->GetWorldPoint(anchor);
	Vec2 canchor = v2of(c["ConnectedAnchor"]);
	b2Vec2 lb;
	if (c["AutoConfigureConnectedAnchor"].b()) lb = bb->GetLocalPoint(wa);
	else if (jn->connected) {
		Vec2 cs = jn->connected->go->lossy_scale();
		lb = b2Vec2(canchor.x * cs.x, canchor.y * cs.y);
	} else
		lb = canchor;
	bool coll = c["EnableCollision"].b();
	const std::string &t = jn->type;
	b2Joint *joint = nullptr;
	if (t == "Hinge") {
		b2RevoluteJointDef d;
		d.bodyA = ra->body;
		d.bodyB = bb;
		d.localAnchorA = anchor;
		d.localAnchorB = lb;
		d.referenceAngle = bb->GetAngle() - ra->body->GetAngle();
		d.collideConnected = coll;
		jn->useLimits = c["UseLimits"].b();
		if (jn->useLimits) {
			d.enableLimit = true;
			// Unity's angle is the body's relative to the connected one: Box2D's the other way
			d.lowerAngle = -c["AngleLimits"]["m_UpperAngle"].f() * kDeg;
			d.upperAngle = -c["AngleLimits"]["m_LowerAngle"].f() * kDeg;
		}
		jn->useMotor = c["UseMotor"].b();
		jn->motorSpeed = c["Motor"]["m_MotorSpeed"].f();
		jn->maxMotorTorque = c["Motor"]["m_MaximumMotorForce"].f(10000);
		d.enableMotor = jn->useMotor;
		d.motorSpeed = -jn->motorSpeed * kDeg;
		d.maxMotorTorque = jn->maxMotorTorque;
		joint = world->CreateJoint(&d);
	} else if (t == "Distance" || t == "Spring") {
		b2DistanceJointDef d;
		d.bodyA = ra->body;
		d.bodyB = bb;
		d.localAnchorA = anchor;
		d.localAnchorB = lb;
		d.collideConnected = coll;
		float len = c["Distance"].f(1);
		if (c["AutoConfigureDistance"].b())
			len = b2Distance(ra->body->GetWorldPoint(anchor), bb->GetWorldPoint(lb));
		d.length = len;
		d.maxLength = len;
		d.minLength = (t == "Distance" && c["MaxDistanceOnly"].b()) ? 0 : len;
		if (t == "Spring") {
			float freq = c["Frequency"].f(1), damp = c["DampingRatio"].f();
			if (freq > 0) b2LinearStiffness(d.stiffness, d.damping, freq, damp, ra->body, bb);
			d.minLength = 0;
			d.maxLength = len * 100 + 100;
		}
		joint = world->CreateJoint(&d);
	} else if (t == "Slider") {
		b2PrismaticJointDef d;
		float ang = c["Angle"].f() * kDeg;
		b2Vec2 axisW(cosf(ang), sinf(ang));
		d.bodyA = bb;
		d.bodyB = ra->body;
		d.localAnchorA = lb;
		d.localAnchorB = anchor;
		d.localAxisA = bb->GetLocalVector(axisW);
		d.referenceAngle = ra->body->GetAngle() - bb->GetAngle();
		d.collideConnected = coll;
		jn->useLimits = c["UseLimits"].b();
		if (jn->useLimits) {
			d.enableLimit = true;
			d.lowerTranslation = c["TranslationLimits"]["m_LowerTranslation"].f();
			d.upperTranslation = c["TranslationLimits"]["m_UpperTranslation"].f();
		}
		jn->useMotor = c["UseMotor"].b();
		d.enableMotor = jn->useMotor;
		d.motorSpeed = c["Motor"]["m_MotorSpeed"].f();
		d.maxMotorForce = c["Motor"]["m_MaximumMotorForce"].f(10000);
		joint = world->CreateJoint(&d);
	} else if (t == "Fixed" || t == "Relative") {
		b2WeldJointDef d;
		d.bodyA = ra->body;
		d.bodyB = bb;
		d.localAnchorA = anchor;
		d.localAnchorB = lb;
		d.referenceAngle = bb->GetAngle() - ra->body->GetAngle();
		d.collideConnected = coll;
		joint = world->CreateJoint(&d);
	} else if (t == "Wheel") {
		b2WheelJointDef d;
		d.bodyA = bb;
		d.bodyB = ra->body;
		d.localAnchorA = lb;
		d.localAnchorB = anchor;
		d.localAxisA = bb->GetLocalVector(b2Vec2(0, 1));
		d.collideConnected = coll;
		float freq = c["Suspension"]["m_Frequency"].f(2), damp = c["Suspension"]["m_DampingRatio"].f(0.7f);
		b2LinearStiffness(d.stiffness, d.damping, freq, damp, bb, ra->body);
		jn->useMotor = c["UseMotor"].b();
		d.enableMotor = jn->useMotor;
		d.motorSpeed = -c["Motor"]["m_MotorSpeed"].f() * kDeg;
		d.maxMotorTorque = c["Motor"]["m_MaximumMotorForce"].f(10000);
		joint = world->CreateJoint(&d);
	}
	jn->joint = joint;
	if (joint) joint->GetUserData().pointer = (uintptr_t)jn;
}

void Scene::destroy_physics(GameObject *g) {
	// pairs with its colliders end
	for (auto &c : g->comps) {
		if (auto *jn = dynamic_cast<Joint2D *>(c.get())) {
			if (jn->joint) world->DestroyJoint(jn->joint);
			jn->joint = nullptr;
		}
	}
	for (auto &c : g->comps)
		if (auto *k = dynamic_cast<Collider2D *>(c.get())) {
			if (!k->created) continue;
			for (auto it = pairs_.begin(); it != pairs_.end();) {
				if (it->first.first == k || it->first.second == k) {
					if (it->second.entered) ended_.push_back(it->first);
					it = pairs_.erase(it);
				} else
					++it;
			}
			if (k->staticBody) world->DestroyBody(k->staticBody);
			else
				for (auto *f : k->fixtures)
					if (k->attached && k->attached->body) k->attached->body->DestroyFixture(f);
			k->fixtures.clear();
			k->staticBody = nullptr;
			k->attached = nullptr;
			k->created = false;
		}
	if (g->rb && g->rb->body) {
		// joints on it go with it
		for (b2JointEdge *je = g->rb->body->GetJointList(); je; je = je->next)
			if (auto *jn = (Joint2D *)je->joint->GetUserData().pointer) jn->joint = nullptr;
		// colliders of children carried by it
		std::function<void(GameObject *)> rec = [&](GameObject *c) {
			for (auto *ch : c->children) {
				if (ch->rb) continue;
				for (auto &cc : ch->comps)
					if (auto *k = dynamic_cast<Collider2D *>(cc.get()))
						if (k->attached == g->rb) {
							k->fixtures.clear();
							k->attached = nullptr;
							k->created = false;
						}
				rec(ch);
			}
		};
		rec(g);
		world->DestroyBody(g->rb->body);
		g->rb->body = nullptr;
	}
}

void Scene::refresh_active(GameObject *g, bool wasActive) {
	bool now = g->activeInHierarchy();
	if (now == wasActive) return;
	std::function<void(GameObject *)> rec = [&](GameObject *c) {
		if (!c->activeSelf) return;
		if (now) create_physics(c);
		for (auto *ch : c->children) rec(ch);
		if (!now) destroy_physics(c);
		for (auto &cc : c->comps) {
			auto *b = dynamic_cast<Behaviour *>(cc.get());
			if (!b || !b->enabled) continue;
			if (now) {
				if (!b->awoken) {
					b->awoken = true;
					b->Awake();
				}
				b->OnEnable();
				if (!b->started) to_start_.push_back(b);
			} else
				b->OnDisable();
		}
	};
	rec(g);
}

void GameObject::SetActive(bool on) {
	if (on == activeSelf || destroyed) return;
	bool was = activeInHierarchy();
	activeSelf = on;
	if (on) activeSelf = false, was = activeInHierarchy(), activeSelf = true;
	scene->refresh_active(this, was);
}

void Scene::destroy(GameObject *g, float delay) {
	if (!g || g->destroyed) return;
	if (delay > 0) {
		destroy_at_.push_back({g, time + delay});
		return;
	}
	later.push_back([this, g]() {
		if (g->destroyed) return;
		bool was = g->activeInHierarchy();
		std::function<void(GameObject *)> rec = [&](GameObject *c) {
			for (auto *ch : c->children) rec(ch);
			if (was && c->activeSelf) {
				for (auto &cc : c->comps)
					if (auto *b = dynamic_cast<Behaviour *>(cc.get()))
						if (b->enabled) b->OnDisable();
			}
			for (auto &cc : c->comps) {
				if (auto *b = dynamic_cast<Behaviour *>(cc.get())) {
					if (b->awoken) b->OnDestroy();
				}
				if (auto *a = dynamic_cast<AudioSource *>(cc.get())) a->stop();
			}
			destroy_physics(c);
			c->destroyed = true;
		};
		rec(g);
		if (g->parent) {
			auto &ch = g->parent->children;
			ch.erase(std::remove(ch.begin(), ch.end(), g), ch.end());
		}
	});
}

// ------------------------------------------------------------------ contacts
static Collider2D *col_of(b2Fixture *f) { return (Collider2D *)f->GetUserData().pointer; }

bool Scene::ShouldCollide(b2Fixture *a, b2Fixture *b) {
	Collider2D *ca = col_of(a), *cb = col_of(b);
	if (!ca || !cb) return true;
	if (!ca->enabled || !cb->enabled) return false;
	if (ca->attached && ca->attached == cb->attached) return false;
	return layers_collide(ca->go->layer, cb->go->layer);
}

void Scene::BeginContact(b2Contact *c) {
	Collider2D *a = col_of(c->GetFixtureA()), *b = col_of(c->GetFixtureB());
	if (!a || !b) return;
	if (b < a) std::swap(a, b);
	auto key = std::make_pair(a, b);
	auto it = pairs_.find(key);
	if (it == pairs_.end()) {
		bool trig = c->GetFixtureA()->IsSensor() || c->GetFixtureB()->IsSensor();
		pairs_[key] = Pair{a, b, trig, 1, false};
	} else
		it->second.count++;
}

void Scene::EndContact(b2Contact *c) {
	Collider2D *a = col_of(c->GetFixtureA()), *b = col_of(c->GetFixtureB());
	if (!a || !b) return;
	if (b < a) std::swap(a, b);
	auto key = std::make_pair(a, b);
	auto it = pairs_.find(key);
	if (it == pairs_.end()) return;
	if (--it->second.count <= 0) {
		if (it->second.entered) ended_.push_back(key);
		pairs_.erase(it);
	}
}

void Scene::PreSolve(b2Contact *c, const b2Manifold *) {
	// a PlatformEffector2D: one way, from above (its surface arc), as Unity's
	Collider2D *a = col_of(c->GetFixtureA()), *b = col_of(c->GetFixtureB());
	if (!a || !b) return;
	for (int s = 0; s < 2; s++) {
		Collider2D *pl = s ? b : a, *other = s ? a : b;
		if (!pl->usedByEffector) continue;
		Effector2D *e = pl->go->get<Effector2D>();
		if (!e || e->type != "PlatformEffector2D" || !e->enabled) continue;
		if (!(*e->j)["UseOneWay"].b(true)) continue;
		b2WorldManifold wm;
		c->GetWorldManifold(&wm);
		b2Vec2 n = wm.normal; // from A to B
		if (s == 0) n = -n;   // from the other to the platform
		// the platform's up, by its rotation and the effector's rotational offset
		float up = (pl->go->rotation() + (*e->j)["RotationalOffset"].f()) * kDeg;
		b2Vec2 upv(-sinf(up), cosf(up));
		float arc = (*e->j)["SurfaceArc"].f(180) * 0.5f * kDeg;
		// the contact counts when the other is pushed up by it: the normal from the platform within the arc
		b2Vec2 fromPl = -n;
		float ang = acosf(std::max(-1.0f, std::min(1.0f, b2Dot(fromPl, upv))));
		Rigidbody2D *orb = other->attached;
		bool movingUp = orb && orb->body && b2Dot(orb->body->GetLinearVelocity(), upv) > 0.5f;
		if (ang > arc || movingUp) c->SetEnabled(false);
	}
}

void Scene::PostSolve(b2Contact *, const b2ContactImpulse *) {}

static void make_contacts(b2Contact *c, Collider2D *self, std::vector<ContactPoint2D> &out) {
	Collider2D *a = col_of(c->GetFixtureA()), *b = col_of(c->GetFixtureB());
	if (!c->IsTouching() || !c->IsEnabled()) return;
	b2WorldManifold wm;
	c->GetWorldManifold(&wm);
	int n = c->GetManifold()->pointCount;
	bool selfIsA = a == self;
	Collider2D *other = selfIsA ? b : a;
	// Unity's normal points from the other collider to this one... its ContactPoint2D.normal is the surface normal
	// of the other collider at the point, pointing at this one
	b2Vec2 nrm = selfIsA ? -wm.normal : wm.normal;
	for (int i = 0; i < n; i++) {
		ContactPoint2D p;
		p.point = wm.points[i];
		p.normal = nrm;
		p.collider = other;
		p.otherCollider = self;
		p.rigidbody = other->attached;
		p.otherRigidbody = self->attached;
		p.normalImpulse = c->GetManifold()->points[i].normalImpulse;
		p.tangentImpulse = c->GetManifold()->points[i].tangentImpulse;
		b2Body *ba = self->attached && self->attached->body ? self->attached->body : nullptr;
		b2Body *bb = other->attached && other->attached->body ? other->attached->body : nullptr;
		b2Vec2 va = ba ? ba->GetLinearVelocityFromWorldPoint(p.point) : b2Vec2(0, 0);
		b2Vec2 vb = bb ? bb->GetLinearVelocityFromWorldPoint(p.point) : b2Vec2(0, 0);
		p.relativeVelocity = vb - va;
		out.push_back(p);
	}
}

void Scene::contacts_of(const Collider2D *k, std::vector<ContactPoint2D> &out) const {
	for (auto *f : k->fixtures)
		for (b2ContactEdge *ce = f->GetBody()->GetContactList(); ce; ce = ce->next) {
			b2Contact *c = ce->contact;
			if (c->GetFixtureA() != f && c->GetFixtureB() != f) continue;
			if (c->GetFixtureA()->IsSensor() || c->GetFixtureB()->IsSensor()) continue;
			if (!col_of(c->GetFixtureA()) || !col_of(c->GetFixtureB())) continue;
			make_contacts(c, const_cast<Collider2D *>(k), out);
		}
}

void Scene::contacts_of(const Rigidbody2D *r, std::vector<ContactPoint2D> &out) const {
	if (!r->body) return;
	for (b2ContactEdge *ce = r->body->GetContactList(); ce; ce = ce->next) {
		b2Contact *c = ce->contact;
		if (c->GetFixtureA()->IsSensor() || c->GetFixtureB()->IsSensor()) continue;
		Collider2D *a = col_of(c->GetFixtureA()), *b = col_of(c->GetFixtureB());
		if (!a || !b) continue;
		Collider2D *self = c->GetFixtureA()->GetBody() == r->body ? a : b;
		make_contacts(c, self, out);
	}
}

bool Scene::touching(const Collider2D *a, const Collider2D *b) const {
	auto key = a < b ? std::make_pair((Collider2D *)a, (Collider2D *)b) : std::make_pair((Collider2D *)b, (Collider2D *)a);
	return pairs_.count(key) > 0;
}

static void dispatch(GameObject *g, const std::function<void(Behaviour *)> &fn) {
	if (!g || g->destroyed || !g->activeInHierarchy()) return;
	std::vector<Behaviour *> bs;
	for (auto &c : g->comps)
		if (auto *b = dynamic_cast<Behaviour *>(c.get()))
			if (b->enabled) bs.push_back(b);
	for (auto *b : bs) fn(b);
}

// the callbacks for one side of a pair: on the collider's GameObject and its rigidbody's
static void callbacks(Collider2D *self, Collider2D *other, bool trigger, int phase, Scene *s) {
	GameObject *targets[2] = {self->go, self->attached ? self->attached->go : nullptr};
	if (targets[1] == targets[0]) targets[1] = nullptr;
	Collision2D col;
	if (!trigger) {
		col.collider = other;
		col.otherCollider = self;
		col.rigidbody = other->attached;
		col.gameObject = other->go;
		s->contacts_of(self, col.contacts);
		std::vector<ContactPoint2D> mine;
		for (auto &p : col.contacts)
			if (p.collider == other) mine.push_back(p);
		col.contacts.swap(mine);
		Vec2 va = self->attached ? self->attached->velocity() : Vec2();
		Vec2 vb = other->attached ? other->attached->velocity() : Vec2();
		col.relativeVelocity = vb - va;
	}
	for (GameObject *g : targets) {
		if (!g) continue;
		dispatch(g, [&](Behaviour *b) {
			if (trigger) {
				if (phase == 0) b->OnTriggerEnter2D(other);
				else if (phase == 1) b->OnTriggerStay2D(other);
				else b->OnTriggerExit2D(other);
			} else {
				if (phase == 0) b->OnCollisionEnter2D(col);
				else if (phase == 1) b->OnCollisionStay2D(col);
				else b->OnCollisionExit2D(col);
			}
		});
	}
}

// ------------------------------------------------------------------ effectors
static float circle_below(float cy, float r, float level) {
	// the area of a circle (centre height cy) under a horizontal line
	float h = level - (cy - r);
	if (h <= 0) return 0;
	if (h >= 2 * r) return 3.14159265f * r * r;
	float d = r - h; // centre above the line by d (negative: below)
	float a = r * r * acosf(std::max(-1.0f, std::min(1.0f, d / r))) - d * sqrtf(std::max(0.0f, r * r - d * d));
	return a;
}

static float poly_below(const b2PolygonShape *p, const b2Transform &t, float level, b2Vec2 &centroid) {
	// clip the polygon (world space) under the line y = level: area and centroid
	std::vector<b2Vec2> in, out;
	for (int i = 0; i < p->m_count; i++) in.push_back(b2Mul(t, p->m_vertices[i]));
	for (size_t i = 0; i < in.size(); i++) {
		b2Vec2 a = in[i], b = in[(i + 1) % in.size()];
		bool ia = a.y <= level, ib = b.y <= level;
		if (ia) out.push_back(a);
		if (ia != ib) {
			float k = (level - a.y) / (b.y - a.y);
			out.push_back(b2Vec2(a.x + (b.x - a.x) * k, level));
		}
	}
	float area = 0;
	b2Vec2 c(0, 0);
	for (size_t i = 0; i + 2 < out.size() + 0 && out.size() >= 3; i++) {
		if (i == 0) {
			for (size_t q = 1; q + 1 < out.size(); q++) {
				b2Vec2 e1 = out[q] - out[0], e2 = out[q + 1] - out[0];
				float a = 0.5f * b2Cross(e1, e2);
				area += a;
				c += a * (1.0f / 3) * (out[0] + out[q] + out[q + 1]);
			}
		}
		break;
	}
	if (fabsf(area) > 1e-9f) c *= 1.0f / area;
	centroid = c;
	return fabsf(area);
}

void Scene::effectors() {
	for (auto &pr : pairs_) {
		Pair &p = pr.second;
		for (int s = 0; s < 2; s++) {
			Collider2D *ec = s ? p.b : p.a, *oc = s ? p.a : p.b;
			if (!ec->usedByEffector || !ec->enabled) continue;
			Effector2D *e = ec->go->get<Effector2D>();
			if (!e || !e->enabled || !e->go->activeInHierarchy()) continue;
			Rigidbody2D *orb = oc->attached;
			if (!orb || !orb->body || orb->bodyType != 0 || oc->trigger) continue;
			const Json &ej = *e->j;
			if (ej["UseColliderMask"].b() && !((ej["ColliderMask"]["m_Bits"].i(-1) >> oc->go->layer) & 1)) continue;
			b2Body *body = orb->body;
			if (e->type == "BuoyancyEffector2D") {
				Vec2 lo, hi;
				ec->bounds(lo, hi);
				// the surface: the effector's top, moved by its surface level (in its own space, scaled)
				float level = ec->go->position().y + ej["SurfaceLevel"].f() * ec->go->lossy_scale().y;
				(void)lo;
				(void)hi;
				float dens = ej["Density"].f(1);
				float area = 0;
				b2Vec2 cen(0, 0);
				float total = 0;
				for (auto *f : oc->fixtures) {
					const b2Shape *sh = f->GetShape();
					if (sh->GetType() == b2Shape::e_circle) {
						auto *cs = (const b2CircleShape *)sh;
						b2Vec2 wc = b2Mul(body->GetTransform(), cs->m_p);
						float a = circle_below(wc.y, cs->m_radius, level);
						area += a;
						cen += a * b2Vec2(wc.x, std::min(wc.y, level - 0.0f) - 0.0f);
						total += 3.14159265f * cs->m_radius * cs->m_radius;
					} else if (sh->GetType() == b2Shape::e_polygon) {
						b2Vec2 c;
						float a = poly_below((const b2PolygonShape *)sh, body->GetTransform(), level, c);
						area += a;
						cen += a * c;
					}
				}
				if (area <= 1e-6f) continue;
				cen *= 1.0f / area;
				b2Vec2 g = world->GetGravity();
				b2Vec2 force = -dens * area * g;
				body->ApplyForce(force, cen, true);
				// drag, by how much is under
				float frac = total > 0 ? std::min(1.0f, area / total) : 1;
				float ld = ej["LinearDrag"].f() * frac, ad = ej["AngularDrag"].f() * frac;
				body->ApplyForceToCenter(-ld * body->GetMass() * body->GetLinearVelocity(), true);
				body->ApplyTorque(-ad * body->GetInertia() * body->GetAngularVelocity(), true);
				// flow
				float fm = ej["FlowMagnitude"].f();
				if (fm != 0) {
					float fa = ej["FlowAngle"].f() * kDeg;
					body->ApplyForceToCenter(fm * b2Vec2(cosf(fa), sinf(fa)), true);
				}
			} else if (e->type == "AreaEffector2D") {
				float ang = ej["ForceAngle"].f() * kDeg;
				if (!ej["UseGlobalAngle"].b()) ang += ec->go->rotation() * kDeg;
				float mag = ej["ForceMagnitude"].f();
				b2Vec2 f(cosf(ang) * mag, sinf(ang) * mag);
				int target = ej["ForceTarget"].i(); // 0 rigidbody (centre of mass), 1 collider
				if (target == 0) body->ApplyForceToCenter(f, true);
				else body->ApplyForce(f, oc->world_center(), true);
				float ld = ej["Drag"].f(), ad = ej["AngularDrag"].f();
				if (ld) body->ApplyForceToCenter(-ld * body->GetMass() * body->GetLinearVelocity(), true);
				if (ad) body->ApplyTorque(-ad * body->GetInertia() * body->GetAngularVelocity(), true);
			} else if (e->type == "PointEffector2D") {
				Vec2 c = ec->go->position();
				b2Vec2 d = body->GetWorldCenter() - b2Vec2(c.x, c.y);
				float dist = d.Length();
				if (dist < 1e-4f) continue;
				d *= 1.0f / dist;
				float mag = ej["ForceMagnitude"].f();
				float scale = ej["DistanceScale"].f(1);
				int mode = ej["ForceMode"].i(); // 0 constant, 1 inverse linear, 2 inverse squared
				if (mode == 1) mag /= std::max(0.01f, dist * scale);
				if (mode == 2) mag /= std::max(0.01f, dist * scale * dist * scale);
				body->ApplyForceToCenter(mag * d, true);
				float ld = ej["Drag"].f();
				if (ld) body->ApplyForceToCenter(-ld * body->GetMass() * body->GetLinearVelocity(), true);
			} else if (e->type == "SurfaceEffector2D") {
				// pushes what touches along the surface
				float speed = ej["Speed"].f();
				float ang = ec->go->rotation() * kDeg;
				b2Vec2 tdir(cosf(ang), sinf(ang));
				float v = b2Dot(body->GetLinearVelocity(), tdir);
				float scale = ej["ForceScale"].f(0.1f);
				body->ApplyForceToCenter(((speed - v) * body->GetMass() * scale / dt) * tdir, true);
			}
		}
	}
}

// ------------------------------------------------------------------ the loop
void Scene::fixed_update() {
	// Start before the first update of a script
	while (!to_start_.empty()) {
		auto list = to_start_;
		to_start_.clear();
		for (auto *b : list)
			if (!b->started && b->active_and_enabled()) {
				b->started = true;
				b->Start();
			}
	}
	for (auto *b : behaviours())
		if (b->active_and_enabled()) b->FixedUpdate();
	for (auto &f : later) f();
	later.clear();
	effectors();
	// Unity steps with the time scale (LevelPhysics' speed)
	float h = dt * timeScale;
	if (h > 0) {
		world->Step(h, physics.velIt, physics.posIt);
		fixedTime += h;
	}
	sync_transforms();
	for (auto *b : behaviours())
		if (b->active_and_enabled()) b->AfterStep();
	// callbacks: enter, stay, exit
	std::vector<Pair> enter, stay;
	for (auto &pr : pairs_) {
		Pair &p = pr.second;
		if (!p.entered) {
			// Box2D begins a contact as the shapes' boxes touch: Unity's callbacks need them touching
			bool touch = false;
			for (auto *f : p.a->fixtures) {
				for (b2ContactEdge *ce = f->GetBody()->GetContactList(); ce && !touch; ce = ce->next) {
					b2Contact *c = ce->contact;
					Collider2D *ca = col_of(c->GetFixtureA()), *cb = col_of(c->GetFixtureB());
					if (((ca == p.a && cb == p.b) || (ca == p.b && cb == p.a)) && c->IsTouching()) touch = true;
				}
				if (touch) break;
			}
			if (!touch) continue;
			p.entered = true;
			enter.push_back(p);
		} else
			stay.push_back(p);
	}
	auto ended = ended_;
	ended_.clear();
	for (auto &p : enter) {
		callbacks(p.a, p.b, p.trigger, 0, this);
		callbacks(p.b, p.a, p.trigger, 0, this);
	}
	for (auto &p : stay) {
		if (!p.a->created || !p.b->created) continue;
		callbacks(p.a, p.b, p.trigger, 1, this);
		callbacks(p.b, p.a, p.trigger, 1, this);
	}
	for (auto &k : ended) {
		bool trig = k.first->trigger || k.second->trigger;
		callbacks(k.first, k.second, trig, 2, this);
		callbacks(k.second, k.first, trig, 2, this);
	}
	for (auto &f : later) f();
	later.clear();
}

void Scene::sync_transforms() {
	for (auto &g : objs) {
		if (g->destroyed || !g->rb || !g->rb->body) continue;
		Rigidbody2D *r = g->rb;
		if (r->bodyType == 2) continue;
		b2Body *b = r->body;
		if (r->constraints & 3) {
			// frozen axes: the body stays where its transform is on them
			b2Vec2 v = b->GetLinearVelocity();
			Vec2 p = g->position();
			b2Vec2 bp = b->GetPosition();
			if (r->constraints & 1) {
				v.x = 0;
				bp.x = p.x;
			}
			if (r->constraints & 2) {
				v.y = 0;
				bp.y = p.y;
			}
			b->SetLinearVelocity(v);
			b->SetTransform(bp, b->GetAngle());
		}
		Vec2 p = b->GetPosition();
		float a = b->GetAngle() / kDeg;
		if (g->parent) {
			Affine inv = g->parent->world().inverse();
			g->lpos = inv.apply(p);
			g->lrot = a - g->parent->rotation();
		} else {
			g->lpos = p;
			g->lrot = a;
		}
	}
}

void Scene::update(float d) {
	time += d * timeScale;
	frame++;
	for (auto *b : behaviours())
		if (b->active_and_enabled() && b->started) b->Update();
	for (auto *b : behaviours())
		if (b->active_and_enabled() && b->started) b->LateUpdate();
	// timers (Invoke, delayed destroys)
	for (size_t i = 0; i < timers.size();) {
		if (timers[i].t <= time) {
			auto fn = timers[i].fn;
			timers.erase(timers.begin() + i);
			fn();
		} else
			i++;
	}
	for (size_t i = 0; i < destroy_at_.size();) {
		if (destroy_at_[i].second <= time) {
			GameObject *g = destroy_at_[i].first;
			destroy_at_.erase(destroy_at_.begin() + i);
			destroy(g);
		} else
			i++;
	}
	for (auto &f : later) f();
	later.clear();
}

// ------------------------------------------------------------------ queries
namespace {
struct PointCb : b2QueryCallback {
	b2Vec2 p;
	int mask;
	bool triggers;
	Collider2D *found = nullptr;
	bool ReportFixture(b2Fixture *f) override {
		Collider2D *c = col_of(f);
		if (!c || !c->enabled) return true;
		if (!triggers && f->IsSensor()) return true;
		if (!((mask >> c->go->layer) & 1)) return true;
		if (f->TestPoint(p)) {
			found = c;
			return false;
		}
		return true;
	}
};
struct CircleCb : b2QueryCallback {
	b2CircleShape circle;
	int mask;
	bool triggers;
	std::vector<Collider2D *> *out;
	bool ReportFixture(b2Fixture *f) override {
		Collider2D *c = col_of(f);
		if (!c || !c->enabled) return true;
		if (!triggers && f->IsSensor()) return true;
		if (!((mask >> c->go->layer) & 1)) return true;
		for (int i = 0; i < f->GetShape()->GetChildCount(); i++) {
			b2Transform id;
			id.SetIdentity();
			if (b2TestOverlap(&circle, 0, f->GetShape(), i, id, f->GetBody()->GetTransform())) {
				if (std::find(out->begin(), out->end(), c) == out->end()) out->push_back(c);
				break;
			}
		}
		return true;
	}
};
struct RayCb : b2RayCastCallback {
	int mask;
	bool triggers;
	Collider2D *hit = nullptr;
	b2Vec2 point, normal;
	float fraction = 1;
	float ReportFixture(b2Fixture *f, const b2Vec2 &p, const b2Vec2 &n, float fr) override {
		Collider2D *c = col_of(f);
		if (!c || !c->enabled) return -1;
		if (!triggers && f->IsSensor()) return -1;
		if (!((mask >> c->go->layer) & 1)) return -1;
		hit = c;
		point = p;
		normal = n;
		fraction = fr;
		return fr;
	}
};
} // namespace

Collider2D *Scene::overlap_point(const Vec2 &p, int mask, bool triggers) const {
	PointCb cb;
	cb.p = p;
	cb.mask = mask;
	cb.triggers = triggers;
	b2AABB bb;
	bb.lowerBound = b2Vec2(p.x - 0.001f, p.y - 0.001f);
	bb.upperBound = b2Vec2(p.x + 0.001f, p.y + 0.001f);
	world->QueryAABB(&cb, bb);
	return cb.found;
}

void Scene::overlap_circle(const Vec2 &c, float r, std::vector<Collider2D *> &out, int mask, bool triggers) const {
	CircleCb cb;
	cb.circle.m_p = c;
	cb.circle.m_radius = r;
	cb.mask = mask;
	cb.triggers = triggers;
	cb.out = &out;
	b2AABB bb;
	bb.lowerBound = b2Vec2(c.x - r, c.y - r);
	bb.upperBound = b2Vec2(c.x + r, c.y + r);
	world->QueryAABB(&cb, bb);
}

bool Scene::raycast(const Vec2 &from, const Vec2 &dir, float dist, RayHit &hit, int mask, bool triggers) const {
	RayCb cb;
	cb.mask = mask;
	cb.triggers = triggers;
	Vec2 d = dir.norm();
	Vec2 to = from + d * dist;
	if (dist <= 0) return false;
	world->RayCast(&cb, from, to);
	if (!cb.hit) return false;
	hit.collider = cb.hit;
	hit.point = cb.point;
	hit.normal = cb.normal;
	hit.fraction = cb.fraction;
	hit.distance = cb.fraction * dist;
	return true;
}

GameObject *Scene::find(const std::string &name) const {
	for (auto &g : objs)
		if (!g->destroyed && g->name == name && g->activeInHierarchy()) return g.get();
	return nullptr;
}
GameObject *Scene::find_with_tag(const std::string &tag) const {
	for (auto &g : objs)
		if (!g->destroyed && g->tag == tag && g->activeInHierarchy()) return g.get();
	return nullptr;
}
void Scene::find_all_with_tag(const std::string &tag, std::vector<GameObject *> &out) const {
	for (auto &g : objs)
		if (!g->destroyed && g->tag == tag && g->activeInHierarchy()) out.push_back(g.get());
}

// the game's sounds, loaded once (0: there's none)
static int sound_id(const std::string &name) {
	auto &ids = g_sound_ids;
	auto it = ids.find(name);
	if (it != ids.end()) return it->second;
	int id = audio::load("rb4/sounds/" + name + ".wav");
	ids[name] = id;
	return id;
}

void Scene::play_sound(const std::string &group, float volume) {
	auto it = soundGroups.find(group);
	std::string snd = group;
	if (it != soundGroups.end() && !it->second.empty()) snd = it->second[rand() % it->second.size()];
	int id = sound_id(snd);
	if (!id && it == soundGroups.end()) {
		// the game's own groups (pl_jump: pl_jump1..3)
		int n = 0;
		while (n < 9 && sound_id(group + std::to_string(n + 1))) n++;
		if (n) id = sound_id(group + std::to_string(rand() % n + 1));
	}
	if (id) audio::play(id, volume);
}

void Scene::set_friction(Rigidbody2D *rb, float f) {
	if (!rb || !rb->body) return;
	for (b24::b2Fixture *fx = rb->body->GetFixtureList(); fx; fx = fx->GetNext()) fx->SetFriction(f);
	for (b24::b2ContactEdge *e = rb->body->GetContactList(); e; e = e->next) e->contact->ResetFriction();
}

// ------------------------------------------------------------------ drawing
void draw_sprite(Library *lib, int sym, int frame, const Affine &m, const float *rgba, float camX, float camY, float ppu) {
	Symbol *s = lib->symbol(sym);
	if (!s || s->images.empty()) return;
	Image *im = s->images[std::min(frame, (int)s->images.size() - 1)];
	if (!im) return;
	int tex = lib->page_texture(im->page);
	if (!tex) return;
	// symbol space (hundredths of a unit, y down) -> world -> screen
	float x0 = im->ox, y0 = im->oy, x1 = im->ox + im->pw / im->zoom, y1 = im->oy + im->ph / im->zoom;
	float sx[4] = {x0, x1, x1, x0}, sy[4] = {y0, y0, y1, y1};
	float us[4] = {im->u0, im->u1, im->u1, im->u0}, vs[4] = {im->v0, im->v0, im->v1, im->v1};
	gfx::Vertex v[4];
	float a = rgba[3];
	for (int i = 0; i < 4; i++) {
		Vec2 w = m.apply(Vec2(sx[i] * 0.01f, -sy[i] * 0.01f));
		v[i].x = gfx::kScreenW * 0.5f + (w.x - camX) * ppu;
		v[i].y = gfx::kScreenH * 0.5f - (w.y - camY) * ppu;
		v[i].u = us[i];
		v[i].v = vs[i];
		v[i].r = rgba[0] * a;
		v[i].g = rgba[1] * a;
		v[i].b = rgba[2] * a;
		v[i].a = a;
	}
	gfx::draw_quad(tex, v);
}

void Scene::render(float camX, float camY, float size) const {
	float ppu = gfx::kScreenH / (2 * size);
	float halfW = gfx::kScreenW * 0.5f / ppu, halfH = size;
	struct Item {
		const SpriteRenderer *sr;
		Affine m;
		float z;
		int idx;
	};
	std::vector<Item> items;
	for (auto &g : objs) {
		if (g->destroyed || !g->activeInHierarchy()) continue;
		for (auto &c : g->comps) {
			auto *sr = dynamic_cast<SpriteRenderer *>(c.get());
			if (!sr || !sr->enabled || !sr->sym || sr->color[3] <= 0) continue;
			Affine m = g->world();
			if (sr->flipX) m = m * Affine::trs(0, 0, 0, -1, 1);
			if (sr->flipY) m = m * Affine::trs(0, 0, 0, 1, -1);
			// off screen: skip (the symbol's box, transformed)
			Symbol *s = sr->lib->symbol(sr->sym);
			if (!s) continue;
			float bx[4] = {s->bounds.x0, s->bounds.x1, s->bounds.x1, s->bounds.x0}, by[4] = {s->bounds.y0, s->bounds.y0, s->bounds.y1, s->bounds.y1};
			float lx = 1e9f, hx = -1e9f, ly = 1e9f, hy = -1e9f;
			for (int i = 0; i < 4; i++) {
				Vec2 w = m.apply(Vec2(bx[i] * 0.01f, -by[i] * 0.01f));
				lx = std::min(lx, w.x);
				hx = std::max(hx, w.x);
				ly = std::min(ly, w.y);
				hy = std::max(hy, w.y);
			}
			if (hx < camX - halfW || lx > camX + halfW || hy < camY - halfH || ly > camY + halfH) continue;
			items.push_back({sr, m, g->z(), (int)items.size()});
		}
	}
	std::stable_sort(items.begin(), items.end(), [](const Item &a, const Item &b) {
		if (a.sr->layer != b.sr->layer) return a.sr->layer < b.sr->layer;
		if (a.sr->order != b.sr->order) return a.sr->order < b.sr->order;
		if (a.z != b.z) return a.z > b.z;
		return a.idx < b.idx;
	});
	for (auto &it : items) {
		const SpriteRenderer *sr = it.sr;
		draw_sprite(sr->lib, sr->sym, 0, it.m, sr->color, camX, camY, ppu);
	}
}

} // namespace rb4
