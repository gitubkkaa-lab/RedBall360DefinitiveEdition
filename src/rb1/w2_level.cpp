// World 2: the Unity edition's LevelController, RedBallController and level scripts, on World 1's physics.
#include "w2_level.h"
#include "level.h"
#include "../engine/audio.h"
#include "../engine/platform.h"
#include "../engine/settings.h"
#include "../engine/ui.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <sstream>

namespace rb1 {

float W2Level::kMass = 3.14159265f * 0.35f * 0.35f; // PlayerBox: a circle of 10.5 px (0.35 m), density 1
int W2Level::highestCheckpointReached = 1;

static const float kDeg = 3.14159265f / 180;
// shapes' categories: Unity's kinematic bodies and the ground don't touch each other
static const uint16 CAT_STATIC = 1, CAT_KIN = 2, CAT_DYN = 4;
// stage px per Unity unit on the screen: tk2dCameraMove's 100 px a unit at LevelController's zoom for a 1280 px wide
// screen, Lerp(0.8, 2.5, InverseLerp(960, 2560, 1280))
// screen px per stage px: World 1's (ui::kStageScale), so the ball is the same size on the screen in both worlds
static const float kScreenPerUnit = ui::kStageScale;

float W2Script::f(const char *k, float d) const {
	auto it = args.find(k);
	return it == args.end() ? d : (float)atof(it->second.c_str());
}
float W2Script::vx(const char *k) const {
	auto it = args.find(k);
	return it == args.end() ? 0 : (float)atof(it->second.c_str());
}
float W2Script::vy(const char *k) const {
	auto it = args.find(k);
	if (it == args.end()) return 0;
	size_t c = it->second.find(',');
	return c == std::string::npos ? 0 : (float)atof(it->second.c_str() + c + 1);
}
int W2Script::ref(const char *k) const {
	auto it = args.find(k);
	if (it == args.end() || it->second.empty() || it->second[0] != '@') return -1;
	return atoi(it->second.c_str() + 1);
}

bool W2Object::inHierarchy(const W2Level *l) const {
	const W2Object *o = this;
	while (o) {
		if (!o->activeSelf || o->destroyed) return false;
		o = o->parent >= 0 ? &l->objs[o->parent] : nullptr;
	}
	return true;
}

float W2Level::frand(float a, float b) {
	rng_ = rng_ * 1103515245 + 12345;
	return a + (b - a) * (((unsigned)rng_ >> 8) & 0xFFFF) / 65535.0f;
}

static uint32_t parse_rgba(const std::string &s) { return (uint32_t)strtoul(s.c_str(), nullptr, 16); }

static std::string unders(std::string s) {
	for (char &c : s)
		if (c == '_') c = ' ';
	return s;
}

// --- loading

bool W2Level::load(const std::string &file, bool prefab, std::vector<W2Object> &into, std::vector<W2Joint> &joints, int base) {
	std::vector<uint8_t> data;
	if (!plat::read_file(file, data)) {
		plat::log("rb1w2: no %s", file.c_str());
		return false;
	}
	std::istringstream in(std::string(data.begin(), data.end()));
	std::string line;
	while (std::getline(in, line)) {
		if (!line.empty() && line.back() == '\r') line.pop_back();
		std::istringstream ls(line);
		std::string kw;
		ls >> kw;
		if (kw == "GO") {
			W2Object o;
			std::string active;
			ls >> o.idx >> o.parent >> active >> o.tag >> o.name >> o.parentX >> o.parentY >> o.worldX >> o.worldY;
			o.idx += base;
			if (o.parent >= 0) o.parent += base;
			o.activeSelf = active == "1";
			if (o.tag == "-") o.tag.clear();
			into.push_back(o);
		} else if (kw == "BODY") {
			int i;
			std::string kind;
			int ccd;
			ls >> i;
			W2Object &o = into[i + base];
			ls >> kind >> o.bx >> o.by >> o.bangle >> o.mass >> o.gravityScale >> o.linDrag >> o.angDrag >> ccd >> o.constraints;
			o.hasBody = true;
			o.kinematic = kind == "kin";
		} else if (kw == "SHAPE") {
			int owner, i, sensor, enabled;
			W2ShapeDef d;
			std::string kind;
			ls >> owner >> i >> sensor >> enabled >> d.friction >> d.restitution >> d.density >> kind;
			d.owner = owner >= 0 ? owner + base : -1;
			d.sensor = sensor != 0;
			d.enabled = enabled != 0;
			if (kind == "circle") {
				d.circle = true;
				ls >> d.cx >> d.cy >> d.r;
			} else {
				std::string p;
				while (ls >> p) {
					float x, y;
					if (sscanf(p.c_str(), "%f,%f", &x, &y) == 2) {
						d.pts.push_back(x);
						d.pts.push_back(y);
					}
				}
			}
			into[i + base].owner = d.owner;
			into[i + base].shapeDefs.push_back(d);
		} else if (kw == "SPRITE") {
			int owner, i, play, on;
			float negz, order;
			std::string col;
			ls >> owner >> i;
			W2Object &o = into[i + base];
			o.owner = owner >= 0 ? owner + base : -1;
			ls >> o.sym >> negz >> order >> play >> col >> on >> o.rel.a >> o.rel.b >> o.rel.c >> o.rel.d >> o.rel.tx >> o.rel.ty;
			o.z = -negz;
			o.order = order;
			o.autoPlay = play != 0;
			o.rgba = parse_rgba(col);
			o.rendererOn = on != 0;
		} else if (kw == "TEXT") {
			int owner, i, on;
			std::string col, text;
			ls >> owner >> i;
			W2Object &o = into[i + base];
			ls >> o.textX >> o.textY >> o.textSize >> col >> on;
			std::getline(ls, text);
			while (!text.empty() && text[0] == ' ') text.erase(0, 1);
			o.text = unders(text);
			o.textRgba = parse_rgba(col);
			o.hasText = true;
			o.rendererOn = on != 0;
		} else if (kw == "SCRIPT") {
			int i;
			W2Script sc;
			ls >> i >> sc.type;
			std::string a;
			while (ls >> a) {
				size_t e = a.find('=');
				if (e == std::string::npos) continue;
				std::string k = a.substr(0, e), v = a.substr(e + 1);
				if (!v.empty() && v[0] == '@') v = "@" + std::to_string(atoi(v.c_str() + 1) + (atoi(v.c_str() + 1) >= 0 ? base : 0));
				sc.args[k] = v;
			}
			into[i + base].scripts.push_back(sc);
		} else if (kw == "JOINT") {
			W2Joint j;
			int collide;
			ls >> j.type >> j.a >> j.b >> j.ax >> j.ay >> j.cx >> j.cy >> collide;
			j.a += base;
			if (j.b >= 0) j.b += base;
			j.collide = collide != 0;
			float v;
			while (ls >> v) j.extra.push_back(v);
			joints.push_back(j);
		} else if (kw == "LINE") {
			int owner, i, n = 0;
			std::string rgb;
			ls >> owner >> i;
			W2Object &o = into[i + base];
			ls >> o.lineWidth >> rgb >> n;
			o.lineRgb = (uint32_t)strtoul(rgb.c_str(), nullptr, 16);
			o.lineOwner = n > 0 && owner >= 0 ? owner + base : -1;
			for (int k = 0; k < n; k++) {
				float x, y;
				char comma;
				if (ls >> x >> comma >> y) o.linePts.push_back(x), o.linePts.push_back(y);
			}
		} else if (kw == "BACKGROUND") {
			ls >> background_;
		} else if (kw == "BALL") {
			ls >> ballObj_;
		}
	}
	// (a prefab's lines number its own objects: they go after the level's, from base on)
	for (size_t k = base; k < into.size(); k++)
		if (into[k].parent >= 0) into[into[k].parent].children.push_back(into[k].idx);
	return true;
}

W2Level::W2Level(Library *lib, int id) : id_(id), lib_(lib) {
	b2AABB aabb;
	aabb.lowerBound.Set(-1000, -1000);
	aabb.upperBound.Set(1000, 1000);
	world_ = new b2World(aabb, b2Vec2(0, 10), true); // Level.as's world
	b2_flashPrismatic = false;
	world_->SetContactListener(this);
	b2BodyDef gd;
	ground_ = world_->CreateBody(&gd);
	// the ground's triggers on a body of their own: b2MarkInternalEdges would take a trigger's edge lying on a
	// platform's top for a seam, and the ball would fall through
	triggers_ = world_->CreateBody(&gd);
	char name[64];
	snprintf(name, sizeof name, "rb1w2/level%d.txt", id);
	if (!load(name, false, objs, joints_, 0) || ballObj_ < 0) return;
	// LevelController.Start: the ball at the checkpoint reached (Checkpoint1 at first), half a unit above it
	for (W2Object &o : objs)
		if (o.name == "Checkpoint" + std::to_string(highestCheckpointReached)) {
			W2Object &b = objs[ballObj_];
			b.bx = o.worldX * S;
			b.by = -(o.worldY + 0.5f) * S;
			// the checkpoints before it are already reached
		}
	for (W2Object &o : objs)
		if (o.name.compare(0, 10, "Checkpoint") == 0 && atoi(o.name.c_str() + 10) <= highestCheckpointReached &&
			atoi(o.name.c_str() + 10) > 1) {
			for (W2ShapeDef &d : o.shapeDefs) d.enabled = false;
			o.autoPlay = false;
			o.altSym = -1; // shown at its last frame
		}
	for (W2Object &o : objs)
		if (o.sym) {
			o.clip = DisplayObject::create(lib_, o.sym);
			if (o.clip) {
				if (o.altSym == -1) o.clip->goto_and_stop(o.clip->total_frames());
				else if (o.autoPlay) o.clip->play();
				else o.clip->goto_and_stop(1);
				o.clip->mul[0] = ((o.rgba >> 24) & 255) / 255.0f;
				o.clip->mul[1] = ((o.rgba >> 16) & 255) / 255.0f;
				o.clip->mul[2] = ((o.rgba >> 8) & 255) / 255.0f;
				o.clip->alpha = (o.rgba & 255) / 255.0f;
			}
			if (o.altSym == -1) o.altSym = 0;
		}
	{
		// the ball's picture at the port ball's size (the levels are at kWorld of it)
		Matrix &r = objs[ballObj_].rel;
		r.a /= kWorld, r.b /= kWorld, r.c /= kWorld, r.d /= kWorld;
	}
	if (background_) bg_ = DisplayObject::create(lib_, background_);
	for (W2Object &o : objs) refresh(o.idx);
	for (W2Joint &j : joints_) makeJoint(j);
	for (W2Object &o : objs)
		if (o.inHierarchy(this)) startScripts(o.idx);
	camX = objs[ballObj_].bx;
	camY = objs[ballObj_].by;
	ok_ = true;
}

W2Level::~W2Level() {
	world_->SetContactListener(nullptr);
	delete world_;
	for (W2Object &o : objs) delete o.clip;
	delete bg_;
}

// --- bodies and shapes

void W2Level::create(W2Object &o) {
	if (o.created || !o.hasBody) return;
	b2BodyDef bd;
	bd.position.Set(o.bx / kPhys, o.by / kPhys);
	bd.angle = o.bangle * kDeg;
	bd.linearDamping = o.linDrag;
	bd.angularDamping = o.angDrag;
	bd.fixedRotation = (o.constraints & 4) != 0;
	if (o.kinematic) bd.allowSleep = false;
	if (o.idx == ballObj_) {
		// PlayerBox: the port's ball, whatever the Unity one was
		bd.linearDamping = bd.angularDamping = 0;
		bd.fixedRotation = false;
	}
	o.body = world_->CreateBody(&bd);
	o.created = true;
	if (o.idx == ballObj_) {
		b2CircleDef cd;
		cd.radius = 10.5f / kPhys;
		cd.density = 1;
		cd.friction = 0.4f;
		cd.restitution = 0.2f;
		cd.filter.categoryBits = CAT_DYN;
		cd.userData = (void *)(intptr_t)(o.idx + 1);
		o.body->SetBullet(true);
		o.shapes.push_back(o.body->CreateShape(&cd));
		o.body->SetMassFromShapes();
		ball_ = o.body;
	}
}

void W2Level::createShapes(W2Object &o) {
	if (!o.shapes.empty() || o.idx == ballObj_ || o.shapeDefs.empty()) return;
	b2Body *body = o.owner >= 0 ? objs[o.owner].body : nullptr;
	if (o.owner < 0) {
		// a static collider: a body of its own, so that b2MarkInternalEdges joins only the pieces of its own
		// polygon (a rock standing on a platform would otherwise hide the platform's top from the ball)
		if (!o.staticBody) {
			b2BodyDef gd;
			o.staticBody = world_->CreateBody(&gd);
		}
		body = o.staticBody;
	}
	if (!body) return;
	bool kin = o.owner >= 0 && objs[o.owner].kinematic;
	bool stat = o.owner < 0;
	for (W2ShapeDef &d : o.shapeDefs) {
		if (!d.enabled) continue;
		b2ShapeDef *sd;
		b2CircleDef cd;
		b2PolygonDef pd;
		if (d.circle) {
			cd.radius = d.r / kPhys;
			cd.localPosition.Set(d.cx / kPhys, d.cy / kPhys);
			sd = &cd;
		} else {
			int n = std::min((int)d.pts.size() / 2, (int)b2_maxPolygonVertices);
			if (n < 3) continue;
			pd.vertexCount = n;
			for (int k = 0; k < n; k++) pd.vertices[k].Set(d.pts[2 * k] / kPhys, d.pts[2 * k + 1] / kPhys);
			float area = 0;
			for (int k = 0; k < n; k++) {
				const b2Vec2 &a = pd.vertices[k], &b = pd.vertices[(k + 1) % n];
				area += a.x * b.y - b.x * a.y;
			}
			if (fabsf(area) < 1e-6f) continue;
			sd = &pd;
		}
		sd->friction = d.friction;
		sd->restitution = d.restitution;
		sd->density = d.sensor ? 0 : 1;
		sd->isSensor = d.sensor;
		sd->userData = (void *)(intptr_t)(o.idx + 1);
		sd->filter.categoryBits = stat ? CAT_STATIC : kin ? CAT_KIN : CAT_DYN;
		sd->filter.maskBits = (stat || kin) ? CAT_DYN : (CAT_STATIC | CAT_KIN | CAT_DYN);
		if (d.sensor) sd->filter.maskBits = CAT_STATIC | CAT_KIN | CAT_DYN; // triggers see everything that moves
		b2Body *on = stat && d.sensor ? triggers_ : body;
		b2Shape *s = on->CreateShape(sd);
		if (s) o.shapes.push_back(s);
	}
	if (stat) b2MarkInternalEdges(body);
}

void W2Level::destroyShapes(W2Object &o) {
	if (o.idx == ballObj_) return;
	b2Body *body = o.owner >= 0 ? objs[o.owner].body : o.staticBody;
	if (body)
		for (b2Shape *s : o.shapes) s->GetBody()->DestroyShape(s);
	o.shapes.clear();
}

// Rigidbody2D.mass: the Unity mass as the port's (the Unity ball's 1 kg is the port ball's), the shapes' spread kept
static void set_mass(W2Object &o) {
	if (!o.body) return;
	o.body->SetMassFromShapes();
	b2MassData md;
	float target = o.kinematic ? 1000 : o.mass * W2Level::kMass;
	float have = o.body->GetMass();
	md.center = o.body->GetLocalCenter();
	if (have > 0) {
		md.mass = target;
		md.I = o.body->GetInertia() * target / have;
	} else {
		md.center.SetZero();
		md.mass = target;
		md.I = target * 0.05f;
	}
	if (o.constraints & 4) md.I = 0;
	o.body->SetMass(&md);
}

void W2Level::refresh(int i) {
	W2Object &o = objs[i];
	bool on = o.inHierarchy(this);
	if (on) {
		bool made = false;
		if (o.hasBody && !o.created) {
			create(o);
			made = true;
		}
		createShapes(o);
		for (int c : o.children) refresh(c);
		if (made && o.idx != ballObj_) set_mass(o);
	} else {
		for (int c : o.children) refresh(c);
		destroyShapes(o);
		if (o.created && o.body) {
			for (W2Joint &j : joints_)
				if (j.joint && (j.joint->GetBody1() == o.body || j.joint->GetBody2() == o.body)) {
					world_->DestroyJoint(j.joint);
					j.joint = nullptr;
				}
			if (o.body == ball_) ball_ = nullptr;
			world_->DestroyBody(o.body);
			o.body = nullptr;
			o.created = false;
			for (W2Object &k : objs)
				if (k.owner == o.idx) k.shapes.clear();
		}
	}
}

void W2Level::setActive(int i, bool on) {
	if (i < 0 || i >= (int)objs.size()) return;
	bool was = objs[i].inHierarchy(this);
	objs[i].activeSelf = on;
	refresh(i);
	if (on && !was && objs[i].inHierarchy(this)) {
		std::function<void(int)> start = [&](int k) {
			if (!objs[k].inHierarchy(this)) return;
			startScripts(k);
			for (int c : objs[k].children) start(c);
		};
		start(i);
		for (W2Joint &j : joints_)
			if (!j.joint) makeJoint(j);
	}
	orderDirty_ = true;
}

void W2Level::destroy(int i) {
	if (i < 0 || i >= (int)objs.size() || objs[i].destroyed) return;
	objs[i].activeSelf = false;
	refresh(i);
	std::function<void(int)> mark = [&](int k) {
		objs[k].destroyed = true;
		for (int c : objs[k].children) mark(c);
	};
	mark(i);
	orderDirty_ = true;
}

void W2Level::makeJoint(W2Joint &j) {
	if (j.joint || j.a < 0) return;
	W2Object &A = objs[j.a];
	b2Body *a = A.body, *b = j.b >= 0 ? objs[j.b].body : ground_;
	if (!a || !b || !A.inHierarchy(this)) return;
	// the joint's own body is Unity's: the connected one (or the world) is body1
	b2Vec2 pa(j.ax / kPhys, j.ay / kPhys), pc(j.cx / kPhys, j.cy / kPhys);
	if (j.type == "HingeJoint2D") {
		b2RevoluteJointDef d;
		d.body1 = b;
		d.body2 = a;
		d.localAnchor1 = b->GetLocalPoint(pc);
		d.localAnchor2 = a->GetLocalPoint(pa);
		d.referenceAngle = a->GetAngle() - b->GetAngle();
		d.collideConnected = j.collide;
		if (j.extra.size() >= 6) {
			d.enableLimit = j.extra[0] != 0;
			// Unity's hinge angle is the connected body's less the joint's own (a positive motor speed turns the
			// own body clockwise on screen); here, with y down, own less connected turns clockwise as it grows:
			// the same numbers
			d.lowerAngle = j.extra[1] * kDeg;
			d.upperAngle = j.extra[2] * kDeg;
			d.enableMotor = j.extra[3] != 0;
			d.motorSpeed = j.extra[4] * kDeg;
			d.maxMotorTorque = j.extra[5] * kMass * K * K;
		}
		// a plank hinged at its middle on the world (level 4's) has its collider a fraction of a pixel off centre:
		// the hinge would tip it round slowly before the ball touched it. Its weight goes on the hinge, so it stays
		// level until something pushes it, as in the Unity game.
		if (j.b < 0 && (a->GetWorldCenter() - pa).Length() * kPhys < 1) {
			b2MassData md;
			md.mass = a->GetMass();
			md.center = a->GetLocalPoint(pa);
			md.I = a->GetInertia();
			a->SetMass(&md);
		}
		j.joint = world_->CreateJoint(&d);
	} else if (j.type == "SliderJoint2D") {
		// a slider holds its body's angle rigidly in Unity (the trampolines); Box2D 2.0's gives a little, and a ball
		// landing on an end shook the platform: on the world's slider it turns a thousand times harder (not "not at
		// all": the joint's angular part needs a body that can turn, or it divides by zero)
		if (j.b < 0 && a->GetInertia() > 0) {
			b2MassData md;
			md.mass = a->GetMass();
			md.center = a->GetLocalCenter();
			md.I = a->GetInertia() * 1000;
			a->SetMass(&md);
		}
		b2PrismaticJointDef d;
		float ang = j.extra.size() > 0 ? j.extra[0] * kDeg : 0;
		b2Vec2 axis(cosf(ang), -sinf(ang));
		d.Initialize(b, a, pa, axis);
		d.collideConnected = j.collide;
		if (j.extra.size() >= 4) {
			// Unity measures the translation from its own body to the connected one (the reverse of Box2D's body1 to
			// body2, as the hinge's motor): the trampolines' [-1.08, 0] lets them rise 1.08 from where they stand
			d.enableLimit = j.extra[1] != 0;
			d.lowerTranslation = -j.extra[3] / kPhys;
			d.upperTranslation = -j.extra[2] / kPhys;
		}
		j.joint = world_->CreateJoint(&d);
	} else if (j.type == "SpringJoint2D" || j.type == "DistanceJoint2D") {
		b2DistanceJointDef d;
		d.body1 = b;
		d.body2 = a;
		d.localAnchor1 = b->GetLocalPoint(pc);
		d.localAnchor2 = a->GetLocalPoint(pa);
		d.collideConnected = j.collide;
		if (j.type == "SpringJoint2D" && j.extra.size() >= 3) {
			d.length = j.extra[0] * S / kPhys;
			d.dampingRatio = j.extra[1];
			d.frequencyHz = j.extra[2];
		} else if (j.extra.size() >= 1) {
			d.length = j.extra[0] / kPhys;
		}
		if (d.length < 0.01f) d.length = 0.01f;
		j.joint = world_->CreateJoint(&d);
	}
}

// Object.Instantiate(prefab) at (ux, uy), its sprite (and shapes) scaled
int W2Level::instantiate(const std::string &ref, float x, float y, float scale) {
	// "prefab:sharedassets36.assets:6"
	size_t a = ref.find(':'), b = ref.rfind(':');
	if (a == std::string::npos || b == a) return -1;
	std::string file = ref.substr(a + 1, b - a - 1);
	file = file.substr(0, file.find('.'));
	int gid = atoi(ref.c_str() + b + 1);
	std::vector<uint8_t> data;
	std::string path = "rb1w2/prefab_" + file + ".txt";
	// the root's index in the prefab file
	if (!plat::read_file(path, data)) return -1;
	int root = -1;
	{
		std::istringstream in(std::string(data.begin(), data.end()));
		std::string line;
		while (std::getline(in, line)) {
			int g, k;
			if (sscanf(line.c_str(), "ROOT %d %d", &g, &k) == 2 && g == gid) root = k;
		}
	}
	if (root < 0) return -1;
	int base = (int)objs.size();
	std::vector<W2Joint> js;
	int keepBg = background_, keepBall = ballObj_;
	if (!load(path, true, objs, js, base)) return -1;
	background_ = keepBg;
	ballObj_ = keepBall;
	// the other roots of the file stay unused
	for (int k = base; k < (int)objs.size(); k++)
		if (k != base + root && objs[k].parent < 0) objs[k].destroyed = true;
	W2Object &o = objs[base + root];
	o.bx = x * S;
	o.by = -y * S;
	if (scale != 1) {
		o.rel.a *= scale;
		o.rel.b *= scale;
		o.rel.c *= scale;
		o.rel.d *= scale;
		for (W2ShapeDef &d : o.shapeDefs) {
			d.cx *= scale;
			d.cy *= scale;
			d.r *= scale;
			for (float &p : d.pts) p *= scale;
		}
	}
	if (o.sym) {
		o.clip = DisplayObject::create(lib_, o.sym);
		if (o.clip) o.clip->goto_and_stop(1);
	}
	refresh(base + root);
	startScripts(base + root);
	orderDirty_ = true;
	return base + root;
}

// --- Unity-side helpers

float W2Level::ux(const W2Object &o) const {
	const W2Object *b = o.body ? &o : (o.owner >= 0 ? &objs[o.owner] : nullptr);
	if (b && b->body) return b->body->GetPosition().x * kPhys / S;
	return o.worldX;
}

float W2Level::uy(const W2Object &o) const {
	const W2Object *b = o.body ? &o : (o.owner >= 0 ? &objs[o.owner] : nullptr);
	if (b && b->body) return -b->body->GetPosition().y * kPhys / S;
	return o.worldY;
}

void W2Level::setKinVel(W2Object &o, float vx, float vy) {
	if (!o.body) return;
	if (o.kinematic) {
		o.kvx = vx * K;
		o.kvy = -vy * K;
	} else {
		o.body->WakeUp();
		o.body->SetLinearVelocity(b2Vec2(vx * K, -vy * K));
	}
}

void W2Level::addImpulse(W2Object &o, float ix, float iy) {
	if (!o.body || o.kinematic) return;
	o.body->WakeUp();
	o.body->ApplyImpulse(b2Vec2(ix * K * kMass, -iy * K * kMass), o.body->GetWorldCenter());
}

void W2Level::addForce(W2Object &o, float fx, float fy) {
	if (!o.body || o.kinematic) return;
	o.body->WakeUp();
	o.body->ApplyForce(b2Vec2(fx * K * kMass, -fy * K * kMass), o.body->GetWorldCenter());
}

b2Body *W2Level::GetBodyAtPoint(float px, float py) {
	b2Vec2 p(px, py);
	b2AABB aabb;
	aabb.lowerBound.Set(px - 0.001f, py - 0.001f);
	aabb.upperBound.Set(px + 0.001f, py + 0.001f);
	b2Shape *shapes[10];
	int n = world_->Query(aabb, shapes, 10);
	for (int i = 0; i < n; i++) {
		if (shapes[i]->IsSensor() || shapes[i]->GetBody() == ball_) continue;
		if (shapes[i]->TestPoint(shapes[i]->GetBody()->GetXForm(), p)) return shapes[i]->GetBody();
	}
	return nullptr;
}

// --- contacts

static int owner_of(b2Shape *s) { return (int)(intptr_t)s->GetUserData() - 1; }

void W2Level::Add(const b2ContactPoint *p) {
	int a = owner_of(p->shape1), b = owner_of(p->shape2);
	bool sensor = p->shape1->IsSensor() || p->shape2->IsSensor();
	if (!sensor) {
		if (p->shape1->GetBody() == ball_) playerContactBodies.push_back(p->shape2->GetBody());
		if (p->shape2->GetBody() == ball_) playerContactBodies.push_back(p->shape1->GetBody());
	}
	if (a < 0 || b < 0) return;
	// a sensor first
	if (p->shape2->IsSensor() && !p->shape1->IsSensor()) std::swap(a, b);
	auto key = std::make_pair(a, b);
	if (touching_[key]++ == 0) hits_.push_back({a, b, sensor});
}

void W2Level::Remove(const b2ContactPoint *p) {
	int a = owner_of(p->shape1), b = owner_of(p->shape2);
	bool sensor = p->shape1->IsSensor() || p->shape2->IsSensor();
	if (!sensor) {
		// MyContactListener.Remove: the first entry goes (the original's splice), as World 1
		if ((p->shape1->GetBody() == ball_ || p->shape2->GetBody() == ball_) && !playerContactBodies.empty())
			playerContactBodies.erase(playerContactBodies.begin());
	}
	if (a < 0 || b < 0) return;
	if (p->shape2->IsSensor() && !p->shape1->IsSensor()) std::swap(a, b);
	auto it = touching_.find(std::make_pair(a, b));
	if (it != touching_.end() && --it->second <= 0) touching_.erase(it);
}

void W2Level::Result(const b2ContactResult *p) {
	if (!soundIs || !ball_) return;
	if ((p->shape1->GetBody() == ball_ || p->shape2->GetBody() == ball_) && p->normalImpulse > 2 && !ballDownChannel_)
		ballDownChannel_.play(snd.ballDown, 0.6f);
}

// --- scripts

void W2Level::startScripts(int i) {
	W2Object &o = objs[i];
	for (W2Script &s : o.scripts) {
		if (s.started) continue;
		s.started = true;
		if (s.type == "MovePlatHoriz" || s.type == "Sawblade") {
			s.speed = s.f("speed");
			setKinVel(o, s.speed, 0);
		} else if (s.type == "MovePlatVert") {
			s.speed = s.f("speed");
			setKinVel(o, 0, s.speed);
		} else if (s.type == "RotateSteelBall") {
			float w = -s.f("angularVel") * kDeg;
			if (o.kinematic) o.kw = w;
			else if (o.body) o.body->SetAngularVelocity(w);
		} else if (s.type == "SawBladePlat") {
			s.speed = s.f("speed");
		} else if (s.type == "RockGenerator") {
			s.timer = 0; // InvokeRepeating("Spawn", 0, 0.75)
		} else if (s.type == "AngrySteelBallSpawner") {
			s.timer = 1; // InvokeRepeating("AngrySteelBall", 1, 1.5)
		} else if (s.type == "DieBall") {
			s.timer = 2;
		}
	}
}

void W2Level::runScripts(float dt) {
	int n = (int)objs.size(); // spawned objects run from the next frame
	for (int i = 0; i < n; i++) {
		W2Object &o = objs[i];
		if (o.destroyed || !o.inHierarchy(this)) continue;
		for (size_t k = 0; k < o.scripts.size(); k++) {
			W2Script &s = objs[i].scripts[k];
			W2Object &me = objs[i];
			if (s.type == "MovePlatHoriz" || s.type == "Sawblade") {
				float lx = ux(me) - me.parentX, v = me.kvx / K;
				if (lx >= s.f("endX") && v > 0) s.speed = -s.speed, setKinVel(me, s.speed, 0);
				else if (lx <= s.f("startX") && v < 0) s.speed = -s.speed, setKinVel(me, s.speed, 0);
				if (s.type == "Sawblade") me.kw = (me.kvx < 0 ? -5 : 5) * 50 * kDeg; // transform.Rotate(0, 0, +-5) at 50 Hz
			} else if (s.type == "MovePlatVert") {
				float ly = uy(me) - me.parentY, v = -me.kvy / K;
				if (ly >= s.f("endY") && v > 0) s.speed = -s.speed, setKinVel(me, 0, s.speed);
				else if (ly <= s.f("startY") && v < 0) s.speed = -s.speed, setKinVel(me, 0, s.speed);
			} else if (s.type == "SawBladePlat") {
				// it moves velX a FixedUpdate (50 a second) along its parent (level 11's moving platform: its
				// localPosition is from where the platform is now); at an end, back to the end and the other way
				float px = me.parentX, pvx = 0, pvy = 0;
				if (me.parent >= 0 && objs[me.parent].body) {
					W2Object &P = objs[me.parent];
					px = ux(P);
					pvx = P.kinematic ? P.kvx : P.body->GetLinearVelocity().x;
					pvy = P.kinematic ? P.kvy : P.body->GetLinearVelocity().y;
				}
				float lx = ux(me) - px;
				if (lx >= s.f("endX") && s.speed > 0) {
					s.speed = -s.speed;
					me.bx = (s.f("endX") + px) * S;
				} else if (lx <= s.f("startX") && s.speed < 0) {
					s.speed = -s.speed;
					me.bx = (s.f("startX") + px) * S;
				}
				if (me.body) me.body->SetXForm(b2Vec2(me.bx / kPhys, me.body->GetPosition().y), me.body->GetAngle());
				me.kvx = s.speed * 50 * K + pvx;
				me.kvy = pvy;
			} else if (s.type == "RollingBallWrap") {
				float v = s.f("angVel");
				setKinVel(me, v, 0);
				float x = ux(me);
				float to = x > s.f("endX") ? s.f("startX") : x < s.f("startX") ? s.f("endX") : x;
				if (to != x && me.body) {
					// a kinematic body is where bx says after the step: the wrap goes there too, or it is undone
					if (me.kinematic) me.bx = to * S;
					me.body->SetXForm(b2Vec2(to * K, me.body->GetPosition().y), me.body->GetAngle());
				}
			} else if (s.type == "RockGenerator") {
				s.timer -= dt;
				if (s.timer <= 0) {
					s.timer += 0.75f;
					float px = ux(me), py = uy(me);
					float x = frand(px - s.vx("rangeLow"), px + s.vx("rangeHi")), y = frand(py - s.vy("rangeLow"), py + s.vy("rangeHi"));
					float sc = frand(0.5f, 1);
					std::string pref = s.args["rock"];
					float fx = s.vx("force"), fy = s.vy("force");
					int r = instantiate(pref, x, y, sc);
					if (r >= 0) addImpulse(objs[r], fx, fy);
				}
			} else if (s.type == "AngrySteelBallSpawner") {
				s.timer -= dt;
				if (s.timer <= 0) {
					s.timer += 1.5f;
					std::string pref = s.args["angrySteelBall"];
					int r = instantiate(pref, ux(objs[i]), uy(objs[i]), 1);
					if (r >= 0) addImpulse(objs[r], 0, -500 * 0.02f); // AddForce(0, -500) for one 50 Hz step
				}
			} else if (s.type == "DieBall") {
				s.timer -= dt;
				if (s.timer <= 0) destroy(i);
			}
		}
		// Rock.Update: a rock at rest goes
		if (objs[i].tag == "Rock" && objs[i].body && objs[i].body->IsSleeping()) destroy(i);
	}
	// JumpPlatform: its push up for 10 FixedUpdates (a fifth of a second)
	for (auto &jf : jumpForces_) {
		if (jf.second <= 0) continue;
		jf.second--;
		addForce(objs[jf.first], 0, 100);
	}
}

void W2Level::onTriggerEnter(int self, int other) {
	W2Object &o = objs[self];
	if (o.triggerOff) return;
	bool ball = other == ballObj_;
	if (self == ballObj_) {
		// RedBallController.OnTriggerEnter2D
		if (objs[other].tag == "Spikes" || objs[other].tag == "Toxic") redBallDie = true;
		return;
	}
	for (W2Script &s : o.scripts) {
		if (s.type == "CheckPoint" && ball) {
			for (b2Shape *sh : o.shapes) (void)sh;
			o.triggerOff = true; // collider.enabled = false
			if (o.clip) o.clip->play();
			int num = atoi(o.name.c_str() + 10);
			if (num > highestCheckpointReached) highestCheckpointReached = num;
			if (soundIs) audio::play(snd.checkBox, 1);
		} else if (s.type == "FlagWorld2" && ball && !levelCompleted) {
			if (soundIs) audio::play(snd.level, 1);
			o.triggerOff = true; // collider.enabled = false
			if (o.clip) o.clip->play();
			levelCompleted = true;
			highestCheckpointReached = 1;
			winFrames_ = 62; // Invoke("NextLevel", 2)
			OutControl();
			if (ball_) {
				ball_->m_linearDamping = 3; // PlayerWin, as World 1
				ball_->m_angularDamping = 3;
			}
		} else if ((s.type == "Destroyer" || s.type == "WallCreator") && ball) {
			if (soundIs) audio::play(snd.checkBox, 1);
			if (s.type == "Destroyer") destroy(s.ref("objectToDestroy"));
			else setActive(s.ref("wall"), true);
			o.triggerOff = true; // collider.enabled = false
			int alt = (int)s.f("alt");
			if (alt && o.clip) {
				delete o.clip;
				o.clip = DisplayObject::create(lib_, alt);
			}
		} else if (s.type == "ActivateRockGen" && ball) {
			setActive(s.ref("rockController"), true);
			destroy(self);
		} else if (s.type == "LOLActivate" && ball) {
			for (W2Object &t : objs)
				if (t.name == "LOLTextMesh") t.rendererOn = true;
			destroy(self);
		} else if ((s.type == "HappyBall" || s.type == "HappyBox") && objs[other].tag == "GateSwitcher") {
			bool box = s.type == "HappyBall";
			setActive(s.ref("BoxGate"), box);
			setActive(s.ref("BallGate"), !box);
		} else if (s.type == "RockDestroyer" && objs[other].tag == "Rock") {
			destroy(other);
		} else if (s.type == "AngrySteelBallDestroyer" && objs[other].tag == "AngrySteelBall") {
			destroy(other);
		}
	}
}

void W2Level::onCollisionEnter(int self, int other) {
	if (self == ballObj_) {
		// RedBallController.OnCollisionEnter2D: the object hit, or the rigidbody it's on
		const W2Object &h = objs[other];
		const W2Object *hb = h.owner >= 0 ? &objs[h.owner] : nullptr;
		if (h.tag == "Spikes" || h.tag == "AngryRedBall" || (hb && (hb->tag == "Spikes" || hb->tag == "AngryRedBall"))) redBallDie = true;
		return;
	}
	for (W2Script &s : objs[self].scripts)
		if (s.type == "JumpPlatform" && other == ballObj_) {
			bool busy = false;
			for (auto &jf : jumpForces_)
				if (jf.first == self && jf.second > 0) busy = true;
			if (!busy) {
				if (soundIs) audio::play(snd.jumpPlatform, 1);
				bool found = false;
				for (auto &jf : jumpForces_)
					if (jf.first == self) jf.second = 6, found = true;
				if (!found) jumpForces_.push_back({self, 6});
				// In Unity the ball rides the platform up its 1.08 and leaves the top at 7.8 units/s (10 FixedUpdates
				// of 100 on the two bodies, then gravity): 3.1 above the top. Box2D 2.0 at 30 steps a second lets a
				// ball coming fast off a slope (level 6) roll off the edge before the platform has risen, and it
				// barely left the ground: a ball landing on top is sent to that same height, whatever its speed
				if (ball_ && objs[self].body && uy(objs[ballObj_]) > uy(objs[self])) {
					const float h = 7.8f * 7.8f / (2 * 9.81f) + 1.08f; // Unity units, from where the ball is hit
					float up = sqrtf(2 * 10 * h * K);                   // World 1's gravity, 10 m/s²
					b2Vec2 v = ball_->GetLinearVelocity();
					if (v.y > -up) ball_->SetLinearVelocity(b2Vec2(v.x, -up));
				}
			}
		}
}

// --- the frame

void W2Level::KeyDown(int key) {
	if (!controlled) return;
	bool *flag = key == KEY_LEFT ? &Left : key == KEY_RIGHT ? &Right : &Up;
	bool *pulse = key == KEY_LEFT ? &aVariable : key == KEY_RIGHT ? &dVariable : &wVariable;
	if (!*flag) *pulse = true;
	*flag = true;
}

void W2Level::KeyUp(int key) {
	if (!controlled) return;
	if (key == KEY_LEFT) Left = false;
	if (key == KEY_RIGHT) Right = false;
	if (key == KEY_UP) Up = false;
}

void W2Level::OutControl() {
	controlled = false;
	Left = Right = Up = false;
}

void W2Level::SetControl() {
	controlled = true;
	Left = Right = Up = false;
}

void W2Level::killBall() {
	// LevelController.Update: the ball bursts into 8 DieBalls, and the level starts again 2 s later. The pieces
	// fly as World 1's (Level.PlayerDie): a third of the ball's speed and 7 m/s outwards.
	W2Object &b = objs[ballObj_];
	float x = ux(b), y = uy(b);
	b2Vec2 v = ball_ ? ball_->GetLinearVelocity() : b2Vec2(0, 0);
	destroy(ballObj_);
	ball_ = nullptr;
	if (soundIs) audio::play(snd.ballDie, 0.4f);
	// World 1's pieces: its PlayerDiePart (the ball's size is World 1's, the level's is kWorld of it), each a few
	// pixels off the ball's centre
	for (int i = 0; i < 8; i++) {
		float jx = (-4 + 5 * frand(0, 1) - 5 * frand(0, 1)) * kWorld / S, jy = (-4 + 5 * frand(0, 1) - 5 * frand(0, 1)) * kWorld / S;
		int k = instantiate("prefab:sharedassets6.assets:9", x + jx, y - jy, 1 / kWorld);
		if (k < 0) break;
		W2Script s;
		s.type = "DieBall";
		s.timer = 2;
		s.started = true;
		objs[k].scripts.push_back(s);
		if (b2Body *pb = objs[k].body) {
			float a = i * 2 * 3.14159265f / 8;
			pb->SetLinearVelocity(b2Vec2(v.x / 3 + 7 * cosf(a), v.y / 3 + 7 * sinf(a)));
		}
	}
	restartFrames_ = 62;
	OutControl();
}

void W2Level::Update() {
	// kinematic bodies: their velocity for the step (dynamic bodies Box2D 2.0 has none of)
	for (W2Object &o : objs)
		if (o.kinematic && o.body) {
			o.body->WakeUp();
			o.body->SetLinearVelocity(b2Vec2(o.kvx, o.kvy));
			o.body->SetAngularVelocity(o.kw);
		}
	for (W2Object &o : objs)
		if (o.body && !o.kinematic && o.gravityScale != 1 && o.idx != ballObj_)
			o.body->ApplyForce(b2Vec2(0, o.body->GetMass() * 10 * (o.gravityScale - 1)), o.body->GetWorldCenter());
	hits_.clear();
	world_->Step(kStep, kIterations, kIterations);
	// kinematic bodies go exactly where their velocity takes them, whatever pushed them in the step
	for (W2Object &o : objs)
		if (o.kinematic && o.body) {
			o.bx += o.kvx * kStep * kPhys;
			o.by += o.kvy * kStep * kPhys;
			o.bangle += o.kw * kStep / kDeg;
			o.body->SetXForm(b2Vec2(o.bx / kPhys, o.by / kPhys), o.bangle * kDeg);
			o.body->SetLinearVelocity(b2Vec2(o.kvx, o.kvy));
			o.body->SetAngularVelocity(o.kw);
		}
	// a kinematic child that moves by none of its own goes where its parent's body takes it, as a Unity transform's
	// child does (level 7's spikes on the turning balls)
	for (W2Object &o : objs) {
		if (!o.kinematic || !o.body) continue;
		if (o.follow == -2) {
			o.follow = -1;
			if (o.scripts.empty())
				for (int p = o.parent; p >= 0; p = objs[p].parent)
					if (objs[p].body) {
						o.follow = p;
						const b2XForm &px = objs[p].body->GetXForm();
						o.followP = b2MulT(px, o.body->GetPosition());
						o.followA = o.body->GetAngle() - objs[p].body->GetAngle();
						break;
					}
		}
		if (o.follow < 0) continue;
		W2Object &P = objs[o.follow];
		if (P.destroyed || !P.body) continue;
		b2Vec2 at = b2Mul(P.body->GetXForm(), o.followP);
		float ang = P.body->GetAngle() + o.followA;
		o.bx = at.x * kPhys;
		o.by = at.y * kPhys;
		o.bangle = ang / kDeg;
		o.body->SetXForm(at, ang);
		float w = P.body->GetAngularVelocity();
		b2Vec2 r = at - P.body->GetWorldCenter();
		o.kvx = P.body->GetLinearVelocity().x - w * r.y;
		o.kvy = P.body->GetLinearVelocity().y + w * r.x;
		o.kw = w;
		o.body->SetLinearVelocity(b2Vec2(o.kvx, o.kvy));
		o.body->SetAngularVelocity(w);
	}
	// OnTriggerEnter2D / OnCollisionEnter2D, both ways
	std::vector<Hit> hits = hits_;
	for (const Hit &h : hits) {
		if (h.a >= (int)objs.size() || h.b >= (int)objs.size()) continue;
		if (objs[h.a].destroyed || objs[h.b].destroyed) continue;
		if (h.sensor) {
			onTriggerEnter(h.a, h.b);
			if (!objs[h.b].destroyed) onTriggerEnter(h.b, h.a);
		} else {
			onCollisionEnter(h.a, h.b);
			onCollisionEnter(h.b, h.a);
		}
	}
	runScripts(kStep);

	// the ball: Level.as's controls (World 1's)
	if (ball_ && !redBallDied) {
		b2Body *pb = ball_;
		b2Vec2 pp = pb->GetPosition();
		bool g0 = GetBodyAtPoint(pp.x, pp.y + 0.4f) != nullptr;
		bool g1 = GetBodyAtPoint(pp.x - 0.2f, pp.y + 0.38f) != nullptr;
		bool g2 = GetBodyAtPoint(pp.x + 0.2f, pp.y + 0.38f) != nullptr;
		b2Vec2 v = pb->GetLinearVelocity();
		if (Left || aVariable) {
			pb->WakeUp();
			if (g0 || g1 || g2) {
				if (pb->m_linearVelocity.x > -5) pb->SetLinearVelocity(b2Vec2(v.x - 0.5f, v.y));
			} else if (pb->m_linearVelocity.x > -2.5f)
				pb->SetLinearVelocity(b2Vec2(v.x - 0.25f, v.y));
		}
		v = pb->GetLinearVelocity();
		if (Right || dVariable) {
			pb->WakeUp();
			if (g0 || g1 || g2) {
				if (pb->m_linearVelocity.x < 5) pb->SetLinearVelocity(b2Vec2(v.x + 0.5f, v.y));
			} else if (pb->m_linearVelocity.x < 2.5f)
				pb->SetLinearVelocity(b2Vec2(v.x + 0.25f, v.y));
		}
		if (Up || wVariable) {
			pb->WakeUp();
			if (!playerContactBodies.empty() && (g0 || g1 || g2)) {
				pb->ApplyForce(b2Vec2(0, -65), pb->GetWorldCenter());
				if (soundIs && !jumpChannel_) jumpChannel_.play(snd.ballJump);
			} else if (pb->m_linearVelocity.y < 0)
				pb->ApplyForce(b2Vec2(0, -1), pb->GetWorldCenter());
		}
		// RedBallController: below y = -7 the ball is lost
		if (uy(objs[ballObj_]) < -7) redBallDie = true;
		// World 1's camera (Level.Update): a fifth of the way to the ball each frame (Tweener's easeOutExpo)
		const float k = 1 - powf(2, -10.0f / 31);
		camX += (pp.x * kPhys - camX) * k;
		camY += (pp.y * kPhys - camY) * k;
	}
	aVariable = dVariable = wVariable = false;
	if (redBallDie && !redBallDied && !levelCompleted) {
		redBallDied = true;
		killBall();
	}
	redBallDie = false;
	if (restartFrames_ > 0 && --restartFrames_ == 0) loseDone_ = true;
	if (winFrames_ > 0 && --winFrames_ == 0) winDone_ = true;
	// the animations that play once stop on their last frame
	for (W2Object &o : objs)
		if (o.clip && !o.destroyed) o.clip->advance();
	for (W2Object &o : objs)
		if (o.clip && !o.autoPlay && o.clip->is_playing() && o.clip->current_frame() >= o.clip->total_frames()) o.clip->stop();
}

// --- drawing

// the levels' titles ("Level 1: Fly Red Ball"), in the language chosen
std::string W2Level::title(int id) {
	static const char *t[16][3] = {
		{"Voe, Red Ball", "Fly Red Ball", "Vuela, Red Ball"},
		{"Plataformas \xC3\xA0 vontade", "Platforms Galore", "Plataformas a montones"},
		{"Espinhos balan\xC3\xA7" "antes", "Swinging Spikes", "P\xC3\xBAas oscilantes"},
		{"As tr\xC3\xAAs serras", "The Three Saw Blades", "Las tres sierras"},
		{"Rei da colina", "King of the Hill", "Rey de la colina"},
		{"Explorando cavernas", "Spelunkin", "Explorando cuevas"},
		{"Balan\xC3\xA7os", "Swings", "Columpios"},
		{"Quebra-cabe\xC3\xA7" "a", "Puzzling", "Rompecabezas"},
		{"Habilidade", "Skills", "Habilidad"},
		{"Tudo para cima", "It's All Up", "Todo hacia arriba"},
		{"Dois caminhos", "Two Paths", "Dos caminos"},
		{"Abrindo caminho", "Break Through", "Abriendo paso"},
		{"Pedras voadoras", "Flying Rocks", "Rocas voladoras"},
		{"Parece paraquedismo", "It's Like Sky Diving", "Como un paracaidismo"},
		{"Tudo ladeira abaixo", "It's All Downhill", "Todo cuesta abajo"},
		{"C\xC3\xADrculos", "Circles", "C\xC3\xADrculos"},
	};
	if (id < 1 || id > 16) return "";
	return T(t[id - 1][0], t[id - 1][1], t[id - 1][2]);
}

void W2Level::syncClip(W2Object &o) {
	if (!o.clip) return;
	Matrix m = o.rel;
	const W2Object *b = o.body ? &o : (o.owner >= 0 ? &objs[o.owner] : nullptr);
	if (b && b->body) {
		b2Vec2 p = b->body->GetPosition();
		float a = b->body->GetAngle(), c = cosf(a), s = sinf(a);
		Matrix bm;
		bm.a = c;
		bm.b = s;
		bm.c = -s;
		bm.d = c;
		bm.tx = p.x * kPhys;
		bm.ty = p.y * kPhys;
		m = bm * o.rel;
	}
	o.clip->set_matrix(m);
}

void W2Level::render_background() const {
	if (!bg_) return;
	Rect r = bg_->local_bounds();
	if (r.x1 <= r.x0 || r.y1 <= r.y0) return;
	Matrix m;
	m.a = 1280 / (r.x1 - r.x0);
	m.d = 720 / (r.y1 - r.y0);
	m.tx = -r.x0 * m.a;
	m.ty = -r.y0 * m.d;
	bg_->render(m, 1, nullptr);
}

void W2Level::render(const Matrix &screen) const {
	(void)screen;
	W2Level *self = const_cast<W2Level *>(this);
	if (orderDirty_) {
		self->drawOrder_.clear();
		for (const W2Object &o : objs)
			if (o.sym && o.sym == background_ && o.name == "Background") continue; // the sky: its own camera's, behind
			else if (o.clip || o.hasText || o.lineWidth > 0) self->drawOrder_.push_back(o.idx);
		std::stable_sort(self->drawOrder_.begin(), self->drawOrder_.end(), [&](int a, int b) {
			if (objs[a].order != objs[b].order) return objs[a].order < objs[b].order;
			return objs[a].z > objs[b].z; // further from the camera first
		});
		self->orderDirty_ = false;
	}
	float k = kScreenPerUnit; // World 1's scale
	Matrix view;
	view.a = view.d = k;
	view.tx = 640 - camX * k;
	view.ty = 360 - camY * k;
	LineLayer lines;
	for (int i : drawOrder_) {
		W2Object &o = self->objs[i];
		if (o.destroyed || !o.inHierarchy(this) || !o.rendererOn) continue;
		if (o.lineWidth > 0 && o.linePts.size() >= 4) {
			// a rope in its body's frame (level 7's platforms, 8's steel ball, 9's wooden balls)
			const W2Object &b = o.lineOwner >= 0 ? objs[o.lineOwner] : o;
			float c = 1, sn = 0, tx = 0, ty = 0;
			if (b.body) {
				b2Vec2 p = b.body->GetPosition();
				float a = b.body->GetAngle();
				c = cosf(a), sn = sinf(a), tx = p.x * kPhys, ty = p.y * kPhys;
			}
			lines.lines.clear();
			for (size_t k = 0; k + 3 < o.linePts.size(); k += 2) {
				float x0 = o.linePts[k], y0 = o.linePts[k + 1], x1 = o.linePts[k + 2], y1 = o.linePts[k + 3];
				lines.lines.push_back({c * x0 - sn * y0 + tx, sn * x0 + c * y0 + ty, c * x1 - sn * y1 + tx, sn * x1 + c * y1 + ty,
				                       o.lineRgb, o.lineWidth});
			}
			lines.render(view, 1, nullptr);
		} else if (o.lineWidth > 0) {
			// Star: from the object to linePos
			for (const W2Script &s : o.scripts)
				if (s.type == "Star") {
					lines.lines.clear();
					lines.lines.push_back({ux(o) * S, -uy(o) * S, s.vx("linePos") * S, -s.vy("linePos") * S, 0x202020, o.lineWidth});
					lines.render(view, 1, nullptr);
				}
		}
		if (o.clip) {
			self->syncClip(o);
			o.clip->render(view, 1, nullptr);
		}
		if (o.hasText) {
			float sx = view.a * o.textX + view.tx, sy = view.d * o.textY + view.ty;
			std::string t = o.text;
			if (t.compare(0, 6, "Level ") == 0) {
				int n = atoi(t.c_str() + 6);
				char buf[32];
				snprintf(buf, sizeof buf, "%s %d: ", T("Fase", "Level", "Nivel"), n);
				t = buf + title(n);
			}
			float size = o.textSize * k * 1.35f;
			uint32_t argb = 0xFF000000 | (o.textRgba >> 8);
			ui::font.draw(t, sx, sy - size * 0.55f, size, argb, 1);
		}
	}
}

} // namespace rb1
