// Red Ball 3: Level.as, ContactListener.as, SoundManager.as, GameObjects/*.as and Box2DFlash's
// b2BuoyancyController, in C++.
#include "level.h"
#include "../engine/audio.h"
#include "../engine/platform.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace rb3 {

static const float PI = 3.14159265358979f;
static const float MIN_VALUE = 0; // Number.MIN_VALUE (5e-324): zero, for a float

static const float kMaterials[7][3] = {{0, 0, 0}, {1, 0, 0}, {1, 1, 0}, {0, 0.4f, 0}, {3, 0.2f, 0}, {1, 0.4f, 0}, {2, 0.4f, 0}};
Mat::Mat(int m) : density(kMaterials[m][0]), friction(kMaterials[m][1]), restitution(kMaterials[m][2]) {}

Geom Geom::Poly(std::initializer_list<std::initializer_list<float>> parts) {
	std::vector<float> v{(float)parts.size()};
	for (auto &p : parts) {
		v.push_back((float)(p.size() / 2));
		v.insert(v.end(), p.begin(), p.end());
	}
	return Geom(v);
}

// ------------------------------------------------------------------------------------------------ SoundManager
SoundManager SOUND;
Keys KEYS;

static bool is_loop(const std::string &id) { return id.find("Loop") != std::string::npos; }

int SoundManager::Play(const std::string &id) {
	if (!ON) return 0;
	if (!is_loop(id)) {
		int s = Load(id);
		if (!s) return 0;
		int ch = audio::play(s, 1, 1);
		if (id == "FxPress") longFx_.push_back(ch);
		return ch;
	}
	// a loop: another one replaces it; the same one goes on. (The Tournament Edition played the loops at volume 0,
	// silent: here they play, as in the first Red Ball 3.)
	if (loop_ == id) return 1;
	loop_ = id;
	bool once = id == "LoopIntro" || id == "LoopComicsEnd" || id == "LoopHelp";
	audio::stream_play("rb3/sounds/" + id + ".wav", 0.8f, !once);
	return 1;
}

int SoundManager::Load(const std::string &id) {
	for (auto &p : sounds_)
		if (p.first == id) return p.second;
	int s = audio::load("rb3/sounds/" + id + ".wav");
	if (s) sounds_.push_back({id, s});
	return s;
}

void SoundManager::StopLoop() {
	audio::stream_stop();
	loop_.clear();
}

void SoundManager::StopLongFx() {
	for (int ch : longFx_) audio::stop(ch);
	longFx_.clear();
}

void SoundManager::StopAll() {
	StopLoop();
	StopLongFx();
}

void SoundManager::Unload() {
	StopAll();
	for (auto &p : sounds_) audio::unload(p.second);
	sounds_.clear();
}

bool SoundManager::playing(int channel) const { return channel > 0 && audio::playing(channel); }

void SoundManager::Update() {
	audio::stream_update();
	// a loop played once is over: Play may start it again
	if (!loop_.empty() && audio::stream_done()) loop_.clear();
}

// ------------------------------------------------------------------------------------------------ buoyancy
// Box2DFlash 2.1a's b2Shape.ComputeSubmergedArea: the area under the surface (normal . x = offset) and its centroid
static float SubmergedArea(const b2Shape *s, const b2Vec2 &normal, float offset, const b2Transform &xf, b2Vec2 &c) {
	if (s->GetType() == b2Shape::e_circle) {
		const b2CircleShape *cs = (const b2CircleShape *)s;
		float r = cs->m_radius;
		b2Vec2 p = b2Mul(xf, cs->m_p);
		float l = -(b2Dot(normal, p) - offset);
		if (l < -r + MIN_VALUE) return 0;
		if (l > r) {
			c = p;
			return PI * r * r;
		}
		float r2 = r * r, l2 = l * l;
		float area = r2 * (std::asin(l / r) + PI / 2) + l * std::sqrt(r2 - l2);
		float com = -2.0f / 3 * std::pow(r2 - l2, 1.5f) / area;
		c.x = p.x + normal.x * com;
		c.y = p.y + normal.y * com;
		return area;
	}
	const b2PolygonShape *ps = (const b2PolygonShape *)s;
	int n = ps->m_vertexCount;
	const b2Vec2 *v = ps->m_vertices;
	b2Vec2 normalL = b2MulT(xf.R, normal);
	float offsetL = offset - b2Dot(normal, xf.position);
	float depths[b2_maxPolygonVertices];
	int diveCount = 0, intoIndex = -1, outoIndex = -1;
	bool lastSubmerged = false;
	for (int i = 0; i < n; i++) {
		depths[i] = b2Dot(normalL, v[i]) - offsetL;
		bool isSubmerged = depths[i] < -MIN_VALUE;
		if (i > 0) {
			if (isSubmerged) {
				if (!lastSubmerged) {
					intoIndex = i - 1;
					diveCount++;
				}
			} else if (lastSubmerged) {
				outoIndex = i - 1;
				diveCount++;
			}
		}
		lastSubmerged = isSubmerged;
	}
	switch (diveCount) {
	case 0:
		if (lastSubmerged) {
			b2MassData md;
			ps->ComputeMass(&md, 1);
			c = b2Mul(xf, md.center);
			return md.mass;
		}
		return 0;
	case 1:
		if (intoIndex == -1) intoIndex = n - 1;
		else outoIndex = n - 1;
		break;
	}
	int intoIndex2 = (intoIndex + 1) % n, outoIndex2 = (outoIndex + 1) % n;
	float intoLambda = (0 - depths[intoIndex]) / (depths[intoIndex2] - depths[intoIndex]);
	float outoLambda = (0 - depths[outoIndex]) / (depths[outoIndex2] - depths[outoIndex]);
	b2Vec2 intoVec(v[intoIndex].x * (1 - intoLambda) + v[intoIndex2].x * intoLambda,
		v[intoIndex].y * (1 - intoLambda) + v[intoIndex2].y * intoLambda);
	b2Vec2 outoVec(v[outoIndex].x * (1 - outoLambda) + v[outoIndex2].x * outoLambda,
		v[outoIndex].y * (1 - outoLambda) + v[outoIndex2].y * outoLambda);
	float area = 0;
	b2Vec2 center(0, 0), p2 = v[intoIndex2], p3;
	int i = intoIndex2;
	while (i != outoIndex2) {
		i = (i + 1) % n;
		p3 = i == outoIndex2 ? outoVec : v[i];
		float tri = 0.5f * ((p2.x - intoVec.x) * (p3.y - intoVec.y) - (p2.y - intoVec.y) * (p3.x - intoVec.x));
		area += tri;
		center.x += tri * (intoVec.x + p2.x + p3.x) / 3;
		center.y += tri * (intoVec.y + p2.y + p3.y) / 3;
		p2 = p3;
	}
	center *= 1 / area;
	c = b2Mul(xf, center);
	return area;
}

bool BuoyancyController::Has(b2Body *b) const { return std::find(bodies.begin(), bodies.end(), b) != bodies.end(); }
void BuoyancyController::AddBody(b2Body *b) {
	// (Box2DFlash adds at the head of the list)
	if (!Has(b)) bodies.insert(bodies.begin(), b);
}
void BuoyancyController::RemoveBody(b2Body *b) {
	auto it = std::find(bodies.begin(), bodies.end(), b);
	if (it != bodies.end()) bodies.erase(it);
}

void BuoyancyController::Step(b2World *world) {
	b2Vec2 gravity = world->GetGravity(); // useWorldGravity
	for (b2Body *body : bodies) {
		if (!body->IsAwake()) continue;
		b2Vec2 areac(0, 0), massc(0, 0);
		float area = 0, mass = 0;
		for (b2Fixture *f = body->GetFixtureList(); f; f = f->GetNext()) {
			b2Vec2 sc(0, 0);
			float sarea = SubmergedArea(f->GetShape(), normal, offset, body->GetTransform(), sc);
			area += sarea;
			areac.x += sarea * sc.x;
			areac.y += sarea * sc.y;
			mass += sarea;
			massc.x += sarea * sc.x;
			massc.y += sarea * sc.y;
		}
		if (!(area > MIN_VALUE)) continue; // (the original: area >= Number.MIN_VALUE)
		areac *= 1 / area;
		massc *= 1 / mass;
		b2Vec2 buoyancyForce = -gravity;
		buoyancyForce *= density * area;
		body->ApplyForce(buoyancyForce, massc);
		b2Vec2 dragForce = body->GetLinearVelocityFromWorldPoint(areac);
		dragForce -= velocity;
		dragForce *= -linearDrag * area;
		body->ApplyForce(dragForce, areac);
		body->ApplyTorque(-body->GetInertia() / body->GetMass() * area * body->GetAngularVelocity() * angularDrag);
	}
}

// ------------------------------------------------------------------------------------------------ ContactListener
bool IsSensor(b2Contact *c) { return c->GetFixtureA()->IsSensor() || c->GetFixtureB()->IsSensor(); }

void ContactListener::EndContact(b2Contact *c) {
	auto it = std::find(contacts.begin(), contacts.end(), c);
	if (it != contacts.end()) contacts.erase(it);
}

void ContactListener::PreSolve(b2Contact *c, const b2Manifold *) {
	b2Fixture *a = c->GetFixtureA(), *b = c->GetFixtureB(), *one, *other;
	if (UD(a->GetBody())->oneSide) {
		one = a;
		other = b;
	} else {
		if (!UD(b->GetBody())->oneSide) return;
		one = b;
		other = a;
	}
	// one-sided: what is under the platform's centre passes through
	if (other->GetBody()->GetPosition().y > one->GetBody()->GetPosition().y) c->SetEnabled(false);
	// a platform that breaks: nothing stands on it, and the first thing falling on it breaks it
	BodyData *ud = UD(one->GetBody());
	if (ud->destroy && c->IsEnabled()) {
		c->SetEnabled(false);
		if (other->GetBody()->GetLinearVelocity().y > 0 && ud->clip->current_label() == "live") {
			ud->clip->goto_and_play("kill");
			SOUND.Play("FxCrack");
		}
	}
}

bool ContactListener::IsTouching(b2Body *b) const {
	for (b2Contact *c : contacts)
		if (c->IsEnabled() && (c->GetFixtureA()->GetBody() == b || c->GetFixtureB()->GetBody() == b)) return true;
	return false;
}

bool ContactListener::IsTouching(b2Fixture *f) const {
	for (b2Contact *c : contacts)
		if (c->IsEnabled() && (c->GetFixtureA() == f || c->GetFixtureB() == f)) return true;
	return false;
}

bool ContactListener::Touch(b2Body *a, b2Body *b) const {
	for (b2Contact *c : contacts) {
		if (!c->IsEnabled()) continue;
		b2Body *x = c->GetFixtureA()->GetBody(), *y = c->GetFixtureB()->GetBody();
		if ((x == a && y == b) || (x == b && y == a)) return true;
	}
	return false;
}

bool ContactListener::Touch(b2Fixture *a, b2Fixture *b) const {
	for (b2Contact *c : contacts) {
		if (!c->IsEnabled()) continue;
		b2Fixture *x = c->GetFixtureA(), *y = c->GetFixtureB();
		if ((x == a && y == b) || (x == b && y == a)) return true;
	}
	return false;
}

bool ContactListener::Touch(b2Body *a, b2Fixture *b) const {
	for (b2Contact *c : contacts) {
		if (!c->IsEnabled()) continue;
		if (c->GetFixtureA()->GetBody() == a && c->GetFixtureB() == b) return true;
		if (c->GetFixtureA() == b && c->GetFixtureB()->GetBody() == a) return true;
	}
	return false;
}

// ------------------------------------------------------------------------------------------------ GameObjects
GameObject::GameObject(Level *level, DisplayObject *clip) : clip(clip), levelIn(level) {}

GamePhysicsObject::GamePhysicsObject(Level *level, DisplayObject *clip, b2Body *body) : GameObject(level, clip), body(body) {
	if (body) UD(body)->object = this;
}

void GamePhysicsObject::Update() {
	// (a destroyed body keeps its last place, as Box2DFlash's did)
	if (body && !levelIn->Dead(body)) {
		clip->set_x(body->GetPosition().x * PHYS_SCALE);
		clip->set_y(body->GetPosition().y * PHYS_SCALE);
		clip->set_rotation(std::fmod(body->GetAngle() * (180 / PI), 360.0f));
	}
}

// ---- Player
Player::Player(Level *level, DisplayObject *c)
	: GamePhysicsObject(level, c, level->CreateBody(c, b2_dynamicBody, false, Materials::PLAYER, GeomType::CIRCLE, Geom::Circle(27.3f))) {
	clip->goto_and_stop("static");
	body->SetSleepingAllowed(false);
	body->SetBullet(true);
	float a = 2 * PI / HIT_NUMBER;
	for (int i = 0; i < HIT_NUMBER; i++) {
		hitPoints[i][0] = RADIUS * std::cos(a * i);
		hitPoints[i][1] = RADIUS * std::sin(a * i);
	}
	if (levelIn->number == 16) {
		clip->goto_and_stop("static2right");
		body->SetFixedRotation(true);
	}
}

void Player::Control() {
	// (the original's aVariable... were its touch buttons)
	if (control) {
		if (KEYS.left) Left = true;
		if (KEYS.right) Right = true;
		if (KEYS.up) Up = true;
		if (KEYS.down) Down = true;
	}
	b2Vec2 v = body->GetLinearVelocity();
	float w = body->GetAngularVelocity();
	if (Left && !Right) {
		switch (condition) {
		case PlayerCondition::AIR:
			if (v.x > -AIR_MAX_VX) v.x -= AIR_AX;
			break;
		case PlayerCondition::LAND:
			if (v.x >= 0 || (v.x < 0 && v.Length() < LAND_MAX_VX)) {
				v.x -= LAND_AX * std::fabs(normal.y);
				v.y -= LAND_AX * std::fabs(normal.x);
			}
			break;
		case PlayerCondition::WATER:
			if (land) {
				if (v.x >= 0 || (v.x < 0 && v.Length() < LAND_MAX_VX)) {
					v.x -= LAND_AX * std::fabs(normal.y);
					v.y -= LAND_AX * std::fabs(normal.x);
				}
				break;
			}
			if (v.x > -WATER_MAX_VX) v.x -= WATER_AX;
		}
	} else if (Right && !Left) {
		switch (condition) {
		case PlayerCondition::AIR:
			if (v.x < AIR_MAX_VX) v.x += AIR_AX;
			break;
		case PlayerCondition::LAND:
			if (v.x <= 0 || (v.x > 0 && v.Length() < LAND_MAX_VX)) {
				v.x += LAND_AX * std::fabs(normal.y);
				v.y -= LAND_AX * std::fabs(normal.x);
			}
			break;
		case PlayerCondition::WATER:
			if (land) {
				if (v.x <= 0 || (v.x > 0 && v.Length() < LAND_MAX_VX)) {
					v.x += LAND_AX * std::fabs(normal.y);
					v.y -= LAND_AX * std::fabs(normal.x);
				}
				break;
			}
			if (v.x < WATER_MAX_VX) v.x += WATER_AX;
		}
	} else if (Left && Right) {
		if (condition == PlayerCondition::LAND) w *= LAND_STOP_K;
	} else {
		if (condition == PlayerCondition::LAND) w *= LAND_SLOW_K;
	}
	bool force_up = false, force_down = false;
	if (Up && !Down) {
		switch (condition) {
		case PlayerCondition::AIR:
			if (v.y < 0) v.y -= AIR_AY;
			break;
		case PlayerCondition::LAND:
			if (jumpTimerFrames == 0) {
				if (v.y > 0) v.y = 0;
				v.y += LAND_AY * normal.y;
				if (v.y < -LAND_MAX_VY) v.y = -LAND_MAX_VY;
				jumpTimerFrames = 16;
				SOUND.Play("FxPlayerJump");
			}
			break;
		case PlayerCondition::WATER:
			force_up = true;
		}
	}
	if (Down && !Up && condition == PlayerCondition::WATER) force_down = true;
	// (m_linearVelocity and m_angularVelocity written straight, as the original did: no waking)
	body->SetLinearVelocity(v);
	body->SetAngularVelocity(w);
	if (force_up) body->ApplyForce(b2Vec2(0, -0.15f * WATER_FY), body->GetWorldCenter());
	if (force_down) body->ApplyForce(b2Vec2(0, WATER_FY), body->GetWorldCenter());
	if (levelIn->number == 16) {
		if (Right) clip->goto_and_stop("static2right");
		if (Left) clip->goto_and_stop("static2left");
	}
	Left = Right = Up = Down = false;
}

void Player::Condition() {
	land = false;
	hasNormal = false;
	int sign = 1;
	float impulse = 0;
	b2WorldManifold wm;
	for (b2ContactEdge *e = body->GetContactList(); e; e = e->next) {
		b2Contact *c = e->contact;
		if (c->IsTouching() && c->IsEnabled() && !IsSensor(c)) {
			c->GetWorldManifold(&wm);
			impulse += c->GetManifold()->points[0].normalImpulse;
			b2Vec2 p = wm.points[0];
			float a = std::atan2(p.y - body->GetPosition().y, p.x - body->GetPosition().x) * (180 / PI);
			if (std::fabs(a - 90) < 75) {
				land = true;
				if (c->GetFixtureA()->GetBody() == body) sign = -1;
				if (!hasNormal || sign * wm.normal.y < normal.y) {
					normal = wm.normal;
					hasNormal = true;
				}
			}
		}
	}
	if (condition != PlayerCondition::WATER) condition = land ? PlayerCondition::LAND : PlayerCondition::AIR;
	if (impulse > 25) Kill();
	if (condition == PlayerCondition::LAND) normal *= (float)sign;
	if (health < 0) {
		health = 0;
		Kill();
	}
	if (clip->y() > HEIGHT) {
		if (!fall && !water) SOUND.Play("FxPlayerFall");
		fall = true;
	}
}

void Player::Update() {
	GamePhysicsObject::Update();
	if (!live) {
		// (Box2DFlash let the code go on with a destroyed body: it was idle)
		Left = Right = Up = Down = false;
		return;
	}
	Condition();
	if (!live) {
		Left = Right = Up = Down = false;
		return;
	}
	Control();
}

void Player::IncrementTimers() {
	if (jumpTimerFrames > 0) jumpTimerFrames--;
}

bool Player::HitTest(GameObject *o, bool shape) const {
	for (auto &p : hitPoints) {
		float gx, gy;
		clip->local_to_global(p[0], p[1], gx, gy);
		if (o->clip->hit_test_point(gx, gy, shape)) return true;
	}
	return false;
}

void Player::Kill() {
	if (!live) return;
	live = false;
	control = false;
	levelIn->DestroyBody(body);
	clip->goto_and_play(levelIn->number == 16 ? "kill2" : "kill");
	if (clip->name != "blackMC") SOUND.Play("FxPlayerDie");
}

// ---- Exit, CheckPoint, stars
Exit::Exit(Level *level, DisplayObject *c) : GameObject(level, c) { clip->goto_and_stop("Off"); }

void Exit::Update() {
	if (work && levelIn->player->HitTest(this)) {
		levelIn->Win();
		if (clip->current_label() == "Off") {
			SOUND.Play("FxFlag");
			clip->play();
		}
	}
}

CheckPoint::CheckPoint(Level *level, DisplayObject *c, int n) : GameObject(level, c), number(n) { clip->goto_and_stop("Off"); }

void CheckPoint::Update() {
	if (clip->hit_test_object(levelIn->player->clip)) {
		if (clip->current_label() == "Off") {
			SOUND.Play("FxCheckPoint");
			clip->play();
		}
		if (number > Level::checkPoint) Level::checkPoint = number;
	}
}

Star::Star(Level *level, DisplayObject *c, int value, const char *sound) : GameObject(level, c), value_(value), sound_(sound) {
	clip->goto_and_stop("static");
}

void Star::Update() {
	if (levelIn->player->HitTest(this, false) && clip->current_label() == "static") takenNow = true;
	if (takenNow) {
		clip->goto_and_play("taken");
		Level::takenStars.push_back(clip->name);
	}
	if (clip->current_label() == "taken") {
		clip->set_x(levelIn->player->clip->x());
		clip->set_y(levelIn->player->clip->y());
	}
	if (clip->current_label() == "end") {
		levelIn->DestroyObject(this);
		// (the subclass's part still ran, with takenNow false by then)
		return;
	}
	// SilverStar, GoldStar
	if (takenNow) {
		Level::score += value_;
		SOUND.Play(sound_);
		takenNow = false;
	}
}

// ---- Water
Water::Water(Level *level, DisplayObject *c) : GameObject(level, c) {
	bc = level->AddController();
	bc->normal.Set(0, -1);
	bc->offset = -clip->y() / PHYS_SCALE;
	bc->density = 2.5f;
	bc->linearDrag = 5;
	bc->angularDrag = 2;
}

void Water::Update() {
	auto &objs = levelIn->gameObjects;
	for (size_t i = 0; i < objs.size(); i++) {
		GamePhysicsObject *o = dynamic_cast<GamePhysicsObject *>(objs[i]);
		if (!o || !o->body || levelIn->Dead(o->body) || o->body->GetType() != b2_dynamicBody) continue;
		bool in = bc->Has(o->body);
		if (clip->hit_test_object(o->clip)) {
			if (!in) {
				bc->AddBody(o->body);
				if (!levelIn->firstUpdate) {
					DisplayObject *splash = DisplayObject::create_class(levelIn->lib, "Splash");
					if (splash) {
						splash->set_x(o->clip->x());
						splash->set_y(clip->y());
						levelIn->m_sprite->add_child_at(splash, levelIn->m_sprite->child_index(clip) + 1);
					}
					SOUND.Play("FxWaterIn");
				}
			}
		} else if (in) {
			bc->RemoveBody(o->body);
		}
		if (o == levelIn->player) {
			if (levelIn->player->HitTest(this, false)) {
				levelIn->player->condition = PlayerCondition::WATER;
				levelIn->player->water = this;
			} else if (levelIn->player->water == this) {
				levelIn->player->condition = PlayerCondition::AIR;
			}
		}
	}
}

// ---- Lever, Presser
b2Body *Lever::MakeBody(Level *level, DisplayObject *c) {
	return level->CreateBody(c, b2_dynamicBody, false, Mat(10, 0.4f, 0), GeomType::POLYGON,
		Geom::Poly({{3.7f, -24.35f, 2.2f, -20.8f, -0.1f, -28.15f, 2.8f, -26.7f},
			{2.2f, -20.8f, 1.55f, -1.95f, -2.3f, -20.8f, -2.75f, -27, -0.1f, -28.15f},
			{-3.95f, -24.05f, -2.75f, -27, -2.3f, -20.8f},
			{-2.3f, -20.8f, 1.55f, -1.95f, -1.45f, -1.75f},
			{1.55f, -1.95f, 4.25f, -0.3f, 5.65f, 2.15f, 5.65f, 5.25f, 4.6f, 7.6f, 1.25f, 9.25f, -1.05f, 9.25f, -3.6f, 8.3f, -5.5f, 5.9f,
				-5.9f, 2.7f, -4.35f, -0.2f, -1.45f, -1.75f}}));
}

Lever::Lever(Level *level, DisplayObject *c, bool st) : Button(level, c, MakeBody(level, c), st) {
	joint = (b2RevoluteJoint *)level->CreateJoint(e_revoluteJoint, body,
		level->GetBodyAtPoint(b2Vec2(body->GetPosition().x, body->GetPosition().y + 10 / PHYS_SCALE)), false, {body->GetPosition()});
	joint->EnableLimit(true);
	joint->SetLimits(-30 * PI / 180, 30 * PI / 180);
	body->SetTransform(body->GetPosition(), (st ? -1 : 1) * 30 * PI / 180);
}

void Lever::Update() {
	Button::Update();
	if (joint->GetJointAngle() < -25 * PI / 180) {
		if (state) SOUND.Play("FxLever");
		state = false;
	}
	if (joint->GetJointAngle() > 25 * PI / 180) {
		if (!state) SOUND.Play("FxLever");
		state = true;
	}
}

b2Body *Presser::MakeBody(Level *level, DisplayObject *c) {
	return level->CreateBody(c, b2_dynamicBody, false, Mat(1, 0.4f, 0), GeomType::POLYGON,
		Geom::Poly({{12, -6.1f, 16.15f, -4.35f, 18, -0.1f, 18, 5.9f, -18, 5.9f, -18, -0.1f, -15.95f, -4.5f, -12, -6.1f}}));
}

Presser::Presser(Level *level, DisplayObject *c, bool st) : Button(level, c, MakeBody(level, c), st) {
	b2Body *under = nullptr;
	for (float d = 15; d > 0; d -= 5) {
		under = level->GetBodyAtPoint(b2Vec2(body->GetPosition().x, body->GetPosition().y + d / PHYS_SCALE));
		if (under) break;
	}
	if (!under) under = level->ground; // (Box2DFlash took a null body as the ground)
	joint = (b2PrismaticJoint *)level->CreateJoint(e_prismaticJoint, body, under, false, {body->GetPosition(), b2Vec2(0, 1)});
	joint->EnableLimit(true);
	joint->EnableMotor(true);
	joint->SetLimits(-10 / PHYS_SCALE, 0);
	joint->SetMaxMotorForce(7.5f);
	joint->SetMotorSpeed(7.5f);
	if (st) body->SetTransform(b2Vec2(body->GetPosition().x, body->GetPosition().y + 0.2f), body->GetAngle());
}

void Presser::Update() {
	Button::Update();
	if (joint->GetJointTranslation() > -0.01f) {
		if (state) SOUND.Play("FxPresser1");
		state = false;
	}
	if (joint->GetJointTranslation() < -0.19f) {
		if (!state) SOUND.Play("FxPresser2");
		state = true;
	}
	if (levelIn->player->live && levelIn->contactListener.Touch(levelIn->player->body, body))
		levelIn->player->body->SetAngularVelocity(levelIn->player->body->GetAngularVelocity() * Player::LAND_STOP_K);
}

// ---- Platform
Platform::Platform(Level *level, DisplayObject *c, b2Body *b, int mt, int dir, float lim0, float lim1, float sp, float w, Button *btn)
	: GamePhysicsObject(level, c, b), movetype(mt), direction(dir), way(w), button(btn) {
	limits[0] = lim0;
	limits[1] = lim1;
	set_speed(sp);
	if (btn && dir != Direction::ANGULAR) {
		hasWheels = true;
		if (DisplayObject *x = clip->child("wheelIn1")) wheels.push_back(x);
		if (DisplayObject *x = clip->child("wheelIn2")) wheels.push_back(x);
		for (const char *out : {"WheelOut1", "WheelOut2"}) {
			DisplayObject *holder = level->C(clip->name + out);
			if (holder)
				if (DisplayObject *x = holder->child("wheel")) wheels.push_back(x);
		}
	}
	b->SetSleepingAllowed(false);
}

void Platform::set_speed(float v) {
	speed_ = v;
	minSpeed = 0.2f * speed_;
	dDown = direction == Direction::ANGULAR ? 5 : 50;
	k = (speed_ - minSpeed) / dDown;
}

float Platform::CalcSpeed(float p) {
	float s = 0;
	if (p < limits[0] + dDown) s = k * (p - limits[0]) + minSpeed;
	if (p >= limits[0] + dDown && p <= limits[1] - dDown) s = speed_;
	if (p > limits[1] - dDown) s = -k * (p - limits[1]) + minSpeed;
	if (movetype == MoveType::ENGINE) {
		if (p <= limits[0]) way = 1;
		if (p >= limits[1]) way = -1;
		s *= way;
	}
	return s;
}

void Platform::RotateWheels(bool on) {
	for (DisplayObject *w : wheels) {
		if (on) {
			if (w->current_label() == "stop") w->goto_and_play("rotate");
		} else {
			w->goto_and_stop("stop");
		}
	}
}

void Platform::Update() {
	GamePhysicsObject::Update();
	bool on = button ? button->state : state;
	float s;
	if (movetype == MoveType::ENGINE) {
		if (on) {
			switch (direction) {
			case Direction::HORISONTAL:
				s = CalcSpeed(clip->x());
				body->SetLinearVelocity(b2Vec2(s / PHYS_SCALE, 0));
				break;
			case Direction::VERTICAL:
				s = CalcSpeed(clip->y());
				body->SetLinearVelocity(b2Vec2(0, s / PHYS_SCALE));
				break;
			case Direction::ANGULAR:
				// (never used by a level: the original's speed here was NaN)
				if (clip->rotation() <= limits[0]) way = 1;
				if (clip->rotation() >= limits[1]) way = -1;
				body->SetAngularVelocity(way * speed_ * PI / 180);
			}
			RotateWheels(true);
		} else {
			body->SetLinearVelocity(b2Vec2(0, 0));
			body->SetAngularVelocity(0);
			RotateWheels(false);
		}
		return;
	}
	// MoveType.STATE: to limits[0] or to limits[1], as the state (and way) say
	bool back = (!on && way == 1) || (on && way == -1);
	bool forth = (!on && way == -1) || (on && way == 1);
	switch (direction) {
	case Direction::HORISONTAL:
	case Direction::VERTICAL: {
		bool hor = direction == Direction::HORISONTAL;
		float p = hor ? clip->x() : clip->y();
		if (back) {
			if (p > limits[0]) {
				s = -CalcSpeed(p);
				body->SetLinearVelocity(hor ? b2Vec2(s / PHYS_SCALE, 0) : b2Vec2(0, s / PHYS_SCALE));
				RotateWheels(true);
			} else {
				body->SetLinearVelocity(b2Vec2(0, 0));
				RotateWheels(false);
			}
		} else if (forth) {
			if (p < limits[1]) {
				s = CalcSpeed(p);
				body->SetLinearVelocity(hor ? b2Vec2(s / PHYS_SCALE, 0) : b2Vec2(0, s / PHYS_SCALE));
				RotateWheels(true);
			} else {
				body->SetLinearVelocity(b2Vec2(0, 0));
				RotateWheels(false);
			}
		}
		break;
	}
	case Direction::ANGULAR: {
		float r = clip->rotation();
		if (back) {
			if (r > limits[0]) body->SetAngularVelocity(-CalcSpeed(r) * PI / 180);
			else body->SetAngularVelocity(0);
		} else if (r < limits[1]) {
			body->SetAngularVelocity(CalcSpeed(r) * PI / 180);
		} else {
			body->SetAngularVelocity(0);
		}
		break;
	}
	}
}

// ---- Killer, KillerBody, HideLand
void Killer::Update() {
	if (levelIn->player->live && levelIn->player->HitTest(this)) levelIn->player->Kill();
}

void KillerBody::Update() {
	GamePhysicsObject::Update();
	if (levelIn->contactListener.Touch(body, levelIn->player->body)) levelIn->player->Kill();
}

HideLand::HideLand(Level *level, DisplayObject *c, b2Body *b) : GamePhysicsObject(level, c, b) {
	if (b) level->SetSensor(b, true);
}

void HideLand::Update() {
	GamePhysicsObject::Update();
	if (body) {
		if (levelIn->contactListener.Touch(body, levelIn->player->body)) {
			if (visible) SOUND.Play("FxHideLand");
			visible = false;
		} else {
			visible = true;
		}
	}
	if (visible) {
		if (clip->alpha < 1) clip->alpha += 0.05f;
	} else if (clip->alpha > 0) {
		clip->alpha -= 0.05f;
	}
	clip->alpha = std::max(0.0f, std::min(1.0f, clip->alpha));
}

// ---- springs
LinearSpring::LinearSpring(Level *level, DisplayObject *c)
	: GamePhysicsObject(level, c, level->CreateBody(c, b2_dynamicBody, true, Mat(0.8f, 0.4f, 0), GeomType::POLYGON,
									  Geom::Poly({{-30, -6, 30, -6, 30, 6, -30, 6}}))) {
	body->SetLinearDamping(2);
	bodyB = level->GetBodyAtPoint(b2Vec2(c->x() / PHYS_SCALE, (c->y() + 55) / PHYS_SCALE));
	DisplayObject *clipB;
	if (bodyB) {
		clipB = UD(bodyB)->clip;
	} else {
		clipB = level->m_sprite;
		bodyB = level->ground;
	}
	joint = (b2PrismaticJoint *)level->CreateJoint(e_prismaticJoint, body, bodyB, false, {body->GetPosition(), b2Vec2(0, 1)});
	joint->EnableMotor(true);
	joint->SetLimits(-45 / PHYS_SCALE, 0);
	joint->SetMotorSpeed(150);
	spring = DisplayObject::create_class(level->lib, "Spring");
	if (!spring) spring = new DisplayObject();
	float gx, gy, lx, ly;
	level->m_sprite->local_to_global(c->x(), c->y() + 50, gx, gy);
	clipB->global_to_local(gx, gy, lx, ly);
	spring->set_x(lx);
	spring->set_y(ly);
	clipB->add_child_at(spring, 0);
	// (the CreateBody above made a GamePhysicsObject of the spring's top already: this is a second one, as in the
	// original, which moved the clip twice a frame to the same place)
}

void LinearSpring::Update() {
	GamePhysicsObject::Update();
	float k = -joint->GetJointTranslation() / (joint->GetUpperLimit() - joint->GetLowerLimit());
	Player *p = levelIn->player;
	if (levelIn->contactListener.Touch(p->body, body) && p->body->GetPosition().y < body->GetPosition().y) {
		if (body->GetLinearVelocity().y > 0) {
			joint->SetMaxMotorForce(65 * (k - 0.2f));
		} else {
			joint->SetMaxMotorForce(160 * (k + 0.1f));
			if (!SOUND.playing(soundChannel)) soundChannel = SOUND.Play("FxLinearJumper");
		}
	} else {
		joint->SetMaxMotorForce(75 * k);
	}
	spring->set_scale(spring->scale_x(), 1 - k);
}

AngularSpring::AngularSpring(Level *level, DisplayObject *c, int inv)
	: GamePhysicsObject(level, c, level->CreateBody(c, b2_dynamicBody, true, Mat(0.8f, 0.8f, 0), GeomType::POLYGON,
									  Geom::Poly({{5.25f, -6, 68.1f, -6, 68.1f, 6, 5.25f, 6}}))),
	  invert(inv) {
	joint = (b2RevoluteJoint *)level->CreateJoint(e_revoluteJoint, body, level->ground, false, {body->GetPosition()});
	joint->EnableLimit(true);
	joint->EnableMotor(true);
	if (inv == 1) joint->SetLimits(-30 * PI / 180, 0);
	else joint->SetLimits(0, 30 * PI / 180);
	joint->SetMotorSpeed(800);
}

void AngularSpring::Update() {
	GamePhysicsObject::Update();
	float k = invert * 0.1f - joint->GetJointAngle() / (joint->GetUpperLimit() - joint->GetLowerLimit());
	if (levelIn->contactListener.Touch(levelIn->player->body, body)) {
		if (invert * body->GetAngularVelocity() > 0) {
			joint->SetMaxMotorTorque(80 * (k - invert * 0.1f));
		} else {
			joint->SetMaxMotorTorque(160 * (k + invert * 0.3f));
			if (!SOUND.playing(soundChannel)) soundChannel = SOUND.Play("FxAngularJumper");
		}
	} else {
		joint->SetMaxMotorTorque(110 * k);
	}
}

// ---- Helicopter (level 18)
static const float kHeliHit[] = {37.5f, -27.5f, 43.25f, -27.05f, 50.65f, -25.2f, 51.95f, -24.7f, 57.05f, -22.1f, 61.5f, -18.95f, 65.5f, -15,
	68.95f, -9.75f, 70.9f, -3.1f, 70.9f, 3.7f, 68.65f, 10.7f, 65.05f, 15.85f, 60.9f, 19.8f, 58.45f, 21.4f, 65.75f, 35, 71.85f, 30.35f, 71.85f,
	32.5f, 67.6f, 39.25f, 13.5f, 39.25f, 9.1f, 33, 9.1f, 30.5f, 15.25f, 35, 17.8f, 23.3f, 11.95f, 19.4f, 7.65f, 15.15f, 5.1f, 11.25f, 3.4f,
	7.35f, 2.5f, 3.05f, 2.75f, -4.6f, 5.1f, -11, 7.75f, -14.85f, 11.6f, -18.7f, 15.95f, -21.95f, 20.8f, -24.5f, 26.1f, -26.3f, 33, -27.35f, 33,
	-35.15f, -14.75f, -35.15f, -18.5f, -37.25f, -12.75f, -39.25f, 79.25f, -39.25f, 84, -37.15f, 80.75f, -35.15f, 37.5f, -35.15f, -74, -4.9f,
	-67.2f, -6, -60.7f, -5.4f, -55.3f, -3.1f, -52.35f, -0.85f, -50, 1.85f, -49.15f, 4.95f, -49.15f, 8.65f, -51.2f, 13.15f, -55.5f, 16.8f,
	-60.4f, 19, -66.8f, 19.75f, -72.95f, 18.9f, -78.5f, 16.3f, -82.35f, 12.45f, -83.95f, 7.7f, -83.15f, 2.7f, -79.8f, -1.55f};

static b2Body *HeliBody(Level *level, DisplayObject *c) {
	return level->CreateBody(c, b2_dynamicBody, false, Mat(1, 0.4f, 0), GeomType::POLYGON,
		Geom::Poly({{80.75f, -35.15f, 37.5f, -35.15f, -18.5f, -37.25f, -12.75f, -39.25f, 79.25f, -39.25f, 84, -37.15f},
			{-14.75f, -35.15f, -18.5f, -37.25f, 33, -35.15f}, {-18.5f, -37.25f, 37.5f, -35.15f, 33, -35.15f},
			{37.5f, -35.15f, 37.5f, -27.5f, 33, -27.35f, 33, -35.15f},
			{33, -27.35f, 37.5f, -27.5f, 25.85f, -21.8f, 20.5f, -19.5f, 7.75f, -14.85f, 11.6f, -18.7f, 15.95f, -21.95f, 20.8f, -24.5f, 26.1f, -26.3f},
			{5.1f, -11, 7.75f, -14.85f, 8.05f, -4.65f, 7.5f, 1.55f, 5.1f, 11.25f, 3.4f, 7.35f, 2.5f, 3.05f, 2.75f, -4.6f},
			{7.65f, 15.15f, 5.1f, 11.25f, 14.55f, 15.6f, 19.55f, 19.25f, 17.8f, 23.3f, 11.95f, 19.4f}, {9.1f, 30.5f, 15.25f, 35, 13.5f, 39.25f, 9.1f, 33},
			{13.5f, 39.25f, 15.25f, 35, 67.6f, 39.25f}, {15.25f, 35, 17.8f, 23.3f, 25.45f, 21.9f, 32.5f, 23.45f, 65.75f, 35, 67.6f, 39.25f},
			{71.85f, 32.5f, 67.6f, 39.25f, 65.75f, 35, 71.85f, 30.35f}, {60.9f, 19.8f, 58.45f, 21.4f, 58.75f, 15.6f, 61.6f, 12.6f, 65.05f, 15.85f},
			{58.75f, 15.6f, 58.45f, 21.4f, 53.7f, 19.3f}, {58.45f, 21.4f, 65.75f, 35, 47.9f, 21.9f, 53.7f, 19.3f}, {47.9f, 21.9f, 65.75f, 35, 40.05f, 23.45f},
			{40.05f, 23.45f, 65.75f, 35, 32.5f, 23.45f}, {25.45f, 21.9f, 17.8f, 23.3f, 19.55f, 19.25f}, {14.55f, 15.6f, 5.1f, 11.25f, 11, 11.55f},
			{11, 11.55f, 5.1f, 11.25f, 8.4f, 6.35f}, {8.4f, 6.35f, 5.1f, 11.25f, 7.5f, 1.55f}, {8.05f, -4.65f, 7.75f, -14.85f, 10.55f, -10.55f},
			{10.55f, -10.55f, 7.75f, -14.85f, 15, -15.6f}, {15, -15.6f, 7.75f, -14.85f, 20.5f, -19.5f}, {25.85f, -21.8f, 37.5f, -27.5f, 32.3f, -23.1f},
			{32.3f, -23.1f, 37.5f, -27.5f, 38.7f, -23.3f}, {38.7f, -23.3f, 37.5f, -27.5f, 44.85f, -22.45f},
			{44.85f, -22.45f, 37.5f, -27.5f, 43.25f, -27.05f, 50.65f, -25.2f, 51.95f, -24.7f, 50.4f, -20.65f},
			{-79.8f, -1.55f, -74, -4.9f, -67.2f, -6, -60.7f, -5.4f, -55.3f, -3.1f, -52.35f, -0.85f, -50, 1.85f, -49.15f, 4.95f, -49.15f, 8.65f,
				-51.2f, 13.15f, -55.5f, 16.8f, -60.4f, 19, -66.8f, 19.75f, -72.95f, 18.9f, -78.5f, 16.3f, -82.35f, 12.45f, -83.95f, 7.7f, -83.15f, 2.7f}}));
}

Helicopter::Helicopter(Level *level, DisplayObject *c) : GamePhysicsObject(level, c, HeliBody(level, c)) {
	hitPoints.assign(kHeliHit, kHeliHit + sizeof kHeliHit / sizeof *kHeliHit);
	sensor = level->CreateFixture(body, Materials::SENSOR, GeomType::POLYGON,
		Geom::Poly({{17.6f, -10.25f, 25.6f, -15.25f, 34.35f, -16.6f, 46.35f, -15.25f, 54.35f, -9.75f, 57.85f, -2, 56.85f, 6.15f, 51, 12.75f,
			39.75f, 16.15f, 29.5f, 16, 21.35f, 11.9f, 15.6f, 5.4f, 15, -2.5f}}));
	sensor->SetSensor(true);
	foot = level->CreateFixture(body, Materials::SENSOR, GeomType::POLYGON, Geom::Poly({{65.75f, 35, 67.6f, 39.25f, 13.5f, 39.25f, 15.25f, 35}}));
	foot->SetSensor(true);
	door = level->CreateBody(c, b2_dynamicBody, false, Mat(1.5f, 0.4f, 0), GeomType::POLYGON,
		Geom::Poly({{50.4f, -20.65f, 51.95f, -24.7f, 55.4f, -17.85f}, {55.4f, -17.85f, 51.95f, -24.7f, 59.6f, -14.5f},
			{59.6f, -14.5f, 51.95f, -24.7f, 57.05f, -22.1f, 61.5f, -18.95f, 65.5f, -15, 68.95f, -9.75f, 70.9f, -3.1f, 63.6f, -9.2f},
			{61.6f, 12.6f, 64.55f, 7.5f, 65.05f, 15.85f}, {64.55f, 7.5f, 65.85f, 2.1f, 68.65f, 10.7f, 65.05f, 15.85f},
			{65.85f, 2.1f, 65.55f, -3.8f, 70.9f, 3.7f, 68.65f, 10.7f}, {65.55f, -3.8f, 63.6f, -9.2f, 70.9f, -3.1f, 70.9f, 3.7f}}));
	level->CreateJoint(e_weldJoint, body, door, false, {door->GetPosition()});
	Turn(false, false);
	if (DisplayObject *x = part("backScrew")) x->goto_and_stop(60);
	if (DisplayObject *x = part("upScrew")) x->goto_and_stop(60);
	if (DisplayObject *x = part("door")) x->goto_and_stop(11);
}

DisplayObject *Helicopter::part(const char *name) const {
	static DisplayObject none;
	DisplayObject *x = clip->child(name);
	return x ? x : &none;
}

void Helicopter::IncrementTimers() {
	if (loseTimerFrames > 0) {
		loseTimerFrames--;
		if (loseTimerFrames == 0 && levelIn->status != LevelStatus::WIN) levelIn->status = LevelStatus::LOSE;
	}
}

void Helicopter::Kill() {
	if (!live) return;
	Turn(false, false);
	live = false;
	levelIn->DestroyBody(body);
	clip->goto_and_stop("kill");
	loseTimerFrames = 76;
	SOUND.Play("FxHelDie");
	if (channel) audio::stop(channel);
	channel = 0;
}

void Helicopter::Turn(bool on, bool sound) {
	if (on && live) {
		control = true;
		levelIn->SetSensor(door, false);
		part("door")->goto_and_play("close");
		levelIn->player->control = false;
		if (sound) SOUND.Play("FxHelClose");
	}
	if (!on) {
		control = false;
		if (!levelIn->Dead(door)) levelIn->SetSensor(door, true);
		part("door")->goto_and_play("open");
		levelIn->player->control = true;
		clip->goto_and_stop("fly");
		part("backScrew")->goto_and_play("right stop");
		part("upScrew")->goto_and_play("up stop");
		if (sound) SOUND.Play("FxHelOpen");
		if (channel) audio::stop(channel);
		channel = 0;
	}
}

void Helicopter::Update() {
	GamePhysicsObject::Update();
	if (channel && !SOUND.playing(channel)) channel = 0; // (channelComplite)
	if (control && !levelIn->Dead(body)) {
		bool l = KEYS.left, r = KEYS.right, u = KEYS.up;
		b2Vec2 v = body->GetLinearVelocity();
		float w = body->GetAngularVelocity();
		if (l && !r && !hos) {
			if (v.x > -MAX_VX) v.x -= AX;
			if (w > -1.5f * MAX_VA) w -= 2 * AA;
		} else if (r && !l && !hos) {
			if (v.x < MAX_VX) v.x += AX;
			if (w < MAX_VA) w += AA;
		} else if (r && l) {
			w *= STOP_K;
		} else if (!r && !l) {
			w *= SLOW_K;
		}
		LeftPress = RightPress = UpPress = LeftRelease = RightRelease = UpRelease = false;
		if (l && !Left && !hos) LeftPress = true;
		if (r && !Right && !hos) RightPress = true;
		if (u && !Up) UpPress = true;
		if (!l && Left) LeftRelease = true;
		if (!r && Right) RightRelease = true;
		if (!u && Up) UpRelease = true;
		Left = l && !hos;
		Right = r && !hos;
		Up = u;
		DisplayObject *back = part("backScrew"), *up = part("upScrew");
		if (LeftPress || (Left && RightRelease)) back->goto_and_play("left start");
		if (RightPress || (Right && LeftRelease)) back->goto_and_play("right start");
		// (the original's "label == a || 'b'" was always true)
		if (LeftRelease && !Right) back->goto_and_play("left stop");
		if (RightRelease && !Left) back->goto_and_play("right stop");
		if (Left && Right && back->current_label() != "right stop") back->goto_and_play("right stop");
		if (UpPress) up->goto_and_play("up start");
		if (Up && !channel) channel = SOUND.Play("FxHelWork");
		if (UpRelease) {
			up->goto_and_play("up stop");
			if (channel) audio::stop(channel);
			channel = 0;
		}
		w -= 0.3f * body->GetAngle();
		if (u && v.y > -MAX_VY) v.y -= AY;
		body->SetLinearVelocity(v);
		body->SetAngularVelocity(w);
	}
	if (control && levelIn->player->condition == PlayerCondition::WATER) {
		Turn(false);
		loseTimerFrames = 76;
	}
	if (health < 0) Kill();
	if (live && levelIn->player->live) {
		bool pih0 = pih, hos0 = hos;
		pih = sensor->TestPoint(levelIn->player->body->GetPosition());
		hos = false;
		for (b2Fixture *f : airStops)
			if (levelIn->contactListener.Touch(foot, f)) hos = true;
		if (hos && pih && !pih0) Turn(true);
		if (pih && !hos0 && hos) Turn(false);
	}
}

bool Helicopter::HitTest(GameObject *o, bool shape) const {
	for (size_t i = 0; i + 1 < hitPoints.size(); i += 2) {
		float gx, gy;
		clip->local_to_global(hitPoints[i], hitPoints[i + 1], gx, gy);
		if (o->clip->hit_test_point(gx, gy, shape)) return true;
	}
	return false;
}

// ------------------------------------------------------------------------------------------------ Level
int Level::checkPoint = 0, Level::score = 0;
std::vector<std::string> Level::takenStars;

Level::Level(Library *l, int n) : lib(l), number(n) {
	char cls[32];
	snprintf(cls, sizeof cls, "Levels.Level_%d", n);
	m_sprite = DisplayObject::create_class(lib, cls);
	if (!m_sprite) m_sprite = new DisplayObject();
	graphics = new rb2::Graphics();
	m_sprite->add_child_at(graphics, 0);
}

Level::~Level() {
	for (GameObject *o : gameObjects) delete o;
	for (GameObject *o : destroyed_) delete o;
	delete world;
	for (BodyData *d : datas_) delete d;
	for (BuoyancyController *c : controllers_) delete c;
	for (DisplayObject *o : removed_) delete o;
	delete m_sprite;
}

DisplayObject *Level::C(const std::string &name) {
	// two instances by one name (level 6's stoper2): the property the timeline sets is the last one placed, as in Flash
	for (int i = m_sprite->num_children() - 1; i >= 0; i--)
		if (m_sprite->child_at(i)->name == name) return m_sprite->child_at(i);
	for (DisplayObject *o : removed_)
		if (o->name == name) return o;
	return nullptr;
}

void Level::Remove(DisplayObject *o) {
	if (!o || !o->parent) return;
	o->parent->detach_child(o);
	removed_.push_back(o);
}

Rect Level::BoundsInLevel(DisplayObject *o) const {
	Rect b = o->local_bounds();
	Matrix m = o->matrix();
	for (DisplayObject *p = o->parent; p && p != m_sprite; p = p->parent) m = p->matrix() * m;
	float xs[4], ys[4];
	m.apply(b.x0, b.y0, xs[0], ys[0]);
	m.apply(b.x1, b.y0, xs[1], ys[1]);
	m.apply(b.x1, b.y1, xs[2], ys[2]);
	m.apply(b.x0, b.y1, xs[3], ys[3]);
	Rect r = {xs[0], ys[0], xs[0], ys[0]};
	for (int i = 1; i < 4; i++) {
		r.x0 = std::min(r.x0, xs[i]);
		r.y0 = std::min(r.y0, ys[i]);
		r.x1 = std::max(r.x1, xs[i]);
		r.y1 = std::max(r.y1, ys[i]);
	}
	return r;
}

void Level::Init() {
	world = new b2World(b2Vec2(0, PHYS_GRAVITY), true);
	world->SetContactListener(&contactListener);
	b2BodyDef gd; // Box2DFlash's ground body: static, at the origin, no shapes
	ground = world->CreateBody(&gd);
	BodyData *gud = new BodyData();
	datas_.push_back(gud);
	ground->SetUserData(gud);
	CreateFrame();
	player = CreateObject(new Player(this, C("playerMC")));
	player->control = true;
	if (DisplayObject *e = C("exit")) exitObject = CreateObject(new Exit(this, e));
	for (int i = 1; i <= 50; i++) {
		DisplayObject *c = C("checkPoint" + std::to_string(i));
		if (!c) break;
		CreateObject(new CheckPoint(this, c, i));
		if (i <= checkPoint) c->goto_and_stop(20);
		if (i == checkPoint) {
			player->body->SetTransform(b2Vec2(c->x() / PHYS_SCALE, c->y() / PHYS_SCALE), player->body->GetAngle());
			player->Update(); // (as the original: a first Condition and Control too)
		}
	}
	for (int i = 1; i <= 50; i++) {
		DisplayObject *hint = C("screenHint" + std::to_string(i)), *screen = C("screen" + std::to_string(i));
		if (!hint || !screen) break;
		screens.push_back({BoundsInLevel(hint), BoundsInLevel(screen)});
		Remove(hint);
		Remove(screen);
	}
	screenIn = number == 15 ? 0 : -1;
	MoveCamera(false);
	for (int i = 1; i <= 50; i++) {
		DisplayObject *c = C("silverStar" + std::to_string(i));
		if (!c) break;
		if (std::find(takenStars.begin(), takenStars.end(), c->name) == takenStars.end()) CreateObject(new Star(this, c, 10, "FxSilverStar"));
		else Remove(c);
	}
	for (int i = 1; i <= 50; i++) {
		DisplayObject *c = C("goldStar" + std::to_string(i));
		if (!c) break;
		if (std::find(takenStars.begin(), takenStars.end(), c->name) == takenStars.end()) CreateObject(new Star(this, c, 50, "FxGoldStar"));
		else Remove(c);
	}
}

void Level::CreateFrame() {
	DisplayObject *f = C("levelFrame");
	frame = f ? BoundsInLevel(f) : Rect{0, 0, (float)WIDTH, (float)HEIGHT};
	Remove(f);
	float h = frame.y1 - frame.y0, w = frame.x1 - frame.x0;
	auto wall = Geom::Poly({{0, -3 * h, 20, -3 * h, 20, 3 * h, 0, 3 * h}});
	CreateBody2(frame.x0 - 20, frame.y0, 0, b2_staticBody, Materials::NONE, GeomType::POLYGON, wall);
	rightFrameBody = CreateBody2(frame.x0 + w, frame.y0, 0, b2_staticBody, Materials::NONE, GeomType::POLYGON, wall);
}

b2Body *Level::CreateBody2(float x, float y, float angle, b2BodyType type, Mat m, int geomType, const Geom &g) {
	b2BodyDef bd;
	bd.type = type;
	bd.position.Set(x / PHYS_SCALE, y / PHYS_SCALE);
	bd.angle = angle * (PI / 180);
	BodyData *ud = new BodyData();
	datas_.push_back(ud);
	bd.userData = ud;
	b2Body *b = world->CreateBody(&bd);
	CreateFixture(b, m, geomType, g);
	return b;
}

b2Fixture *Level::CreateFixture(b2Body *b, Mat m, int geomType, const Geom &g) {
	b2FixtureDef fd;
	fd.density = m.density;
	fd.friction = m.friction;
	fd.restitution = m.restitution;
	const float *d = g.data;
	b2Fixture *last = nullptr;
	if (geomType == GeomType::CIRCLE || d[0] < 0) {
		b2CircleShape cs;
		cs.m_radius = d[1] / PHYS_SCALE / 2;
		cs.m_p.Set(d[2] / PHYS_SCALE, d[3] / PHYS_SCALE);
		fd.shape = &cs;
		return b->CreateFixture(&fd);
	}
	int parts = (int)d[0];
	const float *p = d + 1;
	for (int i = 0; i < parts; i++) {
		int n = (int)p[0];
		b2Vec2 v[b2_maxPolygonVertices];
		for (int k = 0; k < n && k < b2_maxPolygonVertices; k++) v[k].Set(p[1 + 2 * k] / PHYS_SCALE, p[2 + 2 * k] / PHYS_SCALE);
		b2PolygonShape ps;
		ps.Set(v, std::min(n, (int)b2_maxPolygonVertices));
		fd.shape = &ps;
		last = b->CreateFixture(&fd);
		p += 1 + 2 * n;
	}
	return last;
}

b2Body *Level::CreateBody(DisplayObject *clip, b2BodyType type, bool object, Mat m, int geomType, const Geom &g) {
	b2Body *b = CreateBody2(clip->x(), clip->y(), clip->rotation(), type, m, geomType, g);
	if (object) CreateObject(new GamePhysicsObject(this, clip, b));
	UD(b)->clip = clip;
	return b;
}

b2Joint *Level::CreateJoint(b2JointType type, b2Body *a, b2Body *b, bool collide, std::initializer_list<JA> args) {
	std::vector<JA> p(args);
	b2Joint *j = nullptr;
	switch (type) {
	case e_distanceJoint: {
		b2DistanceJointDef d;
		d.Initialize(a, b, p[0].v, p[1].v);
		d.collideConnected = collide;
		j = world->CreateJoint(&d);
		break;
	}
	case e_revoluteJoint: {
		b2RevoluteJointDef d;
		d.Initialize(a, b, p[0].v);
		d.collideConnected = collide;
		j = world->CreateJoint(&d);
		break;
	}
	case e_prismaticJoint: {
		b2PrismaticJointDef d;
		d.Initialize(a, b, p[0].v, p[1].v);
		d.collideConnected = collide;
		j = world->CreateJoint(&d);
		break;
	}
	case e_weldJoint: {
		b2WeldJointDef d;
		d.Initialize(a, b, p[0].v);
		d.collideConnected = collide;
		j = world->CreateJoint(&d);
		break;
	}
	case e_pulleyJoint: {
		b2PulleyJointDef d;
		d.Initialize(a, b, b2Vec2(a->GetPosition().x, a->GetWorldCenter().y - p[0].n / PHYS_SCALE),
			b2Vec2(b->GetPosition().x, b->GetWorldCenter().y - p[1].n / PHYS_SCALE), a->GetPosition(), b->GetPosition(), p[2].n);
		d.collideConnected = collide;
		j = world->CreateJoint(&d);
		break;
	}
	case e_frictionJoint: {
		b2FrictionJointDef d;
		d.Initialize(a, b, p[0].v);
		d.collideConnected = collide;
		j = world->CreateJoint(&d);
		break;
	}
	default:
		break;
	}
	return j;
}

void Level::SetCollide(std::initializer_list<b2Body *> bodies, int group, unsigned category, unsigned mask) {
	for (b2Body *b : bodies) {
		for (b2Fixture *f = b->GetFixtureList(); f; f = f->GetNext()) {
			b2Filter fd = f->GetFilterData();
			fd.groupIndex = (int16)group;
			fd.categoryBits = (uint16)category;
			fd.maskBits = (uint16)mask;
			f->SetFilterData(fd);
		}
	}
}

void Level::SetSensor(b2Body *b, bool on) {
	for (b2Fixture *f = b->GetFixtureList(); f; f = f->GetNext()) f->SetSensor(on);
}

b2Body *Level::GetBodyAtPoint(b2Vec2 point, bool includeStatic) {
	struct CB : b2QueryCallback {
		Level *L;
		b2Vec2 p;
		bool includeStatic;
		b2Body *found = nullptr;
		bool ReportFixture(b2Fixture *f) override {
			b2Body *b = f->GetBody();
			if (b != L->ground && (b->GetType() != b2_staticBody || includeStatic)) {
				if (f->GetShape()->TestPoint(b->GetTransform(), p)) {
					found = b;
					return false;
				}
			}
			return true;
		}
	} cb;
	cb.L = this;
	cb.p = point;
	cb.includeStatic = includeStatic;
	b2AABB aabb;
	aabb.lowerBound.Set(point.x - 0.001f, point.y - 0.001f);
	aabb.upperBound.Set(point.x + 0.001f, point.y + 0.001f);
	world->QueryAABB(&cb, aabb);
	return cb.found;
}

BuoyancyController *Level::AddController() {
	controllers_.push_back(new BuoyancyController());
	return controllers_.back();
}

void Level::DestroyBody(b2Body *b) {
	if (!b || Dead(b)) return;
	for (BuoyancyController *c : controllers_) c->RemoveBody(b);
	// the contacts it had end (EndContact) as the world destroys them
	world->DestroyBody(b);
	dead_.insert(b);
}

void Level::DestroyJoint(b2Joint *&j) {
	if (!j) return;
	world->DestroyJoint(j);
	j = nullptr;
}

void Level::DestroyObject(GameObject *o) {
	auto it = std::find(gameObjects.begin(), gameObjects.end(), o);
	if (it == gameObjects.end()) return;
	gameObjects.erase(it);
	if (o->clip && o->clip->parent == m_sprite) Remove(o->clip);
	if (GamePhysicsObject *p = dynamic_cast<GamePhysicsObject *>(o))
		if (p->body) DestroyBody(p->body);
	destroyed_.push_back(o); // deleted with the level (its Update may be running)
}

void Level::Lose() {
	if (status == LevelStatus::PLAY && winTimerFrames == 0 && loseTimerFrames == 0) {
		player->control = false;
		loseTimerFrames = 23;
	}
}

void Level::Win() {
	if (status == LevelStatus::PLAY && winTimerFrames == 0 && loseTimerFrames == 0) {
		isEnd = true;
		player->control = false;
		winTimerFrames = 47;
		if (onWin) onWin(number);
	}
}

void Level::IncrementTimers() {
	if (player) player->IncrementTimers();
	if (winTimerFrames > 0) {
		winTimerFrames--;
		if (winTimerFrames == 0 && status != LevelStatus::LOSE) status = LevelStatus::WIN;
	}
	if (loseTimerFrames > 0) {
		loseTimerFrames--;
		if (loseTimerFrames == 0 && status != LevelStatus::WIN) status = LevelStatus::LOSE;
	}
}

void Level::Update() {
	for (BuoyancyController *c : controllers_) c->Step(world); // (b2World.Solve stepped them, after Collide)
	world->Step(PHYS_TIMESTEP, PHYS_ITERATIONS, PHYS_ITERATIONS);
	world->ClearForces();
	graphics->clear();
	// (an object leaving the list skips the next one this frame, as the original's loop did)
	for (size_t i = 0; i < gameObjects.size(); i++) gameObjects[i]->Update();
	for (b2Joint *j = world->GetJointList(); j; j = j->GetNext()) DrawJoint(j);
	MoveCamera(screenTween);
	if (!player->live || player->fall) Lose();
	firstUpdate = false;
}

void Level::DashedLine(float x0, float y0, float x1, float y1, float offset) {
	// silin's Draw.dashedLine: dashes of 6, gaps of 8, shifted by offset (0..1 of a period)
	const float GAP = 8, DASH = 6;
	offset = std::fmod(offset, 1.0f);
	if (offset < 0) offset += 1;
	const unsigned col = 0xFFCC9900;
	bool drawing = false;
	float d = offset * (GAP + DASH), len = std::sqrt((x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0));
	float a = std::atan2(y1 - y0, x1 - x0), c = std::cos(a), s = std::sin(a);
	float px = x0, py = y0;
	if (d > GAP) graphics->line(x0, y0, x0 + (d - GAP) * c, y0 + (d - GAP) * s, 2, col);
	while (d < len) {
		float x = x0 + d * c, y = y0 + d * s;
		if (drawing) {
			graphics->line(px, py, x, y, 2, col);
			d += GAP;
		} else {
			px = x;
			py = y;
			d += DASH;
		}
		drawing = !drawing;
	}
	if (drawing) graphics->line(px, py, x1, y1, 2, col);
}

void Level::DrawJoint(b2Joint *j) {
	b2Vec2 a = j->GetAnchorA(), b = j->GetAnchorB();
	const unsigned brown = 0xFF64422D;
	const float S = PHYS_SCALE;
	if (j->GetType() == e_distanceJoint) {
		graphics->line(a.x * S, a.y * S, b.x * S, b.y * S, 4, brown);
		DashedLine(a.x * S, a.y * S, b.x * S, b.y * S, 0);
	} else if (j->GetType() == e_pulleyJoint) {
		b2PulleyJoint *p = (b2PulleyJoint *)j;
		b2Vec2 ga = p->GetGroundAnchorA(), gb = p->GetGroundAnchorB();
		graphics->line(ga.x * S, ga.y * S, a.x * S, a.y * S, 4, brown);
		graphics->line(gb.x * S, gb.y * S, b.x * S, b.y * S, 4, brown);
		graphics->line(ga.x * S, ga.y * S, gb.x * S, gb.y * S, 4, brown);
		pulleySpeed -= j->GetBodyA()->GetLinearVelocity().y / 10;
		DashedLine(a.x * S, a.y * S, ga.x * S, ga.y * S);
		DashedLine(ga.x * S, ga.y * S, gb.x * S, gb.y * S, pulleySpeed);
		DashedLine(b.x * S, b.y * S, gb.x * S, gb.y * S);
	}
}

void Level::MoveCamera(bool tween) {
	float x = 0, y = 0;
	float px = player->clip->x(), py = player->clip->y();
	if (number != 16) x = -px + WIDTH / 2.0f;
	if (number != 12 && number != 18 && number != 8 && number != 20) y = -py + HEIGHT / 2.0f;
	if (number == 16 && y > 910) y = 910;
	int before = screenIn;
	screenIn = -1;
	for (size_t i = 0; i < screens.size(); i++) {
		const Rect &h = screens[i].first, &s = screens[i].second;
		if (px > h.x0 && px < h.x1 && py < h.y1 && py > h.y0) {
			if (number != 15) x = -(s.x0 + (s.x1 - s.x0) / 2) + WIDTH / 2.0f;
			y = -(s.y0 + (s.y1 - s.y0) / 2) + HEIGHT / 2.0f;
			screenIn = (int)i;
		}
	}
	if (before != screenIn) {
		screenTween = true;
		tween = true;
	}
	if (x + frame.x0 > 0) x = -frame.x0;
	if (x + frame.x1 < WIDTH) x = WIDTH - frame.x1;
	if (y + frame.y1 < HEIGHT) y = HEIGHT - frame.y1;
	float cx = m_sprite->x(), cy = m_sprite->y();
	float dist = std::sqrt((x - cx) * (x - cx) + (y - cy) * (y - cy));
	if (!player->live) return;
	if (tween) {
		// Tweener.addTween(this, {x, y, time: dist / cameraSpeed, transition: "linear"})
		cam_.on = true;
		cam_.x0 = cx;
		cam_.y0 = cy;
		cam_.x1 = x;
		cam_.y1 = y;
		cam_.frames = (int)std::lround(dist / cameraSpeed * 30);
		cam_.t = 0;
	} else if (!cam_.on) {
		m_sprite->set_x(x);
		m_sprite->set_y(y);
	}
}

void Level::TweenCamera() {
	if (!cam_.on) return;
	cam_.t++;
	float k = cam_.frames <= 0 ? 1 : std::min(1.0f, (float)cam_.t / cam_.frames);
	m_sprite->set_x(cam_.x0 + (cam_.x1 - cam_.x0) * k);
	m_sprite->set_y(cam_.y0 + (cam_.y1 - cam_.y0) * k);
	if (k >= 1) cam_.on = false;
}

} // namespace rb3
