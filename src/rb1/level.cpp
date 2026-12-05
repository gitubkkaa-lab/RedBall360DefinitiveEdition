// Port of Levels/Level.as, PlayerBox.as, MyContactListener.as and ClockDisp.as.
#include "level.h"
#include "../engine/settings.h"
#include <vector>
#include "../engine/audio.h"
#include "../engine/platform.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace rb1 {

Sounds snd;
bool soundIs = true;
ClockDisp clockDisp;
int Level::lastCheckNum = 0;
bool Level::beginFlag = false;

static const float kStageW = 550, kStageH = 400; // Game.stageWidth, Game.stageHeight

static float frand() { return rand() / (float)RAND_MAX; }

// --- SoundChannel

Channel::operator bool() const { return id && audio::playing(id); }
void Channel::play(int sound, float volume, int loops) { id = audio::play(sound, volume, loops); }
void Channel::volume(float v) { audio::set_volume(id, v); }

void Channel::stop() {
	audio::stop(id);
	id = 0;
}

// --- ClockDisp

void ClockDisp::Update() {
	if (!m_pause) ++frames;
	if (m_freeze == 0) text = T("Tempo: ", "Time: ", "Tiempo: ") + cvt(frames);
	else {
		--m_freeze;
		if (m_freeze == 0 && level) level->OnCounter();
	}
	if (m_deathDelay > 0) {
		--m_deathDelay;
		if (m_deathDelay == 0 && level) level->OnDeathCounter();
	}
}

void ClockDisp::reset() {
	frames = 0;
	m_freeze = 0;
	m_deathDelay = 0;
	m_pause = true;
	text = T("Tempo: ", "Time: ", "Tiempo: ") + cvt(frames);
}

std::string ClockDisp::cvt(int f) {
	if (f <= 0) return "00:00.000";
	const int rate = 31;
	char buf[32];
	int m = f / (60 * rate);
	f %= 60 * rate;
	int s = f / rate;
	f %= rate;
	int ms = (int)((f / (double)rate) * 1000 + 0.5);
	if (ms > 999) ms = 999;
	snprintf(buf, sizeof buf, "%02d:%02d.%03d", m, s, ms);
	return buf;
}

// --- MyContactListener

bool MyContactListener::has(b2Body *b) const {
	return b && std::find(playerContactBodies.begin(), playerContactBodies.end(), b) != playerContactBodies.end();
}

void MyContactListener::Add(const b2ContactPoint *p) {
	b2Body *b1 = p->shape1->GetBody(), *b2 = p->shape2->GetBody();
	if (player && b1->GetUserData() == player) playerContactBodies.push_back(b2);
	if (player && b2->GetUserData() == player) playerContactBodies.push_back(b1);
}

void MyContactListener::Remove(const b2ContactPoint *p) {
	b2Body *b1 = p->shape1->GetBody(), *b2 = p->shape2->GetBody();
	// The original calls playerContactBodies.splice(body, 1): the body converts to index 0, so it
	// takes out the first entry, not the body. Kept, as the levels were tuned with it.
	if (player && b1->GetUserData() == player && has(b2) && !playerContactBodies.empty())
		playerContactBodies.erase(playerContactBodies.begin());
	if (player && b2->GetUserData() == player && has(b1) && !playerContactBodies.empty())
		playerContactBodies.erase(playerContactBodies.begin());
}

void MyContactListener::Result(const b2ContactResult *p) {
	b2Body *b1 = p->shape1->GetBody(), *b2 = p->shape2->GetBody();
	if (soundIs && player && (b1->GetUserData() == player || b2->GetUserData() == player)) {
		if (p->normalImpulse > 2 && !ballDownSoundChannel) ballDownSoundChannel.play(snd.ballDown, 0.6f);
	}
}

// --- PlayerBox

PlayerBox::PlayerBox(Level *level, float px, float py) : level_(level) {
	Library *lib = level->m_sprite->library();
	clip = DisplayObject::create_class(lib, "PlayerBox");
	clip->set_x(px);
	clip->set_y(py);
	level->m_sprite->set_x(-px + kStageW / 2);
	level->m_sprite->set_y(-py + kStageH / 2);
	float width = clip->width();
	b2CircleDef cd;
	cd.radius = width / Level::m_physScale / 2;
	cd.localPosition.Set(0, 0);
	cd.density = 1;
	cd.friction = 0.4f;
	cd.restitution = 0.2f;
	b2BodyDef bd;
	bd.position.Set(px / Level::m_physScale, py / Level::m_physScale);
	bd.userData = clip;
	body = level->m_world->CreateBody(&bd);
	body->SetBullet(true);
	body->CreateShape(&cd);
	body->SetMassFromShapes();
	level->m_sprite->add_child(clip);
	float r = width / 2, step = 2 * 3.14159265f / 16;
	for (int i = 0; i < 16; i++) {
		testPoints[i][0] = r * cosf(step * i);
		testPoints[i][1] = r * sinf(step * i);
	}
}

bool PlayerBox::HitTestObjectControlPoints(DisplayObject *o) const {
	if (!clip) return false;
	for (int i = 0; i < 16; i++) {
		float gx, gy;
		clip->local_to_global(testPoints[i][0], testPoints[i][1], gx, gy);
		if (o->hit_test_point(gx, gy, true)) return true;
	}
	return false;
}

void PlayerBox::Kill() {
	if (live) {
		last_x = clip->x();
		last_y = clip->y();
		level_->m_world->DestroyBody(body);
		body = nullptr;
		level_->myContactListener->player = nullptr;
		level_->m_sprite->remove_child(clip);
		clip = nullptr;
		live = false;
	}
}

// --- Level

Level::Level(Library *lib, const char *cls, int id_) : id(id_) {
	m_sprite = DisplayObject::create_class(lib, cls);
	b2AABB aabb;
	aabb.lowerBound.Set(-1000, -1000);
	aabb.upperBound.Set(1000, 1000);
	m_world = new b2World(aabb, b2Vec2(0, 10), true);
	b2_flashPrismatic = false;   // (Red Ball 2 turns it on for its own levels; Red Ball 1 keeps the joints it always had)
	m_ground = m_world->GetGroundBody();
	myContactListener = new MyContactListener();
	m_world->SetContactListener(myContactListener);
	backGround = child("backGroundMC");
	if (backGround) {
		backGroundStartX = backGround->x();
		backGroundStartY = backGround->y();
	}
	levelAim = child("levelAim");
	if (levelAim) levelAim->stop();
	m_joint = new LineLayer();
	m_sprite->add_child(m_joint);
	SetControl();
	isEnd = false;
	for (int i = 0; i < 5; i++) {
		DisplayObject *cp = child("checkPoint" + std::to_string(i));
		if (!cp) break;
		checkPoints.push_back(cp);
		cp->stop();
		if (lastCheckNum > i) cp->goto_and_stop(5);
	}
	if (lastCheckNum >= (int)checkPoints.size()) lastCheckNum = 0;
	playerStartX = checkPoints[lastCheckNum]->x();
	playerStartY = checkPoints[lastCheckNum]->y();
	playerBox = new PlayerBox(this, playerStartX, playerStartY);
	myContactListener->player = playerBox->clip;
	clockDisp.level = this;
}

Level::~Level() {
	if (clockDisp.level == this) clockDisp.level = nullptr;
	delete playerBox;
	m_world->SetContactListener(nullptr);
	delete m_world;
	delete myContactListener;
	delete m_sprite;
}

DisplayObject *Level::child(const std::string &name) const { return m_sprite->child(name); }

DisplayObject *Level::C(const std::string &name) {
	DisplayObject *o = m_sprite->child(name);
	if (o) return o;
	plat::log("rb1: level %d has no clip %s", id, name.c_str());
	dummy_.visible = false;
	return &dummy_;
}

void Level::KeyDown(int key) {
	if (!controlled) return;
	bool *flag = key == KEY_LEFT ? &Left : key == KEY_RIGHT ? &Right : &Up;
	bool *pulse = key == KEY_LEFT ? &aVariable : key == KEY_RIGHT ? &dVariable : &wVariable;
	if (!*flag) *pulse = true;
	*flag = true;
	if (beginFlag) {
		clockDisp.unpause();
		beginFlag = false;
	}
}

void Level::KeyUp(int key) {
	if (!controlled) return;
	if (key == KEY_LEFT) Left = false;
	if (key == KEY_RIGHT) Right = false;
	if (key == KEY_UP) Up = false;
}

b2Body *Level::GetBodyAtPoint(float px, float py, bool includeStatic) {
	b2Vec2 p(px, py);
	b2AABB aabb;
	aabb.lowerBound.Set(px - 0.001f, py - 0.001f);
	aabb.upperBound.Set(px + 0.001f, py + 0.001f);
	b2Shape *shapes[10];
	int n = m_world->Query(aabb, shapes, 10);
	for (int i = 0; i < n; i++) {
		if (!shapes[i]->GetBody()->IsStatic() || includeStatic) {
			if (shapes[i]->TestPoint(shapes[i]->GetBody()->GetXForm(), p)) return shapes[i]->GetBody();
		}
	}
	return nullptr;
}

void Level::DestroyBody(b2Body *b) {
	if (b) {
		DisplayObject *o = (DisplayObject *)b->GetUserData();
		if (o && o->parent) o->parent->remove_child(o);
		m_world->DestroyBody(b);
	}
}

void Level::PlayerDie() {
	if (!isDying) {
		isDying = true;
		dieListening = true;
		clockDisp.DeathDelay(deathDelayFrames);
	}
	OutControl();
	b2Vec2 v = playerBox->body ? playerBox->body->GetLinearVelocity() : b2Vec2(0, 0);
	for (int i = 0; i < 8; i++) {
		DisplayObject *part = DisplayObject::create_class(m_sprite->library(), "PlayerDiePart");
		if (!part) break;
		part->set_x(playerBox->x() - 4 + 5 * frand() - 5 * frand());
		part->set_y(playerBox->y() - 4 + 5 * frand() - 5 * frand());
		part->name = "playerDiePart" + std::to_string(i);
		m_sprite->add_child(part);
		b2Body *b = CreateBody(part->name, "Circle", defaultDensity, defaultFriction, 0, "[8]");
		b->SetLinearVelocity(b2Vec2(v.x / 3 + 7 * cosf(i * 2 * 3.14159265f / 8), v.y / 3 + 7 * sinf(i * 2 * 3.14159265f / 8)));
	}
	playerBox->Kill();
	if (soundIs && !ballDieSoundChannel) ballDieSoundChannel.play(snd.ballDie, 0.4f);
}

void Level::PlayerWin() {
	clockDisp.lastLevelCompleted = id;
	// The Tournament Edition held levels 12 and 17 for 10 s (311 frames) while the sponsor's site took the score;
	// with no site here that was just a freeze, so every level waits the usual 88 frames. The clock kept running
	// through those 10 s, so the frames not waited are added: times stay the same as the original's.
	if ((id == 12 || id == 17) && !clockDisp.m_pause) clockDisp.frames += 311 - 88;
	clockDisp.Freeze(88);
	isEnd = true;
	winListening = true;
	if (levelAim) levelAim->play();
	OutControl();
	if (id != 5 && id != 11 && playerBox->body) {
		playerBox->body->m_linearDamping = 3;
		playerBox->body->m_angularDamping = 3;
	}
}

void Level::OutControl() {
	controlled = false;
	Left = Right = Up = Down = false;
}

void Level::SetControl() {
	controlled = true;
	Left = Right = Up = Down = false;
}

// Parses the shape lists of the original calls: "[[[x,y],[x,y],...],[...]]" for polygons,
// "[diameter]" for circles.
static std::vector<std::vector<float>> parse_shapes(const char *s) {
	std::vector<std::vector<float>> polys;
	int depth = 0;
	std::vector<float> cur;
	const char *p = s;
	while (*p) {
		char c = *p;
		if (c == '[') {
			depth++;
			if (depth == 2) cur.clear();
			p++;
		} else if (c == ']') {
			if (depth == 2) polys.push_back(cur);
			depth--;
			p++;
		} else if ((c >= '0' && c <= '9') || c == '-' || c == '.') {
			char *end;
			float v = strtof(p, &end);
			cur.push_back(v);
			if (depth == 1) polys.push_back({v});
			p = end;
		} else p++;
	}
	return polys;
}

b2Body *Level::CreateBody(const std::string &name, const char *type, float density, float friction, float restitution, const char *shapes) {
	DisplayObject *sprite = child(name);
	if (!sprite) {
		plat::log("rb1: level %d has no clip %s", id, name.c_str());
		return nullptr;
	}
	b2BodyDef bd;
	bd.position = b2Vec2(sprite->x() / m_physScale, sprite->y() / m_physScale);
	bd.angle = sprite->rotation() * (3.14159265f / 180);
	bd.userData = sprite;
	b2Body *body = m_world->CreateBody(&bd);
	auto list = parse_shapes(shapes);
	if (!strcmp(type, "Polygon") || !strcmp(type, "BluePolygon")) {
		for (auto &poly : list) {
			b2PolygonDef pd;
			pd.vertexCount = (int)poly.size() / 2;
			if (pd.vertexCount > b2_maxPolygonVertices) pd.vertexCount = b2_maxPolygonVertices;
			for (int i = 0; i < pd.vertexCount; i++) pd.vertices[i].Set(poly[2 * i] / m_physScale, poly[2 * i + 1] / m_physScale);
			// A polygon of no area (level 11's carts have one, three points in a line) gives Box2D a centroid of 0/0,
			// and the body's inertia turns NaN: the whole train vanished. Box2DFlash's doubles got a tiny area instead.
			// Such a sliver has no mass and nothing to stand on, so it's left out.
			float area = 0;
			for (int i = 0; i < pd.vertexCount; i++) {
				const b2Vec2 &a = pd.vertices[i], &b = pd.vertices[(i + 1) % pd.vertexCount];
				area += a.x * b.y - b.x * a.y;
			}
			if (fabsf(area) < 1e-7f) continue;
			pd.density = density;
			pd.friction = friction;
			pd.restitution = restitution;
			body->CreateShape(&pd);
		}
	} else if (!strcmp(type, "Circle") && !list.empty()) {
		float d = list[0][0];
		b2CircleDef cd;
		cd.radius = d / m_physScale / 2;
		cd.localPosition.Set(d / m_physScale / 2, d / m_physScale / 2);
		cd.density = density;
		cd.friction = friction;
		cd.restitution = restitution;
		body->CreateShape(&cd);
	}
	body->SetMassFromShapes();
	if (body->IsStatic()) b2MarkInternalEdges(body); // wheels roll over the seams of the ground's polygons
	return body;
}

void Level::Update() {
	if (m_substeps <= 1) {
		m_world->Step(m_timeStep, m_iterations, m_iterations);
	} else {
		// Several smaller steps (see m_substeps). Box2D clears forces after a step, so the forces applied this
		// frame (the jump) are applied again in every substep: the same push over the same frame.
		int ns = m_substeps;
		std::vector<std::pair<b2Body *, std::pair<b2Vec2, float32>>> forces;
		for (b2Body *b = m_world->GetBodyList(); b; b = b->GetNext())
			if (b->m_force.x != 0 || b->m_force.y != 0 || b->m_torque != 0) forces.push_back({b, {b->m_force, b->m_torque}});
		for (int k = 0; k < ns; k++) {
			if (k > 0)
				for (auto &f : forces) {
					f.first->m_force = f.second.first;
					f.first->m_torque = f.second.second;
				}
			m_world->Step(m_timeStep / ns, m_iterations, m_iterations);
		}
	}
	for (b2Body *b = m_world->GetBodyList(); b; b = b->GetNext()) {
		DisplayObject *o = (DisplayObject *)b->GetUserData();
		if (o && !nan_logged_ && std::isnan(b->GetPosition().x)) {
			plat::log("rb1: level %d: body %s left the simulation (NaN)", id, o->name.c_str());
			nan_logged_ = true;
		}
		if (o && !b->IsStatic()) {
			o->set_x(b->GetPosition().x * m_physScale);
			o->set_y(b->GetPosition().y * m_physScale);
			o->set_rotation(fmodf(b->GetAngle() * (180 / 3.14159265f), 360));
		}
	}
	m_joint->lines.clear();
	for (b2Joint *j = m_world->GetJointList(); j; j = j->GetNext()) {
		if (j->GetType() == e_distanceJoint) {
			b2Vec2 a = j->GetAnchor1(), b = j->GetAnchor2();
			m_joint->lines.push_back({a.x * m_physScale, a.y * m_physScale, b.x * m_physScale, b.y * m_physScale, 0x000000, 1});
		}
	}
	if (playerBox->body) {
		b2Vec2 pp = playerBox->body->GetPosition();
		bool g0 = GetBodyAtPoint(pp.x, pp.y + 0.4f, true) != nullptr;
		bool g1 = GetBodyAtPoint(pp.x - 0.2f, pp.y + 0.38f, true) != nullptr;
		bool g2 = GetBodyAtPoint(pp.x + 0.2f, pp.y + 0.38f, true) != nullptr;
		b2Body *pb = playerBox->body;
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
			if (!myContactListener->playerContactBodies.empty() && (g0 || g1 || g2)) {
				pb->ApplyForce(b2Vec2(0, -65), pb->GetWorldCenter());
				if (soundIs && !ballJumpSoundChannel) ballJumpSoundChannel.play(snd.ballJump);
			} else if (pb->m_linearVelocity.y < 0)
				pb->ApplyForce(b2Vec2(0, -1), pb->GetWorldCenter());
		}
	}
	aVariable = dVariable = wVariable = false;
	// Tweener: easeOutExpo over 31 frames, restarted every frame, so one frame of it moves a
	// fifth of the way (1 - 2^(-10/31)).
	const float k = 1 - powf(2, -10.0f / 31);
	float tx = m_sprite->scale_x() * (0 - playerBox->x() + kStageW / 2);
	float ty = m_sprite->scale_y() * (0 - playerBox->y() + kStageH / 2);
	m_sprite->set_x(m_sprite->x() + (tx - m_sprite->x()) * k);
	m_sprite->set_y(m_sprite->y() + (ty - m_sprite->y()) * k);
	if (backGround) {
		backGround->set_x((0 - m_sprite->x()) / 10 + backGroundStartX);
		backGround->set_y((0 - m_sprite->y()) / 10 + backGroundStartY);
	}
	if (playerBox->clip && levelAim && playerBox->hitTestObject(levelAim) && levelAim->current_frame() == 1 && !isEnd) {
		if (soundIs && !levelSoundChannel) levelSoundChannel.play(snd.level, 4);
		PlayerWin();
	}
	if (levelAim && levelAim->current_frame() == 20) levelAim->stop();
	for (int i = 0; i < m_sprite->num_children(); i++) {
		DisplayObject *c = m_sprite->child_at(i);
		if (c->symbol() && (c->symbol()->cls == "Shipik" || c->symbol()->cls == "Ships10")) {
			if (playerBox->clip && playerBox->HitTestObjectControlPoints(c) && playerBox->IsLive()) PlayerDie();
		}
	}
	for (int i = 0; i < 5 && i < (int)checkPoints.size(); i++) {
		DisplayObject *cp = checkPoints[i];
		if (playerBox->clip && playerBox->hitTestObject(cp) && cp->current_frame() == 1) {
			if (i > lastCheckNum) {
				lastCheckNum = i;
				playerStartX = cp->x();
				playerStartY = cp->y();
			}
			cp->play();
		}
		if (cp->current_frame() == 5) cp->stop();
	}
}

} // namespace rb1
