// Red Ball 4 Volume 2's own objects (the buttons, the doors, the sliding platforms, the saws, the ninja box and the
// boss of level 15) and the Level calls that make them, from the game's ActionScript 3.
#include "level.h"
#include "../engine/platform.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace rb4f {

static bool touching(b2Contact *c) { return c->IsTouching() && c->IsEnabled(); }
template <class T> static T *object_of(b2Body *b) {
	BodyData *d = b ? UD(b) : nullptr;
	return d ? dynamic_cast<T *>(d->object) : nullptr;
}
static const float kNoMat[3] = {0, 0, 0}, kWoodMat[3] = {0, 0.4f, 0};

// ------------------------------------------------------------------------------------------------ Level's creators
b2Body *Level::Wood(DisplayObject *s, int shape, const char *geom) {
	b2Body *b = CreateSpriteBody(s, b2_staticBody, {0, 0.4f, 0}, false, shape, geom);
	SetCollide({b}, 0, Cat::WOOD, Cat::ALL & ~Cat::MOVING);
	return b;
}

Ledge *Level::CreateLedge(DisplayObject *s, const char *geom) {
	const char *q = geom;
	float v[4] = {0, 0, 0, 0};
	int n = 0;
	for (; *q && n < 4; q++) {
		if ((*q >= '0' && *q <= '9') || *q == '-' || *q == '.') {
			char *end;
			v[n++] = std::strtof(q, &end);
			q = end - 1;
		}
	}
	char edge[96];
	snprintf(edge, sizeof edge, "[[0,0],[%g,0]]", v[2] - v[0]);
	b2Body *b = CreateBody(Point(s->x() + v[0], s->y() + v[1]), 0, b2_staticBody, kWoodMat, false, Shape::EDGES, edge);
	return Own(new Ledge(this, s, b));
}

b2Body *Level::Stopper(Point p) {
	b2Body *b = CreateBody(Point(p.x, p.y - 5), 0, b2_staticBody, kNoMat, false, Shape::EDGES, "[[0,-20],[0,20]]");
	SetCollide({b}, 0, Cat::STOPPER, Cat::MOVING | Cat::BUTTON);
	return b;
}

Ninja *Level::CreateNinja(DisplayObject *s, float x1, float x2, int phase) {
	if (!s) return nullptr;
	return Active(s) ? Own(new Ninja(this, s, x1, x2, phase)) : nullptr;
}

RollBox *Level::CreateStaticBox(DisplayObject *s) {
	if (!s) return nullptr;
	return Active(s) ? Own(new RollBox(this, s, 0, 0, 0)) : nullptr;
}

BossBox *Level::CreateBossBox(DisplayObject *s, float x1, float x2, int phase) { return s ? Own(new BossBox(this, s, x1, x2, phase)) : nullptr; }
Button *Level::CreateButton(DisplayObject *s, int dir) { return s ? Own(new Button(this, s, Button::PRESS, dir)) : nullptr; }
Button *Level::CreateSwitch(DisplayObject *s, int dir) { return s ? Own(new Button(this, s, Button::SWITCH, dir)) : nullptr; }
Slider *Level::CreateSlider(DisplayObject *s, int dir, int start, Button *b, float wait) { return s ? Own(new Slider(this, s, dir, start, b, wait)) : nullptr; }
Door *Level::CreateDoor(DisplayObject *s, Button *b, float wait) { return s && b ? Own(new Door(this, s, b, wait)) : nullptr; }
Saw *Level::CreateSaw(DisplayObject *s, float x1, float x2, int phase) { return s ? Own(new Saw(this, s, x1, x2, phase)) : nullptr; }

void Level::Shake(float dx) {
	shake = dx;
	shakeT = 0;
}

void Level::StopSounds() {
	for (Object *o : objects_)
		if (Saw *s = dynamic_cast<Saw *>(o)) s->StopSound();
}

// the button's lamp: on, off, or blinking faster and faster while its wait runs out (the doors', the platforms')
static void Lamp(Button *b, float delay, float &blink) {
	if (!b->light) return;
	if (b->on || delay > 0) {
		if (delay > 0) {
			if (blink >= 0) blink -= DT;
			else {
				blink = std::sqrt(0.05f * delay);
				if (b->light->current_frame() == 3) {
					b->light->goto_and_stop(2);
					SOUND.Play("ButtonBlink");
				} else {
					b->light->goto_and_stop(3);
				}
			}
		} else {
			b->light->goto_and_stop(2);
		}
	} else {
		b->light->goto_and_stop(1);
	}
}

// ------------------------------------------------------------------------------------------------ Button
Button::Button(Level *l, DisplayObject *s, int t, int d) : Object(l, s), type(t), dir(d) {
	const char *shape = type == PRESS ? (dir == -1 ? "[[[-6,-13.25],[-1.5,-17.75],[20.65,-17.75],[20.65,17.7],[-1.85,17.7],[-6,13.55]]]"
	                                               : "[[[1.65,-17.8],[6.15,-13.3],[6.15,13.5],[2,17.65],[-20.5,17.65],[-20.5,-17.8]]]")
	                                  : (dir == -1 ? "[[[2.4,18.05],[-5.35,18.05],[-5.35,-12.4],[2.4,-23.6]]]" : "[[[3.85,-12.35],[3.85,18.1],[-3.9,18.1],[-3.9,-23.55]]]");
	SetBody(level->CreateSpriteBody(sprite, b2_dynamicBody, {0.5f, 0.4f, 0}, false, Shape::POLYGON, shape));
	joint = (b2PrismaticJoint *)level->Joint(e_prismaticJoint, body, level->ground, false, false, {body->GetWorldCenter(), b2Vec2(1, 0)});
	joint->SetMotorSpeed(dir == 1 ? -3 : 3);
	joint->SetMaxMotorForce(2.5f);
	joint->EnableMotor(true);
	const char *wall = "[[[6,-18],[6,18],[-6,18],[-6,-18]]]";
	b2Body *w = level->CreateBody(Point(sprite->x() + dir * 12, sprite->y()), 0, b2_staticBody, kNoMat, false, Shape::POLYGON, wall);
	level->SetCollide({body}, 0, Cat::BUTTON, type == PRESS ? Cat::ALL & ~Cat::WOOD : Cat::ALL);
	level->SetCollide({w}, 0, Cat::STOPPER, Cat::BUTTON);
	if (type == PRESS) {
		b2Body *w2 = level->CreateBody(Point(sprite->x() - dir * 35, sprite->y()), 0, b2_staticBody, kNoMat, false, Shape::POLYGON, wall);
		level->SetCollide({w2}, 0, Cat::STOPPER, Cat::BUTTON);
	}
	high_ = type == SWITCH ? 0.35f : 0.2f;
	light = level->C(sprite->name + "Light");
}

void Button::Update() {
	Object::Update();
	changed = false;
	if (!joint) return; // (a switch, pressed: for good)
	float t = joint->GetJointTranslation();
	if ((dir == 1 && t < low_) || (dir == -1 && t > -low_)) {
		if (on) changed = true;
		on = false;
	}
	if ((dir == 1 && t > high_) || (dir == -1 && t < -high_)) {
		if (!on) {
			changed = true;
			if (type == PRESS) SOUND.Play("ButtonPress");
		}
		on = true;
		if (type == SWITCH) {
			body->SetLinearDamping(10000);
			level->world->DestroyJoint(joint);
			joint = nullptr;
			body->SetType(b2_staticBody);
		}
	}
}

// ------------------------------------------------------------------------------------------------ Door
Door::Door(Level *l, DisplayObject *s, Button *b, float w) : Object(l, s), button(b), wait(w) {
	SetBody(level->CreateSpriteBody(sprite, b2_dynamicBody, {1, 0.4f, 0}, false, Shape::POLYGON, "[[[-7.5,-90],[-0.7,-90],[-0.7,0],[-7.5,0]]]"));
	joint = (b2PrismaticJoint *)level->Joint(e_prismaticJoint, body, level->ground, false, false, {body->GetWorldCenter(), b2Vec2(0, 1)});
	body->SetLinearDamping(10);
	joint->SetMotorSpeed(1.1f);
	joint->SetMaxMotorForce(200);
	const char *stop = "[[[-15,0],[-15,-10],[15,-10],[15,0]]]";
	b2Body *a = level->CreateBody(Point(sprite->x(), sprite->y() - 150), 0, b2_staticBody, kNoMat, false, Shape::POLYGON, stop);
	b2Body *c = level->CreateBody(Point(sprite->x(), sprite->y() + 10), 0, b2_staticBody, kNoMat, false, Shape::POLYGON, stop);
	level->SetCollide({body}, 0, Cat::MOVING, Cat::ALL & ~Cat::WOOD);
	level->SetCollide({a, c}, 0, Cat::STOPPER, Cat::MOVING);
}

void Door::Update() {
	Object::Update();
	float k = joint->GetJointTranslation() / 2;
	if (button->on) delay = 0;
	else if (button->changed) {
		delay = wait * k;
		SOUND.Stop(channel_);
	}
	Lamp(button, delay, blink_);
	if (delay > 0) {
		delay -= DT;
		body->SetLinearDamping(10000);
		joint->EnableMotor(false);
	} else if (button->on) {
		if (!joint->IsMotorEnabled()) {
			SOUND.Stop(channel_);
			float from = joint->GetMotorSpeed() == 4 ? 1300 : 0;
			channel_ = SOUND.PlayAt("DoorSound", from + (2247 - from) * k);
		}
		joint->EnableMotor(true);
	} else {
		if (body->GetLinearDamping() == 10000) {
			SOUND.Stop(channel_);
			channel_ = SOUND.PlayAt("DoorSound", 2247 * (1 - k));
		}
		body->SetLinearDamping(9);
	}
}

// ------------------------------------------------------------------------------------------------ Slider
Slider::Slider(Level *l, DisplayObject *s, int dir, int start, Button *b, float w) : Object(l, s), dir_(dir), start_(start), button_(b), wait_(w) {
	float width = sprite->width() - 4;
	char shape[128];
	snprintf(shape, sizeof shape, "[[[%g,0],[%g,15],[0,15],[0,0]]]", width, width);
	SetBody(level->CreateSpriteBody(sprite, b2_dynamicBody, {1, 0.4f, 0}, false, Shape::POLYGON, shape));
	joint = (b2PrismaticJoint *)level->Joint(e_prismaticJoint, body, level->ground, false, false, {body->GetWorldCenter(), b2Vec2(1, 0)});
	joint->SetMaxMotorForce(50);
	joint->EnableMotor(true);
	left_ = (dir == -1 ? 1 - start : start) * (width - 10);
	right_ = (dir == -1 ? start : 1 - start) * (width - 10);
	level->Stopper(Point(sprite->x() - left_, sprite->y()));
	level->Stopper(Point(sprite->x() + width + right_, sprite->y()));
	level->SetCollide({body}, 0, Cat::MOVING, Cat::ALL & ~Cat::WOOD);
	std::string cls = sprite->symbol() ? sprite->symbol()->cls : "";
	if (cls == "Hide70") soundFrom_ = 200;
	if (cls == "Hide80") soundFrom_ = 350;
}

void Slider::Update() {
	Object::Update();
	if (button_) {
		float k = std::fabs(joint->GetJointTranslation()) * SCALE / std::max(left_, right_);
		if (button_->on) delay_ = 0;
		else if (button_->changed) delay_ = wait_ * k;
		joint->SetMotorSpeed((button_->on ? -1 : 1) * dir_ * speed);
		if (button_->changed || resume_) {
			float f = button_->on ? k : 1 - k;
			SOUND.Stop(channel_);
			channel_ = SOUND.PlayAt("PlatSlide", soundFrom_ + (soundTo_ - soundFrom_) * f);
		}
		resume_ = false;
		if (light) Lamp(button_, delay_, blink_);
	} else {
		if (joint->GetJointTranslation() > (left_ - 1) / SCALE) {
			if (joint->GetMotorSpeed() > 0) delay_ = wait_;
			joint->SetMotorSpeed(-speed);
		}
		if (joint->GetJointTranslation() < -(right_ - 1) / SCALE) {
			if (joint->GetMotorSpeed() < 0) delay_ = wait_;
			joint->SetMotorSpeed(speed);
		}
	}
	if (delay_ > 0) {
		delay_ -= DT;
		if (delay_ <= 0) resume_ = true;
		joint->SetMotorSpeed(0);
		SOUND.Stop(channel_);
	}
}

// ------------------------------------------------------------------------------------------------ Saw
Saw::Saw(Level *l, DisplayObject *s, float a, float b, int phase) : Object(l, s), x1(a), x2(b), runPhase(phase) {
	const float base[3] = {50, 0, 0};
	baseBody = level->CreateBody(Point(sprite->x(), sprite->y()), 0, b2_dynamicBody, base, true, Shape::CIRCLE, "[10]");
	joint = (b2PrismaticJoint *)level->Joint(e_prismaticJoint, baseBody, level->ground, false, false, {baseBody->GetWorldCenter(), b2Vec2(1, 0)});
	joint->EnableMotor(true);
	joint->SetMaxMotorForce(110);
	SetBody(level->CreateSpriteBody(sprite, b2_dynamicBody, {5, 0.4f, 0}, true, Shape::CIRCLE, "[100]"));
	level->Joint(e_revoluteJoint, body, baseBody, false, false, {body->GetWorldCenter()});
}

void Saw::StopSound() { SOUND.Stop(channel_); }

void Saw::Update() {
	Object::Update();
	Player *p = level->player;
	float d = std::fabs(sprite->x() - p->sprite->x());
	if (level->status == Status::PLAY && runPhase != 0 && d < WIDTH) {
		if (!channel_) channel_ = SOUND.PlayAt("SawLoop", 0, true);
		SOUND.Volume(channel_, std::min(1.0f, 1.5f * (1 - d / WIDTH)));
	} else {
		StopSound();
	}
	if (level->id != 15 && level->status == Status::PLAY) {
		if (d < 0.5f * WIDTH && p->sprite->x() < x2 + 100) {
			if (p->sprite->current_label() != "afraid") p->sprite->goto_and_play("afraid");
		} else if (p->sprite->current_label() == "afraid" && (p->sprite->x() < x1 - 100 || p->sprite->x() > x2 + 100)) {
			p->sprite->goto_and_stop("base");
		}
	}
	if (sprite->x() < x1 + 160 && runPhase == -1) runPhase = 1;
	if (sprite->x() > x2 - 160 && runPhase == 1) runPhase = -1;
	joint->SetMotorSpeed(-5.0f * runPhase);
	body->SetAngularVelocity(body->GetLinearVelocity().x);
	// what it touches: the boxes crushed, the ball cut, the beams broken (collected first: the bodies go)
	std::vector<Character *> hit;
	std::vector<b2Body *> beams;
	for (b2ContactEdge *e = body->GetContactList(); e; e = e->next) {
		if (!e->contact->IsTouching() || !e->contact->IsEnabled()) continue;
		if (Character *c = object_of<Character>(e->other)) hit.push_back(c);
		else if (BodyData *bd = UD(e->other)) {
			if (!bd->object && bd->clip && bd->clip->name.find("beam") != std::string::npos) beams.push_back(e->other);
		}
	}
	for (Character *c : hit) {
		if (dynamic_cast<RollBox *>(c)) c->Crush(); // (the ninja too)
		if (Player *pl = dynamic_cast<Player *>(c)) pl->Sawn();
	}
	for (b2Body *b : beams) {
		if (level->Dead(b)) continue;
		UD(b)->clip->goto_and_play("destroy");
		level->DestroyBody(b);
		SOUND.Play("SawDestroy");
	}
}

// ------------------------------------------------------------------------------------------------ Ninja
Ninja::Ninja(Level *l, DisplayObject *s, float a, float b, int phase) : RollBox(l, s, a, b, phase) {
	health = 20;
	score = 400;
	torque = 16;
	jumpImpulse = 9;
	jumpWait = 2;
	if (DisplayObject *h = sprite->child("helmet")) h->visible = true;
	crushImpulse = 5;
	jumpTimer = 1;
}

void Ninja::Update() {
	up = true;
	if (level->player->landedNow) kicks_ = 0;
	RollBox::Update();
}

void Ninja::WasKicked() {
	jumpTimer = jumpWait;
	if (health == 20) SOUND.Play("NinjaKick");
	if (++kicks_ >= 2) Achievement(level, 3);
	RollBox::WasKicked();
}

// ------------------------------------------------------------------------------------------------ BossBox
static const char *kBossBoxShape = "[[[32.95,-32.9],[37.2,-24.85],[37.2,25.6],[33.3,33.3],[25.6,37.2],[-24.85,37.2],[-33.1,33.2],"
                                   "[-37.15,24.9],[-37.15,-25.9],[-33.2,-33.2],[-25.9,-37.15],[24.9,-37.15]]]";

BossBox::BossBox(Level *l, DisplayObject *s, float a, float b, int phase) : Enemy(l, s, a, b, phase) {
	health = 60;
	maxSpeed = 11 * 0.5f;
	softSpeed = 7 * 0.5f;
	landForce = 35.8f * 0.5f;
	airMaxVx = 4 * 0.6f;
	airForce = 21.5f * 0.6f;
	maxSpin = 5;
	torque = 10;
	jumpImpulse = 9;
	crushImpulse = 50;
	SetBody(level->CreateSpriteBody(sprite, b2_dynamicBody, {density, 0.8f, restitution}, false, Shape::POLYGON, kBossBoxShape));
	condition = LAND;
	blade1_ = level->C("blade1");
	blade2_ = level->C("blade2");
	level->player->control = false;
	if (Level::checkpoint == 0) wait = 2;
	else health = 30;
	if (Level::checkpoint == 1) stage = NINJAS;
	if (Level::checkpoint == 2) Jumps();
}

void BossBox::Update() {
	Enemy::Update();
	if (!alive) return;
	if (landedNow) Landed();
	body->SetAngularDamping(runPhase == 0 ? 2 : 0);
	if (wait > 0) {
		wait -= DT;
		control = false;
	} else {
		if (stage == START) stage = SAWS;
		Furious();
		control = true;
		level->player->control = true;
	}
	if (stage == JUMPS) {
		if ((runPhase == -1 && sprite->x() < x1) || (runPhase == 1 && sprite->x() > x2)) ChangeDirection();
		up = true;
	}
	if (stage == NINJAS) {
		if (step3 == 0) {
			runPhase = 0;
			wait = 1;
			sprite->goto_and_stop("staticAngry");
			step3 = 1;
		}
		if (step3 == 1 && wait <= 0) {
			Jump();
			sprite->goto_and_stop("staticAngry");
			step3 = 2;
		}
		if (step3 == 2 && landedNow) {
			++drops;
			int n = 1 + (drops == 3) + (drops == 5) + (drops == 6 ? 2 : 0);
			if (DisplayObject *nb = level->C("ninjaBox" + std::to_string(n))) {
				nb->set_x(level->player->sprite->x());
				nb->set_y(-30);
				ninjas_[n - 1] = level->CreateNinja(nb, 30, 610, 0);
			}
			step3 = (drops == 2 || drops == 4 || drops == 5) ? 0 : 3;
		}
		auto dead = [&](int i) { return !ninjas_[i] || !ninjas_[i]->alive; };
		if (step3 == 3 && dead(0) && (drops == 1 || (dead(1) && (drops == 3 || (drops == 6 && dead(2)))))) {
			if (runPhase == 0) {
				runPhase = sprite->x() < 320 ? 1 : -1;
				sprite->goto_and_stop("angry");
				SOUND.Play("BossGrrr");
			}
			up = true;
			if ((right && sprite->x() > x2) || (left && sprite->x() < x1)) step3 = drops == 6 ? 7 : 0;
		}
		if (step3 == 7) {
			wait = 1;
			sprite->goto_and_stop("angry");
			SOUND.Play("BossGrrr");
			if (Level::checkpoint == 1) level->PutIntoLevelScore();
			Level::checkpoint = 2;
			Jumps();
		}
		for (Ninja *n : ninjas_)
			if (n && n->condition == LAND && n->runPhase == 0) n->runPhase = n->sprite->x() < level->player->sprite->x() ? -1 : 1;
	}
	if (stage == SAWS) {
		if (step4 == 0) {
			sprite->goto_and_stop("staticAngry");
			Jump();
			step4 = 1;
		}
		if (step4 == 1 && landedNow) {
			Tired();
			wait = 3;
			if (sprite->x() > 320) {
				blade1_->set_x(-75);
				saw1_ = level->CreateSaw(blade1_, -100, sprite->x() - 100);
			} else {
				blade1_->set_x(640 + 75);
				saw1_ = level->CreateSaw(blade1_, sprite->x() + 100, 640 + 100);
			}
			saw2_ = level->CreateSaw(blade2_, 0, 0, 0);
			step4 = 2;
		}
		if (step4 == 2) {
			if ((sprite->x() > 320 && blade1_->x() < -75) || (sprite->x() < 320 && blade1_->x() > 640 + 75)) {
				saw1_->runPhase = 0;
				step4 = 3;
			}
		}
		if (step4 == 3) {
			if (runPhase == 0) {
				runPhase = sprite->x() < 320 ? 1 : -1;
				sprite->goto_and_stop("angry");
				SOUND.Play("BossGrrr");
			}
			up = true;
			if ((right && sprite->x() > x2) || (left && sprite->x() < x1)) step4 = 4;
		}
		if (step4 == 4) {
			runPhase = 0;
			wait = 1;
			sprite->goto_and_stop("staticAngry");
			if (health == 30) Ninjas();
			else step4 = 5;
		}
		if (step4 == 5 && wait <= 0) {
			Jump();
			step4 = 6;
		}
		if (step4 == 6 && landedNow) {
			Tired();
			wait = 3;
			if (sprite->x() > 320) {
				blade1_->set_x(-75);
				saw1_->runPhase = 1;
				saw1_->x1 = -100;
				saw1_->x2 = sprite->x() - 100;
			} else {
				blade1_->set_x(640 + 75);
				saw1_->runPhase = -1;
				saw1_->x1 = sprite->x() + 100;
				saw1_->x2 = 640 + 100;
			}
			b2Vec2 at(blade1_->x() / SCALE, blade1_->y() / SCALE);
			saw1_->baseBody->SetTransform(at, saw1_->baseBody->GetAngle());
			saw1_->body->SetTransform(at, saw1_->body->GetAngle());
			step4 = 7;
		}
		if (step4 == 7) {
			if (sprite->x() > 320 && blade1_->x() > 320) {
				blade2_->set_x(-75);
				saw2_->x1 = -100;
				saw2_->x2 = sprite->x() - 100;
				saw2_->runPhase = 1;
				step4 = 8;
			}
			if (sprite->x() < 320 && blade1_->x() < 320) {
				blade2_->set_x(640 + 75);
				saw2_->x1 = sprite->x() + 100;
				saw2_->x2 = 640 + 100;
				saw2_->runPhase = -1;
				step4 = 8;
			}
			b2Vec2 at(blade2_->x() / SCALE, blade2_->y() / SCALE);
			saw2_->baseBody->SetTransform(at, saw2_->baseBody->GetAngle());
			saw2_->body->SetTransform(at, saw2_->body->GetAngle());
		}
		if (step4 == 8) {
			if ((sprite->x() > 320 && blade1_->x() < -75) || (sprite->x() < 320 && blade1_->x() > 640 + 75)) saw1_->runPhase = 0;
			if ((sprite->x() > 320 && blade2_->x() < -75) || (sprite->x() < 320 && blade2_->x() > 640 + 75)) {
				saw2_->runPhase = 0;
				step4 = 3;
			}
		}
		for (Saw *s : {saw1_, saw2_}) {
			if (!s) continue;
			if (sprite->x() > 320) s->x2 = sprite->x() - 100;
			else s->x1 = sprite->x() + 100;
		}
	}
}

void BossBox::Landed() {
	if (mood == FURIOUS) {
		level->Shake(20);
		SOUND.Play("BossJumpBoom");
	}
}

void BossBox::ChangeDirection() {
	Enemy::ChangeDirection();
	Tired();
}

void BossBox::WasKicked() {
	wait = 0.75f;
	SOUND.Play(mood == TIRED ? "BossDamage" : "BossNoDamage");
	Enemy::WasKicked();
	mood = 1;
}

void BossBox::Kill() {
	if (alive) {
		Achievement(level, 9);
		sprite->goto_and_play("die");
	}
	Die(); // (the body stays: its clip's last frame wins the level)
}

void BossBox::Jump() {
	if (jumpTimer <= 0) SOUND.Play("BossJump");
	Enemy::Jump();
}

void BossBox::Furious() {
	if (mood != FURIOUS) {
		mood = FURIOUS;
		sprite->goto_and_stop(stage == SAWS ? "staticAngry" : "angry");
		SOUND.Play("BossGrrr");
	}
}

void BossBox::Tired() {
	if (mood != TIRED) {
		mood = TIRED;
		wait = 2;
		sprite->goto_and_stop("tired");
		SOUND.Play("BossTired");
	}
}

void BossBox::Jumps() {
	if (stage != JUMPS) {
		stage = JUMPS;
		runPhase = -1;
		Furious();
	}
}

void BossBox::Ninjas() {
	if (stage != NINJAS) {
		stage = NINJAS;
		if (Level::checkpoint == 0) level->PutIntoLevelScore();
		Level::checkpoint = 1;
		runPhase = 0;
		mood = FURIOUS;
		sprite->goto_and_stop("angry");
	}
}

} // namespace rb4f
