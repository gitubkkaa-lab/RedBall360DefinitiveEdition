// Red Ball 4 Volume 1 (Flash): Levels/Level.as, the characters (§_-Cz§, §_-Mn§, §_-1E§, §_-3Y§, §_-2N§, §_-Nl§),
// the water (§_-KU§), the stars (§_-38§), the pits (§_-C7§), the sounds (§_-48§) and Box2DFlash's
// b2BuoyancyController, in C++.
#include "level.h"
#include "../engine/audio.h"
#include "../engine/platform.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace rb4f {

static const float PI = 3.14159265358979f;
static const float MIN_VALUE = 0; // Number.MIN_VALUE (5e-324): zero, for a float
static float rnd() { return (float)rand() / ((float)RAND_MAX + 1); }

// ------------------------------------------------------------------------------------------------ sounds
Sounds SOUND;
Keys KEYS;
int VOLUME = 1;
const char *LibName() { return VOLUME == 2 ? "rb4f2" : "rb4f"; }

int Sounds::Load(const std::string &id) {
	for (auto &p : sounds_)
		if (p.first == id) return p.second;
	int s = audio::load(std::string(LibName()) + "/sounds/" + id + ".wav");
	if (s) sounds_.push_back({id, s});
	return s;
}

void Sounds::Play(const std::string &id) {
	if (!ON) return;
	if (int s = Load(id)) audio::play(s, 1, 1);
}

void Sounds::Jump() { Play("PlayerJump" + std::to_string(1 + (int)(rnd() * 3))); }

// §_-GF§/§_-y§: the music; the game's three loops follow one another (§_-2G§), the boss's starts again
void Sounds::Music(const std::string &id, bool loop) {
	if (music_ == id) return;
	music_ = id;
	loop_ = loop;
	volume_ = 0.8f;
	fade_ = 0;
	audio::stream_play(std::string(LibName()) + "/sounds/" + id + ".wav", volume_, loop);
}

int Sounds::PlayAt(const std::string &id, float ms, bool loop) {
	if (!ON) return 0;
	int s = Load(id);
	return s ? audio::play(s, 1, loop ? 0 : 1, (int)(std::max(0.0f, ms) * 48)) : 0;
}

void Sounds::Stop(int &channel) {
	if (channel) audio::stop(channel);
	channel = 0;
}

void Sounds::Volume(int channel, float v) {
	if (channel) audio::set_volume(channel, v);
}

void Sounds::StopMusic() {
	audio::stream_stop();
	music_.clear();
	fade_ = 0;
}

void Sounds::Fade(float seconds) {
	if (!music_.empty()) fade_ = std::max(seconds, DT);
}

void Sounds::Unload() {
	StopMusic();
	for (auto &p : sounds_) audio::unload(p.second);
	sounds_.clear();
}

void Sounds::Update() {
	audio::stream_update();
	if (fade_ > 0) {
		volume_ -= 0.8f * DT / fade_;
		if (volume_ <= 0) {
			StopMusic();
			return;
		}
		audio::stream_volume(volume_);
	}
	if (!music_.empty() && !loop_ && audio::stream_done()) {
		std::string id = music_;
		music_.clear();
		if (id.compare(0, 6, "InGame") == 0) {
			int n = id[6] - '0';
			// (Volume 2 has one: InGame4, again)
			Music(VOLUME == 2 ? id : "InGame" + std::to_string(n + 1 <= 3 ? n + 1 : 1), false);
		} else if (id == "Boss") {
			Music("Boss", true); // (the original: again from 32.4 s, its loop)
		}
	}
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


// ------------------------------------------------------------------------------------------------ shapes
// the level code's array literals: [[x,y],...] (a chain of edges), [[[x,y],...],...] (polygons), [d] (a circle)
struct Arr {
	bool leaf = false;
	float v = 0;
	std::vector<Arr> a;
};
static Arr parse(const char *&p) {
	Arr r;
	while (*p == ' ' || *p == '\n' || *p == '\t' || *p == '(') p++;
	if (*p == '[') {
		p++;
		for (;;) {
			while (*p == ' ' || *p == ',' || *p == '\n' || *p == '\t' || *p == ')' || *p == '(') p++;
			if (*p == ']' || !*p) break;
			r.a.push_back(parse(p));
		}
		if (*p == ']') p++;
		while (*p == ')') p++;
	} else {
		char *e;
		r.leaf = true;
		r.v = strtof(p, &e);
		p = e == p ? p + 1 : e;
		while (*p == ')') p++;
	}
	return r;
}
static std::vector<b2Vec2> points(const Arr &a) {
	std::vector<b2Vec2> v;
	for (const Arr &p : a.a)
		if (p.a.size() >= 2) v.push_back(b2Vec2(p.a[0].v / SCALE, p.a[1].v / SCALE));
	return v;
}

// ------------------------------------------------------------------------------------------------ Object
Object::Object(Level *l, DisplayObject *s) : sprite(s), level(l) {}

void Object::SetBody(b2Body *b) {
	body = b;
	if (b) UD(b)->object = this;
}

void Object::Update() {
	if (sprite && body) {
		sprite->set_x(body->GetPosition().x * SCALE);
		sprite->set_y(body->GetPosition().y * SCALE);
		sprite->set_rotation(std::fmod(body->GetAngle() * 180 / PI, 360.0f));
	}
}

static bool touching(b2Contact *c) { return c->IsTouching() && c->IsEnabled(); }
static bool sensor(b2Contact *c) { return c->GetFixtureA()->IsSensor() || c->GetFixtureB()->IsSensor(); }
template <class T> static T *object_of(b2Body *b) {
	BodyData *d = b ? UD(b) : nullptr;
	return d ? dynamic_cast<T *>(d->object) : nullptr;
}
static bool frame_label_is(DisplayObject *o, const char *label) { // currentFrameLabel
	int f = o->label_frame(label);
	return f && f == o->current_frame();
}

// ------------------------------------------------------------------------------------------------ Character
Character::Character(Level *l, DisplayObject *s) : Object(l, s) { sprite->goto_and_stop("base"); }

void Character::Update() {
	Object::Update();
	b2Vec2 low(0, 0);
	bool any = false, wl = false, wr = false, ceil = false, floor = false;
	if (alive) {
		float impulse = 0;
		wallLeft = wallRight = slopeLeft = slopeRight = false;
		for (b2ContactEdge *e = body->GetContactList(); e; e = e->next) {
			b2Contact *c = e->contact;
			if (!touching(c) || sensor(c) || object_of<Player>(e->other)) continue;
			// (Volume 2: the player stands on no button and no box)
			if (VOLUME == 2 && dynamic_cast<Player *>(this) && (object_of<Button>(e->other) || object_of<Enemy>(e->other))) continue;
			b2WorldManifold wm;
			c->GetWorldManifold(&wm);
			b2Vec2 n = wm.normal;
			if (c->GetFixtureA()->GetBody() == body) n = -n;
			float a = -std::atan2(n.y, n.x) * 180 / PI - 90;
			if (a < -180) a += 360;
			if (n.y < low.y) low = n;
			any = true;
			if (a < -75) wallLeft = true;
			if (a > 75) wallRight = true;
			if (a < -45 && a > -135) wl = true;
			if (a > 45 && a < 135) wr = true;
			if (std::fabs(a) >= 135) ceil = true;
			if (std::fabs(a) <= 45) floor = true;
			if (a < -SLOPE && a > -90) slopeLeft = true;
			if (a > SLOPE && a < 90) slopeRight = true;
			if (!object_of<Character>(e->other)) impulse += std::fabs(c->GetManifold()->points[0].normalImpulse);
		}
		if (((wl && wr) || (ceil && floor)) && impulse > crushImpulse) Crush();
	}
	if (alive) {
		body->GetFixtureList()->SetFriction(friction);
		body->SetAngularDamping(0);
		steepLeft = steepRight = landedNow = false;
		if (any) {
			float a = std::fabs(std::atan2(low.y, low.x) * 180 / PI + 90);
			if (a <= MAX_GROUND) {
				landedNow = condition == AIR;
				steepLeft = a < -45; // (never: the original's)
				steepRight = a > 45;
				condition = LAND;
			} else {
				condition = AIR;
				body->GetFixtureList()->SetFriction(0);
				if (std::fabs(body->GetAngularVelocity()) > maxSpin) body->SetAngularDamping(0.5f);
			}
		} else {
			condition = AIR;
		}
		if (!control) left = right = up = false;
		float speed = body->GetLinearVelocity().Length(), vx = body->GetLinearVelocity().x;
		if (condition == LAND && !(steepLeft || steepRight)) {
			float f = landForce;
			if ((vx > 0 && right) || (vx < 0 && left)) {
				if (speed > softSpeed) f *= 1 - (speed - softSpeed) / (maxSpeed - softSpeed);
				if (f < 0) f = 0;
			}
			if (left) ApplyForce(b2Vec2(low.y * f, -low.x * f));
			if (right) ApplyForce(b2Vec2(-low.y * f, low.x * f));
			if (up) Jump();
		}
		if (jumpTimer > 0) jumpTimer -= DT;
		if (kickTimer > 0) kickTimer -= DT;
		if (condition == AIR) {
			if (left && (vx >= 0 || (vx < 0 && vx > -airMaxVx))) ApplyForce(b2Vec2(-airForce, 0));
			if (right && (vx <= 0 || (vx > 0 && vx < airMaxVx))) ApplyForce(b2Vec2(airForce, 0));
		}
		if (left && body->GetAngularVelocity() > -maxSpin) ApplyTorque(-torque);
		if (right && body->GetAngularVelocity() < maxSpin) ApplyTorque(torque);
	}
	if (bubble) {
		bubble->set_x(sprite->x());
		bubble->set_y(sprite->y());
	}
}

void Character::Jump() {
	jumped = false;
	if (jumpTimer <= 0) {
		float vy = body->GetLinearVelocity().y, k = 1;
		if (vy < jumpVy0) k = 1 - 0.5f * (vy - jumpVy0) / (jumpVy1 - jumpVy0);
		if (k < 0.5f) k = 0.5f;
		if (VOLUME == 2) {
			// LiveObject.§"2§: the player by an impulse (but in three places: a speed, as the others)
			body->SetAwake(true);
			bool impulse = dynamic_cast<Player *>(this) != nullptr;
			float x = sprite->x();
			if ((level->id == 4 && x > -1050 && x < -550) || (level->id == 9 && x > 400 && x < 900) || (level->id == 13 && x > -600 && x < -200))
				impulse = false;
			if (impulse) ApplyImpulse(b2Vec2(0, -jumpImpulse * k));
			else body->SetLinearVelocity(b2Vec2(body->GetLinearVelocity().x, -jumpImpulse * k));
			jumpTimer = jumpWait;
		} else {
			ApplyImpulse(b2Vec2(0, -jumpImpulse * k));
			jumpTimer = 0.1f;
		}
		jumped = true;
	}
}

void Character::ApplyImpulse(b2Vec2 v) { body->ApplyLinearImpulse(body->GetMass() * v, body->GetWorldCenter()); }
void Character::ApplyForce(b2Vec2 v) { body->ApplyForce(body->GetMass() * v, body->GetWorldCenter()); }
void Character::ApplyTorque(float t) { body->ApplyTorque(t * body->GetMass()); }

void Character::Die() { alive = false; }

void Character::Kill() {
	if (alive) {
		level->DestroyBody(body);
		body = nullptr;
		sprite->set_rotation(0);
		sprite->goto_and_play("die");
	}
	Die();
}

void Character::Crush() { Kill(); }

void Character::Drawn() {
	if (alive) {
		sprite->goto_and_play("water");
		bubble = DisplayObject::create_class(level->lib, VOLUME == 2 ? "Bubbles" : "_-FM");
		if (bubble) {
			bubble->set_x(sprite->x());
			bubble->set_y(sprite->y());
			if (VOLUME == 2) level->sprite->add_child_at(bubble, level->sprite->child_index(level->player->sprite) + 1);
			else level->sprite->add_child(bubble);
		}
	}
	Die();
}

void Character::Fall() { Die(); }

void Character::Kick() { kickTimer = KICK_TIME; }

void Character::WasKicked() {
	if (Hurt()) health -= 10;
	if (health <= 0) {
		Kill();
	} else {
		if (!frame_label_is(sprite, "pine")) sprite->goto_and_play("pine");
		kickTimer = KICK_TIME;
	}
}

// ------------------------------------------------------------------------------------------------ Player
int Player::drowned = 0, Player::fallen = 0;

Player::Player(Level *l, DisplayObject *s) : Character(l, s) {
	health = 30;
	maxSpeed = 11;
	softSpeed = 7;
	landForce = 35.8f;
	airMaxVx = 4;
	airForce = 21.5f;
	maxSpin = 10;
	torque = 5.7f;
	jumpImpulse = 9.55f;
	crushImpulse = 20;
	SetBody(level->CreateSpriteBody(sprite, b2_dynamicBody, {density, friction, restitution}, false, Shape::CIRCLE, "[40]"));
	body->SetBullet(true);
}

void Player::Update() {
	int cond0 = condition;
	bool up0 = up;
	if (alive) {
		left = KEYS.left;
		right = KEYS.right;
		up = KEYS.up;
	}
	Character::Update();
	if (!alive) return;
	if (sprite->current_label() == "base") {
		if (rnd() < 1.0f / 5 / FPS) sprite->goto_and_play("blink");
		if (VOLUME == 1 && !left && !right && !up && sprite->current_label() == "base" && body->GetLinearVelocity().Length() < 2)
			if (rnd() < 1.0f / 5 / FPS) sprite->goto_and_play("look_around");
	}
	if (condition == AIR && cond0 == LAND && !up0) coyote_ = 0.2f;
	if (up && coyote_ > 0 && kickCooldown_ <= 0) {
		coyote_ = 0;
		Jump();
	}
	if (coyote_ > 0) coyote_ -= DT;
	if (kickCooldown_ > 0) kickCooldown_ -= DT;
	body->SetAngularDamping(condition == LAND && !left && !right ? 1.5f : 0);
	if (up && slopeLeft && slopeRight) Jump();
	if (kickTimer > 0) return;
	for (b2ContactEdge *e = body ? body->GetContactList() : nullptr; e && body; e = e->next) {
		b2Contact *c = e->contact;
		if (!touching(c) || sensor(c)) continue;
		Enemy *en = object_of<Enemy>(e->other);
		if (!en || !en->alive || en->kickTimer > 0) continue;
		kickDirection = body->GetPosition().x > en->body->GetPosition().x ? 1 : -1;
		Boss *boss = dynamic_cast<Boss *>(en);
		BossBox *bb = dynamic_cast<BossBox *>(en);
		bool hurts = VOLUME == 2 ? (!bb && body->GetPosition().y > en->body->GetPosition().y - DIAMETER / 3 / SCALE) || (bb && bb->mood == BossBox::FURIOUS)
		                         : (!boss && body->GetPosition().y > en->body->GetPosition().y - DIAMETER / 2 / SCALE) || (boss && boss->mood == Boss::FURIOUS);
		if (hurts) {
			WasKicked();
			en->Kick();
			TaranBox *t = dynamic_cast<TaranBox *>(en);
			if (!alive && t && t->angry() && VOLUME == 1) Achievement(level, 10);
			if (!alive && dynamic_cast<Ninja *>(en) && VOLUME == 2) Achievement(level, 10);
		} else {
			Kick();
			en->WasKicked();
		}
		kickCooldown_ = 1;
		if (!body) break;
	}
}

void Player::Jump() {
	if (jumpTimer <= 0) SOUND.Jump();
	Character::Jump();
}

void Player::Kick() {
	SOUND.Jump();
	body->SetLinearVelocity(b2Vec2(body->GetLinearVelocity().x, -8));
	Character::Kick();
}

void Player::WasKicked() {
	SOUND.Play("PlayerDamage");
	body->SetLinearVelocity(b2Vec2(kickDirection * 5.0f, -7));
	Character::WasKicked();
}

void Player::Drawn() {
	if (alive) {
		SOUND.Play("PlayerDrown");
		level->delay = 1;
		level->Lose();
		if (++drowned == 5) Achievement(level, 11);
	}
	Character::Drawn();
}

void Player::Kill() {
	if (alive) {
		SOUND.Play("PlayerAngel");
		level->delay = 1.5f;
		level->Lose();
	}
	Character::Kill();
}

void Player::Fall() {
	if (alive) {
		SOUND.Play("PlayerFall");
		sprite->goto_and_play("screw");
		level->delay = 0.9f;
		level->Lose();
		if (VOLUME == 1 && ++fallen == 5) Achievement(level, 12);
	}
	Character::Fall();
}

// §5A§: cut by a saw; the fifth time, the achievement
void Player::Sawn() {
	if (alive && ++fallen == 5) Achievement(level, 12);
	Crush();
}

// ------------------------------------------------------------------------------------------------ Enemy
Enemy::Enemy(Level *l, DisplayObject *s, float a, float b, int phase) : Character(l, s), x1(a), x2(b), runPhase(phase) { friction = 0.5f; }

void Enemy::Update() {
	Character::Update();
	if (alive) {
		left = runPhase < 0;
		right = runPhase > 0;
	}
}

void Enemy::ChangeDirection() {
	if (alive) runPhase *= -1;
}

void Enemy::Kick() {
	if (VOLUME == 2) {
		// (§6O§.§;D§: the boss pushed less; turned away from the ball)
		float k = dynamic_cast<BossBox *>(this) ? 0.3f : 1;
		body->SetLinearVelocity(b2Vec2(-level->player->kickDirection * 7.0f * k, body->GetLinearVelocity().y));
		if ((level->player->sprite->x() > sprite->x() ? 1 : -1) * runPhase > 0) runPhase *= -1;
		Character::Kick();
		return;
	}
	body->SetLinearVelocity(b2Vec2(-level->player->kickDirection * 7.0f, body->GetLinearVelocity().y));
	Character::Kick();
}

// ---- RollBox
static const char *kRollBoxShape =
	"[[[12.25,-17.75],[16.95,-16.95],[17.75,-11.95],[17.75,11.95],[17,17.1],[12.25,17.75],[-12,17.75],[-16.9,16.85],"
	"[-17.75,12.4],[-17.75,-12],[-17.1,-17],[-12.75,-17.75]]]";

RollBox::RollBox(Level *l, DisplayObject *s, float a, float b, int phase) : Enemy(l, s, a, b, phase) {
	health = 10;
	maxSpeed = 1.5f;
	softSpeed = 1;
	landForce = 7.2f;
	airMaxVx = 4;
	airForce = 21.5f;
	maxSpin = 2.8f;
	torque = 8;
	jumpImpulse = 0;
	crushImpulse = 5;
	if (DisplayObject *h = sprite->child("helmet")) h->visible = false;
	SetBody(level->CreateSpriteBody(sprite, b2_dynamicBody, {density, friction, restitution}, false, Shape::POLYGON, kRollBoxShape));
	if (VOLUME == 2) body->SetSleepingAllowed(false);
}

void RollBox::Update() {
	Enemy::Update();
	if (!alive) return;
	if (VOLUME == 2) {
		// (§[O§: the walls only when on the ground)
		if ((runPhase == -1 && sprite->x() < x1) || (runPhase == 1 && sprite->x() > x2)) ChangeDirection();
		else if (condition == LAND && ((runPhase == -1 && (wallLeft || steepLeft)) || (runPhase == 1 && (wallRight || steepRight)))) ChangeDirection();
	} else if ((runPhase == -1 && (sprite->x() < x1 || wallLeft || steepLeft)) || (runPhase == 1 && (sprite->x() > x2 || wallRight || steepRight)))
		ChangeDirection();
	if (lookTimer_ > 0) lookTimer_ -= DT;
	if (runPhase == 0) {
		if (sprite->current_label() != "look_around" && lookTimer_ <= 0) {
			sprite->goto_and_play("look_around");
			lookTimer_ = 5;
		}
	} else if (sprite->current_label() == "look_around") {
		sprite->goto_and_play("base");
	}
}

void RollBox::Fall() {
	if (alive) {
		SOUND.Play("BoxFall");
		if (sprite->name == "ach4") Achievement(level, 4);
	}
	Enemy::Fall();
}

void RollBox::Crush() {
	if (alive && sprite->name == "ach7") Achievement(level, 7);
	Enemy::Crush();
}

void RollBox::Die() {
	if (alive) {
		level->EarnScore(score);
		if (sprite->name == "ach2" && sprite->x() > 1965 && sprite->x() < 2085) Achievement(level, 2);
	}
	Enemy::Die();
}

void RollBox::Drawn() {
	if (alive) SOUND.Play("BoxDrown");
	Enemy::Drawn();
}

void RollBox::Kill() {
	bool was = alive;
	if (alive) SOUND.Play(dynamic_cast<Ninja *>(this) ? "NinjaKill" : "BoxBoom");
	Enemy::Kill();
	if (was && VOLUME == 2) {
		// (§6O§.§2!§: the first box beaten, and the ball smiles)
		Achievement(level, 1);
		if (level->player->sprite->current_label() != "smile") level->player->sprite->goto_and_play("smile");
	}
}

// ---- TaranBox
TaranBox::TaranBox(Level *l, DisplayObject *s, float a, float b, int phase) : RollBox(l, s, a, b, phase), x1Base_(a), x2Base_(b) {
	health = 20;
	if (DisplayObject *h = sprite->child("helmet")) h->visible = true;
}

void TaranBox::Update() {
	RollBox::Update();
	if (!alive) return;
	if (level->player->alive && level->player->body) {
		// (the original's view: a sensor from the box to the player whose contacts, sensors as they are, never stop
		// it: what it sees is the player near, at its height, ahead; a frame after the first)
		b2Vec2 p = body->GetPosition(), q = level->player->body->GetPosition();
		bool sight = (p - q).Length() < WIDTH / SCALE && std::fabs(p.y - q.y) < Player::DIAMETER / SCALE &&
			((p.x > q.x && runPhase < 0) || (p.x < q.x && runPhase > 0));
		bool sees = sight && sawBefore_;
		sawBefore_ = sight;
		if (sees) set_angry(true);
	}
	if (angry_) {
		maxSpeed = 11.3f;
		softSpeed = 7.2f;
		landForce = 30.4f;
		maxSpin = 7.2f;
		torque = 12;
		x1 = x1Base_ + 50;
		x2 = x2Base_ - 50;
	} else {
		maxSpeed = 1.5f;
		softSpeed = 1;
		landForce = 7.2f;
		maxSpin = 2.8f;
		torque = 8;
		x1 = x1Base_;
		x2 = x2Base_;
	}
}

void TaranBox::set_angry(bool a) {
	if (health != 20) return;
	if (a) {
		if (!angry_) {
			sprite->goto_and_play("angry");
			SOUND.Play("BoxGrrr");
		}
	} else {
		sprite->goto_and_stop("base");
	}
	angry_ = a;
}

void TaranBox::WasKicked() {
	set_angry(false);
	if (health == 20) {
		level->EarnScore(200);
		SOUND.Play("BoxHelmet");
		if (DisplayObject *h = sprite->child("helmet")) h->goto_and_play("destroy");
	}
	RollBox::WasKicked();
}

void TaranBox::Kill() {
	if (alive)
		if (DisplayObject *h = sprite->child("helmet")) h->visible = false;
	RollBox::Kill();
}

void TaranBox::Crush() {
	if (alive) {
		if (DisplayObject *h = sprite->child("helmet")) h->visible = false;
		if (sprite->name == "ach3") Achievement(level, 3);
	}
	RollBox::Crush();
}

void TaranBox::Die() {
	if (alive && health == 20) level->EarnScore(200);
	RollBox::Die();
}

void TaranBox::ChangeDirection() {
	RollBox::ChangeDirection();
	if (alive) set_angry(false);
}

// ------------------------------------------------------------------------------------------------ Boss
static const char *kBossShape =
	"[[[20.75,-30.95],[27.45,-27.4],[31,-20.7],[31,21.35],[27.75,27.75],[21.35,31],[-20.7,31],[-27.6,27.65],"
	"[-30.95,20.75],[-30.95,-21.6],[-27.65,-27.65],[-21.6,-30.95]]]";

Boss::Boss(Level *l, DisplayObject *s, float a, float b, int phase) : Enemy(l, s, a, b, phase) {
	health = 60;
	maxSpeed = 11 * 0.5f;
	softSpeed = 7 * 0.5f;
	landForce = 35.8f * 0.5f;
	airMaxVx = 4 * 0.5f;
	airForce = 21.5f * 0.5f;
	maxSpin = 5;
	torque = 10;
	jumpImpulse = 9.55f;
	crushImpulse = 50;
	SetBody(level->CreateSpriteBody(sprite, b2_dynamicBody, {density, 0.8f, restitution}, false, Shape::POLYGON, kBossShape));
	condition = LAND;
	rollBox1_ = level->C("rollBox1");
	rollBox2_ = level->C("rollBox2");
	taranBox1_ = level->C("taranBox1");
	taranBox2_ = level->C("taranBox2");
	level->player->control = false;
	if (Level::checkpoint != 0) health = 30;
	if (Level::checkpoint == 1) stage = BOXES;
	if (Level::checkpoint == 2) stage = JUMPS;
}

void Boss::Update() {
	Enemy::Update();
	if (!alive) return;
	float x = sprite->x();
	if (wait > 0) {
		wait -= DT;
		control = false;
	} else {
		if (stage == START) Run();
		Furious();
		control = true;
		level->player->control = true;
	}
	if (stage == RUN && ((runPhase == -1 && x < x1) || (runPhase == 1 && x > x2))) ChangeDirection();
	if (stage == RUN && health == 30 && wait <= 0) Boxes();
	if (stage == BOXES) {
		auto place = [&](DisplayObject *o, bool near) {
			o->set_x((x < 320) == near ? 470 : 170);
			o->set_y(-30);
		};
		auto grr = [&]() {
			if (runPhase == 0) {
				runPhase = x < 320 ? 1 : -1;
				sprite->goto_and_stop("angry");
				SOUND.Play("BossGrrr");
			}
			if ((right && x > x2) || (left && x < x1)) return true;
			return false;
		};
		if (step == 0) {
			wait = 1;
			step = 1;
		}
		if (step == 1 && wait <= 0) {
			Jump();
			sprite->goto_and_stop("staticAngry");
			step = 2;
		}
		if (step == 2 && landedNow) {
			step = 3;
			place(rollBox1_, true);
			roll1_ = level->CreateRollBox(rollBox1_, 30, 610, 0);
			Landed();
		}
		if (step == 3 && roll1_ && !roll1_->alive && grr()) step = 4;
		if (step == 4) {
			runPhase = 0;
			wait = 1;
			sprite->goto_and_stop("staticAngry");
			step = 5;
		}
		if (step == 5 && wait <= 0) {
			Jump();
			step = 6;
		}
		if (step == 6 && landedNow) {
			step = 7;
			place(rollBox1_, true);
			roll1_ = level->CreateRollBox(rollBox1_, 30, 610, 0);
			place(rollBox2_, false);
			roll2_ = level->CreateRollBox(rollBox2_, 30, 610, 0);
			Landed();
		}
		if (step == 7 && roll1_ && !roll1_->alive && roll2_ && !roll2_->alive && grr()) step = 8;
		if (step == 8) {
			runPhase = 0;
			wait = 1;
			sprite->goto_and_stop("staticAngry");
			step = 9;
		}
		if (step == 9 && wait <= 0) {
			Jump();
			step = 10;
		}
		if (step == 10 && landedNow) {
			step = 11;
			place(taranBox1_, true);
			taran1_ = level->CreateTaranBox(taranBox1_, 30, 610, 0);
			place(taranBox2_, false);
			taran2_ = level->CreateTaranBox(taranBox2_, 30, 610, 0);
			Landed();
		}
		if (step == 11 && taran1_ && !taran1_->alive && taran2_ && !taran2_->alive) {
			wait = 1;
			sprite->goto_and_stop("angry");
			SOUND.Play("BossGrrr");
			if (Level::checkpoint == 1) level->PutIntoLevelScore();
			Level::checkpoint = 2;
			stage = JUMPS;
		}
		if (roll1_ && roll1_->condition == LAND && roll1_->runPhase == 0) roll1_->runPhase = x < 320 ? -1 : 1;
		if (roll2_ && roll2_->condition == LAND && roll2_->runPhase == 0) roll2_->runPhase = x < 320 ? 1 : -1;
		if (taran1_ && taran1_->condition == LAND && taran1_->runPhase == 0) taran1_->runPhase = x < 320 ? -1 : 1;
		if (taran2_ && taran2_->condition == LAND && taran2_->runPhase == 0) taran2_->runPhase = x < 320 ? 1 : -1;
	}
	if (stage == JUMPS) {
		float y = sprite->y();
		if (jumpTime > 5 && y > 280 && y < 290 && body->GetLinearVelocity().y > 0) {
			up = false;
			Tired();
			wait = 3;
			jumpTime = 0;
		}
		if (wait <= 0) {
			jumpTime += DT;
			up = true;
			left = x > level->player->sprite->x();
			right = !left;
		}
		if (landedNow) Landed();
	}
}

void Boss::Landed() {
	if (mood == FURIOUS) SOUND.Play("BossJumpBoom"); // (and the camera's shake, which level 15's still camera never shows)
}

void Boss::ChangeDirection() {
	Enemy::ChangeDirection();
	Tired();
}

void Boss::WasKicked() {
	wait = 2;
	SOUND.Play("BossDamage");
	Enemy::WasKicked();
	mood = HURT;
}

void Boss::Kick() {
	if (alive && (level->player->sprite->x() > sprite->x() ? 1 : -1) * runPhase > 0) runPhase *= -1;
	Enemy::Kick();
}

void Boss::Kill() {
	if (alive) {
		Achievement(level, 9);
		sprite->goto_and_play("die");
	}
	Die(); // (its body stays: it falls where it is)
}

void Boss::Jump() {
	if (jumpTimer <= 0) SOUND.Play("BossJump");
	Enemy::Jump();
}

void Boss::Furious() {
	if (mood != FURIOUS) {
		mood = FURIOUS;
		sprite->goto_and_stop("angry");
		SOUND.Play("BossGrrr");
	}
}

void Boss::Tired() {
	if (mood != TIRED) {
		mood = TIRED;
		wait = 2;
		sprite->goto_and_stop("tired");
		SOUND.Play("BossTired");
	}
}

void Boss::Run() {
	if (stage != RUN) {
		stage = RUN;
		runPhase = -1;
		Furious();
	}
}

void Boss::Boxes() {
	if (stage != BOXES) {
		stage = BOXES;
		if (Level::checkpoint == 0) level->PutIntoLevelScore();
		Level::checkpoint = 1;
		runPhase = 0;
		mood = FURIOUS;
		sprite->goto_and_stop("angry");
	}
}

// ------------------------------------------------------------------------------------------------ Water
Water::Water(Level *l, DisplayObject *s) : Object(l, s) {
	Rect r = s->local_bounds();
	float m[3] = {0, 0, 0};
	b2Body *b = level->CreateBody(Point(s->x(), s->y()), s->rotation(), b2_staticBody, m, true, Shape::POLYGON, nullptr);
	level->AddShape(b, m, true, Shape::POLYGON, {{b2Vec2(r.x0 / SCALE, 0), b2Vec2(r.x1 / SCALE, 0), b2Vec2(r.x1 / SCALE, r.y1 / SCALE), b2Vec2(r.x0 / SCALE, r.y1 / SCALE)}}, 0);
	UD(b)->clip = s;
	SetBody(b);
	bc = level->AddController();
	bc->normal.Set(0, -1);
	bc->offset = -s->y() / SCALE;
	bc->density = 0.7f;
	bc->linearDrag = 5;
	bc->angularDrag = 2;
}

void Water::Update() {
	Object::Update();
	for (b2ContactEdge *e = body->GetContactList(); e; e = e->next) {
		if (!touching(e->contact) || e->other->GetType() != b2_dynamicBody) continue;
		if (VOLUME == 2 && e->other->GetFixtureList()->IsSensor()) continue; // (Water: not the ropes, not the saws)
		b2Body *o = e->other;
		Character *ch = object_of<Character>(o);
		if (!bc->Has(o)) {
			bc->AddBody(o);
			BodyData *d = UD(o);
			bool mute = d && d->clip && !d->object && d->clip->name.find("mute") != std::string::npos;
			if (!first_ && !ch && !mute) SOUND.Play("WaterSplash");
		}
		if (ch && o->GetPosition().y > sprite->y() / SCALE) ch->Drawn();
	}
	std::vector<b2Body *> in = bc->bodies;
	for (b2Body *b : in) {
		bool still = false;
		for (b2ContactEdge *e = body->GetContactList(); e; e = e->next)
			if (touching(e->contact) && e->other == b) still = true;
		if (!still) bc->RemoveBody(b);
	}
	first_ = false;
}

// ------------------------------------------------------------------------------------------------ Star, Pit
Star::Star(Level *l, DisplayObject *s, int sc) : Object(l, s), score(sc) {
	SetBody(level->CreateSpriteBody(sprite, b2_staticBody, {0, 0, 0}, true, Shape::CIRCLE, "[20]"));
}

void Star::Update() {
	if (taken) {
		if (!sprite->visible) return;
		float dx = level->camera_x + WIDTH * (1 - level->focusX) - 50 - sprite->x(), dy = level->camera_y - 220 - sprite->y();
		float len = std::sqrt(dx * dx + dy * dy);
		float k = way_ / (way_ + len), step = 1000 * DT;
		if (len > 0) {
			sprite->set_x(sprite->x() + step * dx / len);
			sprite->set_y(sprite->y() + k * step * dy / len);
		}
		way_ += step;
		if (k > 0.25f) sprite->alpha = 1.25f - k;
		if (len < 25) {
			level->EarnScore(score);
			sprite->visible = false;
		}
		return;
	}
	for (b2ContactEdge *e = body->GetContactList(); e; e = e->next) {
		if (touching(e->contact) && object_of<Player>(e->other)) {
			SOUND.Play("StarTake");
			taken = true;
			if (sprite->name == "ach1" && VOLUME == 1) Achievement(level, 1);
			if (sprite->name == "ach5" && VOLUME == 1) Achievement(level, 5);
			if (sprite->name == "ach6") Achievement(level, 6);
			break;
		}
	}
}

Pit::Pit(Level *l, const std::vector<std::vector<b2Vec2>> &polys) : Object(l, nullptr) {
	float m[3] = {0, 0, 0};
	b2Body *b = level->CreateBody(Point(), 0, b2_staticBody, m, true, Shape::POLYGON, nullptr);
	level->AddShape(b, m, true, Shape::POLYGON, polys, 0);
	SetBody(b);
}

void Pit::Update() {
	for (b2ContactEdge *e = body->GetContactList(); e; e = e->next)
		if (touching(e->contact))
			if (Character *c = object_of<Character>(e->other)) c->Fall();
}

// ------------------------------------------------------------------------------------------------ Level
int Level::checkpoint = 0, Level::score = 0;
bool Level::debug = false;
Level *Level::current = nullptr;

Level::Level(Library *l, int n) : lib(l), id(n) {
	current = this;
	char cls[32];
	snprintf(cls, sizeof cls, "Levels.Level_%02d", n);
	sprite = DisplayObject::create_class(lib, cls);
	if (!sprite) sprite = new DisplayObject();
}

Level::~Level() {
	if (current == this) current = nullptr;
	for (Object *o : objects_) delete o;
	delete world;
	delete listener_;
	for (BodyData *d : datas_) delete d;
	for (BuoyancyController *c : controllers_) delete c;
	for (DisplayObject *o : removed_) delete o;
	delete sprite;
}

DisplayObject *Level::C(const std::string &name) {
	for (int i = 0; i < sprite->num_children(); i++)
		if (sprite->child_at(i)->name == name) return sprite->child_at(i);
	for (DisplayObject *o : removed_)
		if (o->name == name) return o;
	return nullptr;
}

void Level::Remove(DisplayObject *o) {
	if (!o || !o->parent) return;
	o->parent->detach_child(o);
	removed_.push_back(o);
}

Rect Level::Bounds(DisplayObject *o, DisplayObject *space) const {
	Rect b = o->local_bounds();
	Matrix m = o->matrix();
	for (DisplayObject *p = o->parent; p && p != space; p = p->parent) m = p->matrix() * m;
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

// Volume 2's ContactListener: the ledges and the sliding platforms hold what is above them (the player: when not going
// up; the boxes: a little above), and let through the rest
struct OneWay : b2ContactListener {
	void PreSolve(b2Contact *c, const b2Manifold *) override {
		b2Body *a = c->GetFixtureA()->GetBody(), *b = c->GetFixtureB()->GetBody(), *plat = nullptr;
		auto oneway = [](b2Body *x) {
			BodyData *d = UD(x);
			return d && d->object && (dynamic_cast<Ledge *>(d->object) || dynamic_cast<Slider *>(d->object));
		};
		if (oneway(a)) plat = a;
		if (oneway(b)) plat = b;
		if (!plat) return;
		b2Body *o = plat == a ? b : a;
		BodyData *d = UD(o);
		Object *obj = d ? d->object : nullptr;
		bool on;
		if (dynamic_cast<Player *>(obj)) {
			float x = o->GetPosition().x * SCALE;
			if (Level::current && Level::current->id == 12 && x > 976 && x < 1071) on = false;
			else on = o->GetPosition().y + 18 / SCALE < plat->GetPosition().y && o->GetLinearVelocity().y > -0.1f;
		} else if (dynamic_cast<RollBox *>(obj)) {
			on = o->GetPosition().y + 15 / SCALE < plat->GetPosition().y;
		} else {
			on = o->GetPosition().y < plat->GetPosition().y;
		}
		c->SetEnabled(on);
	}
};

void Level::Init() {
	world = new b2World(b2Vec2(0, GRAVITY), true);
	if (VOLUME == 2) {
		listener_ = new OneWay();
		world->SetContactListener(listener_);
	}
	b2BodyDef gd;
	ground = world->CreateBody(&gd);
	DisplayObject *mf = C("mainFrame");
	frame = mf ? Bounds(mf, sprite) : Rect{0, 0, (float)WIDTH, (float)HEIGHT};
	Remove(mf);
	float m[3] = {0, 0, 0};
	char buf[160];
	snprintf(buf, sizeof buf, "[[%g,%g],[%g,%g]]", frame.x0, frame.y0, frame.x0, frame.y1);
	CreateBody(Point(), 0, b2_staticBody, m, false, Shape::EDGES, buf);
	snprintf(buf, sizeof buf, "[[%g,%g],[%g,%g]]", frame.x1, frame.y1, frame.x1, frame.y0);
	CreateBody(Point(), 0, b2_staticBody, m, false, Shape::EDGES, buf);
	leftX = frame.x0;
	exitX = frame.x1 - 30;
	player = CreatePlayer(C("playerBall"));
	back1 = C("background1");
	back2 = C("background2");
	ropes = new rb2::Graphics();
	sprite->add_child_at(ropes, back2 ? sprite->child_index(back2) + 1 : 0);
	Checkpoint(Point(player->sprite->x(), player->sprite->y()));
	status = Status::PLAY;
}

b2Body *Level::CreateBody(Point p, float angle, b2BodyType type, const float mat[3], bool sens, int shape, const char *geom) {
	b2BodyDef bd;
	bd.type = type;
	bd.position.Set(p.x / SCALE, p.y / SCALE);
	bd.angle = angle * (PI / 180);
	BodyData *ud = new BodyData();
	datas_.push_back(ud);
	bd.userData = ud;
	b2Body *b = world->CreateBody(&bd);
	// Box2D hands a destroyed body's memory to the next one made: that one is alive (a level that gives its water a
	// body of its own, Volume 1's level 10, would otherwise lose the new one: its water stopped floating anything)
	dead_.erase(b);
	if (geom) {
		const char *q = geom;
		Arr a = parse(q);
		std::vector<std::vector<b2Vec2>> polys;
		float circle = 0;
		if (shape == Shape::CIRCLE) circle = a.a.empty() ? 0 : a.a[0].v;
		else if (shape == Shape::EDGES) polys.push_back(points(a));
		else
			for (const Arr &p : a.a) polys.push_back(points(p));
		AddShape(b, mat, sens, shape, polys, circle);
	}
	return b;
}

b2Fixture *Level::AddShape(b2Body *b, const float mat[3], bool sens, int shape, const std::vector<std::vector<b2Vec2>> &geom, float circle) {
	b2FixtureDef fd;
	fd.density = mat[0];
	fd.friction = mat[1];
	fd.restitution = mat[2];
	fd.isSensor = sens;
	b2Fixture *last = nullptr;
	if (shape == Shape::CIRCLE) {
		b2CircleShape cs;
		cs.m_radius = circle / SCALE / 2;
		fd.shape = &cs;
		return b->CreateFixture(&fd);
	}
	if (shape == Shape::EDGES) {
		const std::vector<b2Vec2> &v = geom.empty() ? std::vector<b2Vec2>() : geom[0];
		for (size_t i = 0; i < v.size(); i++) {
			b2PolygonShape ps;
			ps.SetAsEdge(v[i > 0 ? i - 1 : v.size() - 1], v[i]);
			fd.shape = &ps;
			last = b->CreateFixture(&fd);
		}
		return last;
	}
	for (const auto &v : geom) {
		if (v.size() < 3) {
			if (v.size() == 2) {
				b2PolygonShape ps;
				ps.SetAsEdge(v[0], v[1]);
				fd.shape = &ps;
				last = b->CreateFixture(&fd);
			}
			continue;
		}
		if (v.size() > (size_t)b2_maxPolygonVertices) plat::log("rb4f: a polygon of %d vertices (level %d)", (int)v.size(), id);
		b2PolygonShape ps;
		ps.Set(v.data(), std::min((int)v.size(), (int)b2_maxPolygonVertices));
		fd.shape = &ps;
		last = b->CreateFixture(&fd);
	}
	return last;
}

b2Fixture *Level::AddShape(b2Body *b, std::initializer_list<float> mat, bool sens, int shape, const char *geom) {
	std::vector<float> m(mat);
	m.resize(3, 0);
	const char *q = geom;
	Arr a = parse(q);
	std::vector<std::vector<b2Vec2>> polys;
	float circle = 0;
	if (shape == Shape::CIRCLE) circle = a.a.empty() ? 0 : a.a[0].v;
	else if (shape == Shape::EDGES) polys.push_back(points(a));
	else
		for (const Arr &p : a.a) polys.push_back(points(p));
	return AddShape(b, m.data(), sens, shape, polys, circle);
}

b2Body *Level::CreateSpriteBody(DisplayObject *s, b2BodyType type, std::initializer_list<float> mat, bool sens, int shape, const char *geom) {
	std::vector<float> m(mat);
	m.resize(3, 0);
	if (!s) {
		plat::log("rb4f: level %d: a body without its clip", id);
		s = new DisplayObject();
		removed_.push_back(s);
	}
	if (VOLUME == 2) s->set_x(std::floor(s->x())), s->set_y(std::floor(s->y())); // (Volume 2's §#K§)
	b2Body *b = CreateBody(Point(s->x(), s->y()), s->rotation(), type, m.data(), sens, shape, geom);
	UD(b)->clip = s;
	return b;
}

b2Body *Level::Land(DisplayObject *s, const char *geom) { return CreateSpriteBody(s, b2_staticBody, {0, 0.4f, 0}, false, Shape::EDGES, geom); }

b2Joint *Level::Joint(b2JointType type, b2Body *a, b2Body *b, bool collide, bool draw, std::initializer_list<JA> args) {
	std::vector<JA> p(args);
	b2Joint *j = nullptr;
	auto make = [&](b2JointDef &d) {
		d.collideConnected = collide;
		j = world->CreateJoint(&d);
	};
	switch (type) {
	case e_distanceJoint: {
		b2DistanceJointDef d;
		d.Initialize(a, b, p[0].v, p[1].v);
		make(d);
		break;
	}
	case e_revoluteJoint: {
		b2RevoluteJointDef d;
		d.Initialize(a, b, p[0].v);
		make(d);
		break;
	}
	case e_prismaticJoint: {
		b2PrismaticJointDef d;
		d.Initialize(a, b, p[0].v, p[1].v);
		make(d);
		break;
	}
	case e_weldJoint: {
		b2WeldJointDef d;
		d.Initialize(a, b, p[0].v);
		make(d);
		break;
	}
	case e_gearJoint: {
		b2GearJointDef d;
		d.joint1 = p[0].j;
		d.joint2 = p[1].j;
		d.ratio = p[2].n;
		d.bodyA = a;
		d.bodyB = b;
		make(d);
		break;
	}
	case e_ropeJoint: {
		b2RopeJointDef d;
		d.Initialize(a, b, p[0].v, p[1].v, p[2].n);
		make(d);
		break;
	}
	default:
		break;
	}
	if (j && draw) drawn_.insert(j);
	return j;
}

void Level::Rope(Point a, Point b, b2Body *bodyA, b2Body *bodyB, float parts, float dens) {
	Point prevP;
	b2Body *prev = nullptr;
	float m[3] = {dens, 0, 0};
	float len = std::sqrt((b.x - a.x) * (b.x - a.x) + (b.y - a.y) * (b.y - a.y));
	for (int i = 0; i <= parts; i++) {
		Point p(a.x + i * (b.x - a.x) / parts, a.y + i * (b.y - a.y) / parts);
		b2Body *cur;
		if (i == 0 && bodyA) cur = bodyA;
		else if (i == parts && bodyB) cur = bodyB;
		else cur = CreateBody(p, 0, b2_dynamicBody, m, true, Shape::POLYGON, "[[[15,-15],[15,15],[-15,15],[-15,-15]]]");
		if (i > 0) Joint(e_ropeJoint, prev, cur, false, true, {V(prevP), V(p), len / SCALE / parts});
		prevP = p;
		prev = cur;
	}
}

void Level::Rope(Point a, Point b, float parts, float dens) { Rope(a, b, ground, ground, parts, dens); }

Player *Level::CreatePlayer(DisplayObject *s) { return Own(new Player(this, s)); }
Water *Level::CreateWater(DisplayObject *s) { return s ? Own(new Water(this, s)) : nullptr; }

RollBox *Level::CreateRollBox(DisplayObject *s, float x1, float x2, int phase) {
	if (!s) return nullptr;
	return Active(s) ? Own(new RollBox(this, s, x1, x2, phase)) : nullptr;
}

TaranBox *Level::CreateTaranBox(DisplayObject *s, float x1, float x2, int phase) {
	if (!s) return nullptr;
	return Active(s) ? Own(new TaranBox(this, s, x1, x2, phase)) : nullptr;
}

Boss *Level::CreateBoss(DisplayObject *s, float x1, float x2, int phase) { return s ? Own(new Boss(this, s, x1, x2, phase)) : nullptr; }

Pit *Level::CreatePit(const char *geom) {
	const char *q = geom;
	Arr a = parse(q);
	std::vector<std::vector<b2Vec2>> polys;
	for (const Arr &p : a.a) polys.push_back(points(p));
	return Own(new Pit(this, polys));
}

bool Level::Active(DisplayObject *s) {
	if (id == 15) return true;
	if (checkpoint == 0 || s->x() > checkpoints[checkpoint].x) return true;
	Remove(s);
	return false;
}

void Level::SetCollide(std::initializer_list<b2Body *> bodies, int group, unsigned category, unsigned mask) {
	for (b2Body *b : bodies) {
		if (!b) continue;
		for (b2Fixture *f = b->GetFixtureList(); f; f = f->GetNext()) {
			b2Filter fd = f->GetFilterData();
			fd.groupIndex = (int16)group;
			fd.categoryBits = (uint16)category;
			fd.maskBits = (uint16)mask;
			f->SetFilterData(fd);
		}
	}
}

void Level::SetDensity(b2Body *b, float d) {
	for (b2Fixture *f = b->GetFixtureList(); f; f = f->GetNext()) f->SetDensity(d);
	b->ResetMassData();
}

void Level::SetFriction(b2Body *b, float fr) {
	for (b2Fixture *f = b->GetFixtureList(); f; f = f->GetNext()) f->SetFriction(fr);
}

b2Body *Level::BodyAt(b2Vec2 point, bool includeStatic) {
	struct CB : b2QueryCallback {
		Level *L;
		b2Vec2 p;
		bool includeStatic;
		b2Body *found = nullptr;
		bool ReportFixture(b2Fixture *f) override {
			b2Body *b = f->GetBody();
			if (b != L->ground && (b->GetType() != b2_staticBody || includeStatic) && f->GetShape()->TestPoint(b->GetTransform(), p)) {
				found = b;
				return false;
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
	for (b2JointEdge *je = b->GetJointList(); je; je = je->next) drawn_.erase(je->joint);
	world->DestroyBody(b);
	dead_.insert(b);
}

// §_-2a§: a checkpoint (the first: where the player starts); its flag (§_-Ap§) behind the player
void Level::Checkpoint(Point p) {
	checkpoints.push_back(p);
	int i = (int)checkpoints.size() - 1;
	if (i > 0) {
		if (DisplayObject *flag = DisplayObject::create_class(lib, VOLUME == 2 ? "CheckFlag" : "_-Ap")) {
			flag->name = "checkFlag" + std::to_string(i);
			flag->set_x(p.x);
			flag->set_y(p.y + 17.5f);
			sprite->add_child_at(flag, sprite->child_index(player->sprite));
			if (i == checkpoint) flag->goto_and_stop(20);
		}
	}
	if (i == checkpoint) FirstPoint();
}

// §_-0l§: the player at the checkpoint, the stars past it; a wall behind it
void Level::FirstPoint() {
	if (id != 15) Stars();
	player->body->SetTransform(V(checkpoints[checkpoint]), player->body->GetAngle());
	if (checkpoint > 0) {
		leftX = checkpoints[checkpoint].x - 50;
		float m[3] = {0, 0, 0};
		char buf[160];
		snprintf(buf, sizeof buf, "[[%g,%g],[%g,%g]]", leftX, frame.y0, leftX, frame.y1);
		CreateBody(Point(), 0, b2_staticBody, m, false, Shape::EDGES, buf);
	}
}

void Level::Stars() {
	Symbol *star = lib->by_class(VOLUME == 2 ? "GoldStar" : "_-EY");
	if (!star) return;
	for (int i = 0; i < sprite->num_children(); i++) {
		DisplayObject *c = sprite->child_at(i);
		if (c->symbol() != star) continue;
		if (Active(c)) Own(new Star(this, c, 100));
		else i--;
	}
}

void Level::EarnScore(int s) {
	if (s > 0) levelScore += s;
}

void Level::PutIntoLevelScore() {
	score += levelScore;
	levelScore = 0;
}

void Level::Win() {
	if (status == Status::PLAY) {
		PutIntoLevelScore();
		if (id != 15) SOUND.Play("LevelCompleted");
		status = Status::WIN;
	}
}

void Level::Lose() {
	if (status == Status::PLAY) status = Status::LOSE;
}

void Level::NeedReset() {
	if (status == Status::PLAY) {
		delay = 1.5f;
		SOUND.Play("NeedReset");
		if (VOLUME == 2) player->sprite->goto_and_play(118);
		else player->sprite->goto_and_play("sad");
		Lose();
	}
}

void Level::Camera() {
	float x = player->sprite->x();
	for (size_t i = 1; i < camX_.size(); i++) {
		if (x < camX_[i]) {
			float k = (x - camX_[i - 1]) / (camX_[i] - camX_[i - 1]);
			focusX = camFocus_[i - 1] + k * (camFocus_[i] - camFocus_[i - 1]);
			camEL_ = camY_[i - 1] + k * (camY_[i] - camY_[i - 1]);
			break;
		}
	}
	float y = camEL_;
	x = std::max(x, leftX + WIDTH * focusX);
	y = std::max(y, frame.y0);
	x = std::min(x, frame.x1 - WIDTH * (1 - focusX));
	y = std::min(y, frame.y1);
	camera_x = x;
	camera_y = y;
	sprite->set_x(WIDTH * focusX - x);
	sprite->set_y(HEIGHT * 0.5f - y);
}

// §_-Fx§: a rope: dark, and light dashes of 3 every 7 over it
void Level::DrawRope(b2Vec2 a, b2Vec2 b) {
	float x0 = a.x * SCALE, y0 = a.y * SCALE, x1 = b.x * SCALE, y1 = b.y * SCALE;
	ropes->line(x0, y0, x1, y1, 6, 0xFF8C815B);
	const unsigned light = 0xFFBEB173;
	float len = std::sqrt((x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0));
	float an = std::atan2(y1 - y0, x1 - x0), c = std::cos(an), s = std::sin(an);
	bool drawing = false;
	float d = 0, px = x0, py = y0;
	while (d < len) {
		float x = x0 + d * c, y = y0 + d * s;
		if (drawing) {
			ropes->line(px, py, x, y, 3, light);
			d += 4;
		} else {
			px = x;
			py = y;
			d += 3;
		}
		drawing = !drawing;
	}
	if (drawing) ropes->line(px, py, x1, y1, 3, light);
}

void Level::Update() {
	for (BuoyancyController *c : controllers_) c->Step(world);
	world->Step(DT, 10, 10);
	world->ClearForces();
	ropes->clear();
	std::vector<b2Body *> bodies;
	for (b2Body *b = world->GetBodyList(); b; b = b->GetNext()) bodies.push_back(b);
	for (b2Body *b : bodies) {
		if (Dead(b)) continue;
		BodyData *d = UD(b);
		if (!d) continue;
		if (d->object) {
			d->object->Update();
		} else if (d->clip) {
			d->clip->set_x(b->GetPosition().x * SCALE);
			d->clip->set_y(b->GetPosition().y * SCALE);
			d->clip->set_rotation(std::fmod(b->GetAngle() * 180 / PI, 360.0f));
		}
	}
	for (b2Joint *j = world->GetJointList(); j; j = j->GetNext())
		if (drawn_.count(j) && (j->GetType() == e_distanceJoint || j->GetType() == e_ropeJoint)) DrawRope(j->GetAnchorA(), j->GetAnchorB());
	if (id != 15) Camera();
	if (VOLUME == 2) {
		// the camera's shake (a tween of its x: out in 0.1 s, back elastic in 0.5 s), the level at whole pixels
		if (shakeT < 0.6f) {
			shakeT += DT;
			float off = 0;
			if (shakeT < 0.1f) off = shake * shakeT / 0.1f;
			else {
				float t = std::min(1.0f, (shakeT - 0.1f) / 0.5f); // easeOutElastic, from shake to 0
				off = t >= 1 ? 0 : shake * std::pow(2.0f, -10 * t) * std::cos(t * 2 * PI / 0.3f);
			}
			sprite->set_x(sprite->x() - off);
		}
		sprite->set_x(std::floor(sprite->x()));
		sprite->set_y(std::floor(sprite->y()));
	}
	// (Volume 2: from the view's left side, a background 100 px wider)
	float k = VOLUME == 2 ? (camera_x - frame.x0 - (id != 15 ? WIDTH * focusX : 0)) / (frame.x1 - frame.x0) : (camera_x - frame.x0) / (frame.x1 - frame.x0);
	float extra = VOLUME == 2 ? 100 : 0;
	float sx = -sprite->x(), sy = -sprite->y();
	if (back1) {
		back1->set_x(sx - (back1->width() - extra - WIDTH) * k);
		back1->set_y(sy);
	}
	if (back2) {
		back2->set_x(sx - (back2->width() - extra - WIDTH) * k);
		back2->set_y(sy + HEIGHT);
	}
	if (VOLUME == 2) {
		if (back1) back1->set_x(std::floor(back1->x())), back1->set_y(std::floor(back1->y()));
		if (back2) back2->set_x(std::floor(back2->x())), back2->set_y(std::floor(back2->y()));
	}
	if (player->alive) {
		if (player->sprite->x() > exitX && id != 15) Win();
		for (size_t i = 0; i < checkpoints.size(); i++) {
			if ((int)i > checkpoint && player->sprite->x() > checkpoints[i].x) {
				checkpoint = (int)i;
				if (DisplayObject *f = C("checkFlag" + std::to_string(i))) f->play();
				SOUND.Play("CheckPoint");
				PutIntoLevelScore();
				player->sprite->goto_and_play(VOLUME == 2 ? "smile" : "wink");
			}
		}
	}
}

} // namespace rb4f
