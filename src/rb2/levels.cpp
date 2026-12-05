// Red Ball 2's 25 levels (Levels/Level_N.as). Their bodies, joints and controllers come from levels_gen.inc,
// converted from the decompiled constructors; the rest of each constructor and the levels' own Update are here.
#include "level.h"
#include <cmath>
#include <string>

namespace rb2 {

static double MP(int material, int i) { return materialParams[material][i]; }

#include "levels_gen.inc"

namespace {

const float kPi = 3.14159265358979f;

// m_joint.addChild(clip): the clip moves over everything else (the joint layer is on top)
void ToJointLayer(Level *L, DisplayObject *c) {
	if (!c || !c->parent) return;
	c->parent->detach_child(c);
	L->m_joint->add_child(c);
}

std::string N(const char *name, int i) { return name + std::to_string(i); }

// The rising water of levels 8 and 14: a tall clip showing only its top through a mask (its child "mask", 63 px
// tall at first) that grows down as the water goes up, so the water's bottom stays where it is.
const float kWaterMask = 170 * 0.37057495f;
void WaterMask(DisplayObject *water) { water->clip_bottom = kWaterMask; }
// a water clip's level moved by dy; its mask by -dy (water.mask.height -= dy)
void MoveWater(Level *L, DisplayObject *water, float dy) {
	water->set_y(water->y() + dy);
	if (water->clip_bottom >= 0) water->clip_bottom = std::max(0.0f, water->clip_bottom - dy);
	if (Controller *c = L->GetControllerByClip(water)) c->offset = -water->y() / Level::m_physScale;
}

void EmitterStart(DisplayObject *holder) {
	if (Emitter *e = emitter_of(holder)) e->start();
}
void EmitterStop(DisplayObject *holder) {
	if (Emitter *e = emitter_of(holder)) e->stop();
}

// platforms that appear when touched (levels 12, 17, 22, 24, 25)
void AppearOnTouch(Level *L, DisplayObject *c) {
	if (!c) return;
	if (L->contactListener.Touch(L->player->body, L->GetBodyByClip(c)) && c->alpha == 0) {
		Tweener::add(c, {{Tweener::ALPHA, 1}}, 30, Tweener::EASE_OUT_QUART);
		sound.Play(SND_APPEAR);
	}
}

void Instruction(Level *L, int i, const char *text) {
	if (!Level::instructions[i]) {
		L->player->Tell(text);
		Level::instructions[i] = true;
	}
}

class Level1 : public Level {
public:
	Level1(Library *l) : Level(l, 1) {
		CreateLevel1(this);
		Instruction(this, 0, "Use arrow keys to move and jump.");
	}
};

class Level2 : public Level {
public:
	Level2(Library *l) : Level(l, 2) {
		CreateLevel2(this);
		Instruction(this, 4, "Use down key to stop.");
	}
};

class Level3 : public Level {
public:
	Level3(Library *l) : Level(l, 3) {
		CreateLevel3(this);
		Instruction(this, 1, "Use R to reset the level.");
	}
};

class Level4 : public Level {
public:
	Level4(Library *l) : Level(l, 4) {
		CreateLevel4(this);
		Instruction(this, 2, "Use P to pause the game.");
	}
};

class Level5 : public Level {
public:
	Level5(Library *l) : Level(l, 5) {
		CreateLevel5(this);
		killHeight = 750;
	}
};

class Level7 : public Level {
public:
	Level7(Library *l) : Level(l, 7) { CreateLevel7(this); }
	bool Update() override {
		if (!Level::Update()) return false;
		// the wheel turns one way only
		if (auto *j = (b2RevoluteJoint *)GetJointByClip(C("kolesoRev"))) j->SetLimits(j->GetJointAngle(), j->GetJointAngle() + kPi);
		return true;
	}
};

class Level8 : public Level {
public:
	Level8(Library *l) : Level(l, 8) {
		CreateLevel8(this);
		ToJointLayer(this, C("stoneBlock"));
		WaterMask(C("water"));
	}
	bool Update() override {
		if (!Level::Update()) return false;
		DisplayObject *water = C("water");
		if (water->y() > 275 && contactListener.Touch(player->body, GetBodyByClip("redButton"))) {
			MoveWater(this, water, -1);
			if (b2Body *b = GetBodyByClip("ball")) b->WakeUp();
			EmitterStart(C("waterFromPipe"));
			sound.Play(SND_WATER_STREAM);
		} else {
			EmitterStop(C("waterFromPipe"));
			sound.Stop(SND_WATER_STREAM);
		}
		return true;
	}
};

class Level9 : public Level {
	int bulletI = 0, flareInHands = 0, framesAfterLastBullet = 0;
	b2Body *bulletBody = nullptr;

public:
	Level9(Library *l) : Level(l, 9) {
		CreateLevel9(this);
		ToJointLayer(this, C("castle1"));
	}
	bool Update() override {
		if (!Level::Update()) return false;
		DisplayObject *door1 = C("door1"), *castle1 = C("castle1"), *flare = C("flare"), *cannon = C("cannon");
		float dx, dy, cx, cy;
		door1->matrix().apply(-55, 0, dx, dy);
		castle1->matrix().apply(-35, 41, cx, cy);
		DrawRope(cx, cy, dx, dy);
		DrawNail(dx, dy);
		DrawNail(cx, cy);
		if (flareInHands == 0 && player->HitTestObjectControlPoints(flare, true)) {
			flareInHands = 1;
			Tweener::add(flare, {{Tweener::SCALE_X, 0.75f}, {Tweener::SCALE_Y, 0.75f}, {Tweener::ROTATION, 21}}, 30, Tweener::LINEAR);
		}
		if (flareInHands == 1) sound.Play(SND_FIRE);
		else sound.Stop(SND_FIRE);
		if (flareInHands == 1 || flareInHands == 2) {
			flare->set_x(player->x());
			flare->set_y(player->y());
			if (player->smile && player->smile->current_label() == "underWater") {
				EmitterStop(flare);
				flareInHands = 2;
			}
			if (flareInHands == 1 && player->HitTestObjectControlPoints(cannon, true) && framesAfterLastBullet > 60) {
				if (DisplayObject *bullet = DisplayObject::create_class(lib, "Bullet")) {
					float bx, by;
					cannon->matrix().apply(45, 0, bx, by);
					bullet->set_x(bx);
					bullet->set_y(by);
					bullet->name = N("bullet", bulletI);
					m_sprite->add_child_at(bullet, std::max(0, m_sprite->child_index(cannon) - 1));
					bulletBody = CreateBody(bullet, BodyType::STANDART, GeomType::CIRCLE, A(A(), Materials::STEEL), A(A(10)));
					float ex = bx - cannon->x(), ey = by - cannon->y();
					float d = sqrtf(ex * ex + ey * ey);
					float f = 120 + 80 * frandom();
					bulletBody->ApplyForce(b2Vec2(f * ex / d, f * ey / d), bulletBody->GetPosition());
				}
				bulletI++;
				framesAfterLastBullet = 0;
				if (DisplayObject *fire = cannon->child("fire")) fire->goto_and_play(1);
				sound.Play(SND_CANNON);
			}
		}
		framesAfterLastBullet++;
		if (bulletBody) {
			// (the original destroys the bullet again each time; its body was gone after the first)
			for (int i = 1; i <= 33 && bulletBody; i++) {
				b2Body *brick = GetBodyByClip(N("brick", i));
				if (contactListener.Touch(bulletBody, brick)) {
					DestroyBody(brick, true);
					DestroyBody(bulletBody, true);
					bulletBody = nullptr;
				}
			}
			for (int i = 1; i <= 12 && bulletBody; i++) {
				b2Body *brick = GetBodyByClip(N("brickHalf", i));
				if (contactListener.Touch(bulletBody, brick)) {
					DestroyBody(brick, true);
					DestroyBody(bulletBody, true);
					bulletBody = nullptr;
				}
			}
			if (bulletBody && !contactListener.IsTouching(bulletBody).empty()) {
				DestroyBody(bulletBody, true);
				bulletBody = nullptr;
			}
		}
		return true;
	}
};

class Level10 : public Level {
public:
	Level10(Library *l) : Level(l, 10) {
		CreateLevel10(this);
		C("crane")->stop();
		ToJointLayer(this, C("crane"));
	}
	bool Update() override {
		if (!Level::Update()) return false;
		DisplayObject *crane = C("crane");
		if (contactListener.Touch(player->body, GetBodyByClip(crane))) {
			auto *p = (b2PulleyJoint *)GetJointByClip(C("balance2"));
			if (p && p->m_maxLength2 > 40.05f / m_physScale) {
				if (crane->current_frame() == 1) sound.Play(SND_BUTTON);
				p->m_maxLength2 -= 0.05f;
				if (b2Body *b = GetBodyByClip("balancePlat")) b->WakeUp();
				crane->goto_and_stop(2);
				if (DisplayObject *disk = crane->child("disk")) disk->set_rotation(disk->rotation() + 6);
			}
		} else {
			crane->goto_and_stop(1);
		}
		return true;
	}
};

class Level11 : public Level {
public:
	Level11(Library *l) : Level(l, 11) {
		CreateLevel11(this);
		C("platControl")->goto_and_stop(1);
	}
	bool Update() override {
		if (!Level::Update()) return false;
		DisplayObject *ctl = C("platControl");
		b2Body *ctlBody = GetBodyByClip(ctl), *plat = GetBodyByClip("movePlatX");
		if (contactListener.Touch(player->body, ctlBody) || contactListener.Touch(GetBodyByClip("box"), ctlBody)) {
			if (ctl->current_frame() == 1) sound.Play(SND_BUTTON);
			if (plat) plat->WakeUp();
			ctl->goto_and_stop(2);
		} else {
			if (plat) plat->PutToSleep();
			ctl->goto_and_stop(1);
		}
		return true;
	}
};

class Level12 : public Level {
public:
	Level12(Library *l) : Level(l, 12) {
		CreateLevel12(this);
		C("plat9")->alpha = 0;
	}
	bool Update() override {
		if (!Level::Update()) return false;
		// (no sound here in the original)
		DisplayObject *c = C("plat9");
		if (contactListener.Touch(player->body, GetBodyByClip(c)) && c->alpha == 0)
			Tweener::add(c, {{Tweener::ALPHA, 1}}, 30, Tweener::EASE_OUT_QUART);
		return true;
	}
};

class Level13 : public Level {
	DisplayObject *dark = nullptr;

public:
	Level13(Library *l) : Level(l, 13) {
		CreateLevel13(this);
		dark = DisplayObject::create_class(lib, "Dark");
		if (dark) {
			dark->set_x(player->x());
			dark->set_y(player->y());
			m_joint->add_child(dark);
		}
	}
	bool Update() override {
		if (!Level::Update()) return false;
		if (dark) {
			dark->set_x(player->x());
			dark->set_y(player->y());
		}
		return true;
	}
};

class Level14 : public Level {
public:
	Level14(Library *l) : Level(l, 14) {
		CreateLevel14(this);
		WaterMask(C("water1"));
		WaterMask(C("water2"));
	}
	bool Update() override {
		if (!Level::Update()) return false;
		DisplayObject *water1 = C("water1"), *water2 = C("water2");
		bool s1 = false, s2 = false, s3 = false;
		if (water1->y() > 117 && contactListener.Touch(player->body, GetBodyByClip("redButton1"))) {
			MoveWater(this, water1, -0.5f);
			EmitterStart(C("waterFromPipe1"));
			sound.Play(SND_WATER_STREAM);
			s1 = true;
		} else {
			EmitterStop(C("waterFromPipe1"));
		}
		if (water2->y() > 117 && water1->y() < water2->y() && contactListener.Touch(player->body, GetBodyByClip("redButton2"))) {
			MoveWater(this, water1, 0.5f);
			MoveWater(this, water2, -0.5f);
			sound.Play(SND_WATER_STREAM);
			s2 = true;
		}
		if (water2->y() < 175 && contactListener.Touch(player->body, GetBodyByClip("redButton3"))) {
			MoveWater(this, water2, 0.5f);
			EmitterStart(C("waterFromPipe3"));
			if (b2Body *k = GetBodyByClip("koleso")) {
				k->SetAngularVelocity(2);
				k->WakeUp();
			}
			sound.Play(SND_WATER_STREAM);
			s3 = true;
		} else {
			EmitterStop(C("waterFromPipe3"));
		}
		if (!s1 && !s2 && !s3) sound.Stop(SND_WATER_STREAM);
		return true;
	}
};

class Level15 : public Level {
public:
	Level15(Library *l) : Level(l, 15) {
		CreateLevel15(this);
		C("ballCheck")->goto_and_stop(1);
		C("boxCheck")->goto_and_stop(1);
		C("triangleCheck")->goto_and_stop(1);
	}
	// a block's motor runs one way while its button is pressed, back otherwise
	void Check(const char *what, const char *check, const char *pris, float on, bool player_too) {
		auto *j = (b2PrismaticJoint *)GetJointByClip(C(pris));
		DisplayObject *c = C(check);
		b2Body *body = GetBodyByClip(what), *cb = GetBodyByClip(c);
		if (contactListener.Touch(body, cb) || (player_too && contactListener.Touch(player->body, cb))) {
			if (j) j->SetMotorSpeed(on);
			if (c->current_frame() == 1) sound.Play(SND_BUTTON);
			c->goto_and_stop(2);
			if (body) body->m_linearVelocity.x *= 0.95f;
		} else {
			if (j) j->SetMotorSpeed(-on);
			c->goto_and_stop(1);
		}
	}
	bool Update() override {
		if (!Level::Update()) return false;
		Check("ball", "ballCheck", "block1Pris", 0.75f, true);
		Check("box", "boxCheck", "block2Pris", -0.75f, false);
		Check("triangle", "triangleCheck", "block3Pris", 0.75f, false);
		for (const char *b : {"block1", "block2", "block3"})
			if (b2Body *body = GetBodyByClip(b)) body->WakeUp();
		return true;
	}
};

class Level17 : public Level {
public:
	Level17(Library *l) : Level(l, 17) {
		CreateLevel17(this);
		for (int i = 1; i <= 6; i++) C(N("invPlat", i))->alpha = 0;
	}
	bool Update() override {
		if (!Level::Update()) return false;
		for (int i = 1; i <= 6; i++) AppearOnTouch(this, C(N("invPlat", i)));
		// the checkpoint and the flag swap sides as the ball crosses the middle
		DisplayObject *cp = C("checkPoint0"), *flag = C("flag");
		bool moved = false;
		if (player->x() < -6) {
			if (cp->x() > -6) {
				Tweener::add(cp, {{Tweener::X, -68}}, 60, Tweener::EASE_OUT_ELASTIC);
				moved = true;
			}
			if (flag->x() < -6) {
				Tweener::add(flag, {{Tweener::X, 50}}, 60, Tweener::EASE_OUT_ELASTIC);
				moved = true;
			}
		} else {
			if (cp->x() < -6) {
				Tweener::add(cp, {{Tweener::X, 50}}, 60, Tweener::EASE_OUT_ELASTIC);
				moved = true;
			}
			if (flag->x() > -6) {
				Tweener::add(flag, {{Tweener::X, -68}}, 60, Tweener::EASE_OUT_ELASTIC);
				moved = true;
			}
		}
		if (moved) sound.Play(SND_CHANGE);
		return true;
	}
};

class Level19 : public Level {
public:
	Level19(Library *l) : Level(l, 19) {
		CreateLevel19(this);
		for (int i = 0; i <= 10; i++)
			if (DisplayObject *s = C(N("star", i))) s->stop();
	}
};

class Level20 : public Level {
	bool crownOnBall = false;

public:
	Level20(Library *l) : Level(l, 20) {
		levelWinTerm = false;
		CreateLevel20(this);
	}
	bool Update() override {
		if (!Level::Update()) return false;
		DisplayObject *toxic = C("toxic"), *crown = C("crown");
		if (toxic->y() > 415) {
			MoveWater(this, toxic, -0.4f);
			if (b2Body *b = GetBodyByClip("flagShip")) b->WakeUp();
		}
		if (!crownOnBall && player->HitTestObjectControlPoints(crown, true)) {
			crownOnBall = true;
			Tweener::add(crown, {{Tweener::SCALE_X, 1}, {Tweener::SCALE_Y, 1}}, 15, Tweener::LINEAR);
			levelWinTerm = true;
			sound.Play(SND_CROWN);
		}
		if (crownOnBall) {
			crown->set_x(player->x());
			crown->set_y(player->y());
			crown->set_rotation(player->rotation());
		}
		if (!dialogues[0] && player->y() < 445) {
			player->Tell("Hey! This is my CROWN!!!");
			dialogues[0] = true;
		}
		return true;
	}
};

class Level22 : public Level {
public:
	Level22(Library *l) : Level(l, 22) {
		CreateLevel22(this);
		for (int i = 4; i <= 122; i++) C(N("plat", i))->alpha = 0;
	}
	bool Update() override {
		if (!Level::Update()) return false;
		for (int i = 4; i <= 122; i++) AppearOnTouch(this, C(N("plat", i)));
		return true;
	}
};

class Level23 : public Level {
public:
	Level23(Library *l) : Level(l, 23) {
		levelWinTerm = false;
		CreateLevel23(this);
		player->Tell("Let's play King golf now!");
	}
	bool Update() override {
		if (!Level::Update()) return false;
		DisplayObject *ball = C("golfBall");
		if (ball->x() > -160 && ball->x() < -130 && ball->y() > 145 && ball->y() < 220) {
			if (!levelWinTerm) sound.Play(SND_STAR_COLLECT);
			levelWinTerm = true;
		} else {
			levelWinTerm = false;
		}
		return true;
	}
};

class Level24 : public Level {
	bool check[3] = {false, false, false};

	static DisplayObject *Show(DisplayObject *plat) { return plat ? plat->child("symbolShow") : nullptr; }

public:
	Level24(Library *l) : Level(l, 24) {
		levelWinTerm = false;
		CreateLevel24(this);
		for (int i = 1; i <= 20; i++) C(N("plat", i))->alpha = 0;
		for (int i = 1; i <= 3; i++)
			if (DisplayObject *s = Show(C(N("checkPlat", i)))) s->goto_and_stop((int)(5 * frandom()) + 1);
	}
	bool Update() override {
		if (!Level::Update()) return false;
		DisplayObject *s1 = Show(C("checkPlat1")), *s2 = Show(C("checkPlat2")), *s3 = Show(C("checkPlat3"));
		auto *door = (b2PrismaticJoint *)GetJointByClip(C("doorPris"));
		// the code: 1, 4, 2 (the original also lights the three symbols with a red glow)
		if (s1 && s2 && s3 && s1->current_frame() == 1 && s2->current_frame() == 4 && s3->current_frame() == 2) {
			if (!levelWinTerm) sound.Play(SND_STAR_COLLECT);
			levelWinTerm = true;
			if (door) door->SetMotorSpeed(0.75f);
			for (DisplayObject *s : {s1, s2, s3}) {
				s->mul[1] = 0.6f;
				s->mul[2] = 0.6f;
			}
		}
		if (b2Body *b = GetBodyByClip("door")) b->WakeUp();
		if (!levelWinTerm) {
			for (int i = 1; i <= 3; i++) {
				DisplayObject *plat = C(N("checkPlat", i));
				DisplayObject *s = Show(plat);
				bool touch = contactListener.Touch(player->body, GetBodyByClip(plat));
				if (touch && !check[i - 1] && s) {
					if (s->current_frame() <= 4) s->goto_and_stop(s->current_frame() + 1);
					else s->goto_and_stop(1);
					check[i - 1] = true;
				}
				if (!touch) check[i - 1] = false;
			}
		}
		for (int i = 1; i <= 20; i++) AppearOnTouch(this, C(N("plat", i)));
		return true;
	}
};

class Level25 : public Level {
	const float checkA0 = -132, flagX0 = 266, checkX0 = -266, r = 400, flagA0 = -48;

public:
	Level25(Library *l) : Level(l, 25) {
		CreateLevel25(this);
		for (int i = 1; i <= 21; i++) C(N("plat", i))->alpha = 0;
	}
	bool Update() override {
		if (!Level::Update()) return false;
		if (player->x() > checkX0 && player->x() < flagX0) {
			DisplayObject *cp = C("checkPoint0"), *flag = C("flag");
			float a = checkA0 + (player->x() - checkX0) / (flagX0 - checkX0) * (flagA0 - checkA0);
			cp->set_x(r * cosf(a * kPi / 180));
			cp->set_y(r * sinf(a * kPi / 180) - 20);
			float fa = flagA0 - (a - checkA0);
			flag->set_x(r * cosf(fa * kPi / 180));
			flag->set_y(r * sinf(fa * kPi / 180));
		}
		for (int i = 1; i <= 21; i++) AppearOnTouch(this, C(N("plat", i)));
		return true;
	}
};

// the levels with nothing of their own beyond their bodies
template <int Id, void (*Create)(Level *)> class Plain : public Level {
public:
	Plain(Library *l) : Level(l, Id) { Create(this); }
};

} // namespace

Level *CreateLevel(Library *lib, int id) {
	switch (id) {
	case 1: return new Level1(lib);
	case 2: return new Level2(lib);
	case 3: return new Level3(lib);
	case 4: return new Level4(lib);
	case 5: return new Level5(lib);
	case 6: return new Plain<6, CreateLevel6>(lib);
	case 7: return new Level7(lib);
	case 8: return new Level8(lib);
	case 9: return new Level9(lib);
	case 10: return new Level10(lib);
	case 11: return new Level11(lib);
	case 12: return new Level12(lib);
	case 13: return new Level13(lib);
	case 14: return new Level14(lib);
	case 15: return new Level15(lib);
	case 16: return new Plain<16, CreateLevel16>(lib);
	case 17: return new Level17(lib);
	case 18: return new Plain<18, CreateLevel18>(lib);
	case 19: return new Level19(lib);
	case 20: return new Level20(lib);
	case 21: return new Plain<21, CreateLevel21>(lib);
	case 22: return new Level22(lib);
	case 23: return new Level23(lib);
	case 24: return new Level24(lib);
	case 25: return new Level25(lib);
	}
	return nullptr;
}

} // namespace rb2
