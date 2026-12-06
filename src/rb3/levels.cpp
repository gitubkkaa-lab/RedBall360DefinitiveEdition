// Red Ball 3: Levels/Level_1.as .. Level_20.as and the SWF's frame scripts, in C++. The shapes are in
// level_geometry.inc (tools/rb3/level_geometry.py), G(k) being the level code's k-th shape literal.
#include "level.h"
#include "../engine/audio.h"
#include "../engine/platform.h"
#include <cmath>
#include <string>

namespace rb3 {

#include "level_geometry.inc"

#define G(k) Geom(kGeoms[number][k])
static const float PI = 3.14159265358979f;
static std::string N(const char *s, int i) { return s + std::to_string(i); }

// ------------------------------------------------------------------------------------------------ 1-5
struct Level_1 : Level {
	Level_1(Library *l) : Level(l, 1) {
		Init();
		CreateBody(C("land1"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(0));
		CreateBody(C("land2"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(1));
		CreateBody(C("box1"), b2_dynamicBody, true, Mat(0.2f, 0.7f, 0.2f), GeomType::POLYGON, G(2));
	}
};

struct Level_2 : Level {
	Level_2(Library *l) : Level(l, 2) {
		Init();
		CreateBody(C("land1"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(0));
		CreateBody(C("land2"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(1));
		CreateBody(C("land3"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(2));
		CreateBody(C("balk1"), b2_dynamicBody, true, Mat(0.7f, 0.3f, 0.2f), GeomType::POLYGON, G(3));
		b2Body *plat1 = CreateBody(C("plat1"), b2_kinematicBody, false, Materials::WOOD, GeomType::POLYGON, G(4));
		b2Body *tunel1 = CreateBody(C("tunel1"), b2_staticBody, false, Materials::SENSOR, GeomType::POLYGON, G(5));
		CreateObject(new Killer(this, C("killer1")));
		CreateObject(new Platform(this, C("plat1"), plat1, MoveType::ENGINE, Direction::HORISONTAL, 1377, 1720, 100, -1));
		CreateObject(new HideLand(this, C("tunel1"), tunel1));
	}
};

struct Level_3 : Level {
	Level_3(Library *l) : Level(l, 3) {
		Init();
		CreateBody(C("land1"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(0));
		CreateBody(C("land2"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(1));
		CreateBody(C("land3"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(2));
		CreateBody(C("box1"), b2_dynamicBody, true, Mat(0.3f, 0.4f, 0.05f), GeomType::POLYGON, G(3));
		b2Body *bridge1 = CreateBody(C("bridge1"), b2_kinematicBody, true, Materials::WOOD, GeomType::POLYGON, G(4));
		b2Body *bridge2 = CreateBody(C("bridge2"), b2_kinematicBody, true, Materials::WOOD, GeomType::POLYGON, G(5));
		b2Body *gear1 = CreateBody(C("gear1"), b2_dynamicBody, true, Mat(0.5f, 0.4f, 0), GeomType::POLYGON, G(6));
		b2Body *gear2 = CreateBody(C("gear2"), b2_dynamicBody, true, Mat(0.5f, 0.4f, 0), GeomType::POLYGON, G(7));
		b2Body *axe1 = CreateBody(C("axe1"), b2_dynamicBody, true, Materials::WOOD, GeomType::POLYGON, G(8));
		b2Body *blade1 = CreateBody(C("blade1"), b2_dynamicBody, true, Mat(5, 0.4f, 0), GeomType::POLYGON, G(9));
		CreateJoint(e_revoluteJoint, axe1, ground, false, {axe1->GetPosition()});
		CreateJoint(e_revoluteJoint, gear1, ground, false, {gear1->GetPosition()});
		CreateJoint(e_revoluteJoint, gear2, ground, false, {gear2->GetPosition()});
		CreateJoint(e_weldJoint, axe1, blade1, false, {blade1->GetPosition()});
		Presser *button1 = CreateObject(new Presser(this, C("button1"), false));
		CreateObject(new Water(this, C("water1")));
		CreateObject(new Platform(this, C("bridge1"), bridge1, MoveType::STATE, Direction::ANGULAR, 0, 90, 30, 1, button1));
		CreateObject(new Platform(this, C("bridge2"), bridge2, MoveType::STATE, Direction::ANGULAR, -90, 0, 30, -1, button1));
		CreateObject(new KillerBody(this, C("blade1"), blade1));
	}
};

struct Level_4 : Level {
	Level_4(Library *l) : Level(l, 4) {
		Init();
		CreateBody(C("land1"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(0));
		CreateBody(C("land2"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(1));
		CreateBody(C("land3"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(2));
		CreateBody(C("land4"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(3));
		b2Body *swing1 = CreateBody(C("swing1"), b2_dynamicBody, true, Mat(3, 0.4f, 0.2f), GeomType::POLYGON, G(4));
		b2Body *swing2 = CreateBody(C("swing2"), b2_dynamicBody, true, Mat(3, 0.4f, 0.2f), GeomType::POLYGON, G(5));
		b2Body *swing3 = CreateBody(C("swing3"), b2_dynamicBody, true, Mat(3, 0.4f, 0.2f), GeomType::POLYGON, G(6));
		b2Body *plat1 = CreateBody(C("plat1"), b2_kinematicBody, false, Materials::WOOD, GeomType::POLYGON, G(7));
		b2Body *plat2 = CreateBody(C("plat2"), b2_kinematicBody, false, Mat(1, 0.5f, 0), GeomType::POLYGON, G(8));
		CreateBody(C("stand1"), b2_kinematicBody, false, Materials::WOOD, GeomType::POLYGON, G(9));
		CreateBody(C("box1"), b2_dynamicBody, true, Mat(0.3f, 0.5f, 0.2f), GeomType::POLYGON, G(10));
		swing1->SetAngularDamping(2);
		swing2->SetAngularDamping(2);
		swing3->SetAngularDamping(2);
		CreateJoint(e_revoluteJoint, swing1, ground, false, {swing1->GetPosition()});
		CreateJoint(e_revoluteJoint, swing2, ground, false, {swing2->GetPosition()});
		CreateJoint(e_revoluteJoint, swing3, ground, false, {swing3->GetPosition()});
		Lever *lever1 = CreateObject(new Lever(this, C("lever1"), false));
		CreateObject(new Platform(this, C("plat1"), plat1, MoveType::ENGINE, Direction::VERTICAL, 32, 202, 75, 1));
		CreateObject(new Platform(this, C("plat2"), plat2, MoveType::ENGINE, Direction::HORISONTAL, 1694, 1963, 75, -1, lever1));
		CreateObject(new Killer(this, C("killer1")));
	}
};

struct Level_5 : Level {
	Level_5(Library *l) : Level(l, 5) {
		Init();
		CreateBody(C("land1"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(0));
		b2Body *land2 = CreateBody(C("land2"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(1));
		CreateBody(C("land3"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(2));
		CreateBody(C("land4"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(3));
		b2Body *box1 = CreateBody(C("box1"), b2_dynamicBody, true, Mat(0.4f, 0.6f, 0), GeomType::POLYGON, G(4));
		b2Body *box2 = CreateBody(C("box2"), b2_dynamicBody, true, Mat(0.4f, 0.6f, 0), GeomType::POLYGON, G(5));
		b2Body *lift1 = CreateBody(C("lift1"), b2_kinematicBody, true, Materials::WOOD, GeomType::POLYGON, G(6));
		b2Body *lift2 = CreateBody(C("lift2"), b2_kinematicBody, true, Materials::WOOD, GeomType::POLYGON, G(7));
		b2Body *hammer1 = CreateBody(C("hammer1"), b2_kinematicBody, true, Materials::STEEL, GeomType::POLYGON, G(8));
		b2Body *hammer2 = CreateBody(C("hammer2"), b2_kinematicBody, true, Materials::STEEL, GeomType::POLYGON, G(9));
		b2Body *hammer3 = CreateBody(C("hammer3"), b2_kinematicBody, true, Materials::STEEL, GeomType::POLYGON, G(10));
		b2Body *tunel1 = CreateBody(C("tunel1"), b2_staticBody, false, Materials::SENSOR, GeomType::POLYGON, G(11));
		b2Body *tunel2 = CreateBody(C("tunel2"), b2_staticBody, false, Materials::SENSOR, GeomType::POLYGON, G(12));
		box1->SetAngularDamping(1.5f);
		box2->SetAngularDamping(1.5f);
		const float S = PHYS_SCALE;
		CreateJoint(e_distanceJoint, box1, ground, false,
			{b2Vec2(box1->GetPosition().x, box1->GetPosition().y - 25 / S), b2Vec2(box1->GetPosition().x, box1->GetPosition().y - 110 / S)});
		CreateJoint(e_distanceJoint, box2, ground, false,
			{b2Vec2(box2->GetPosition().x, box2->GetPosition().y - 25 / S), b2Vec2(box2->GetPosition().x, box2->GetPosition().y - 110 / S)});
		CreateObject(new Killer(this, C("killer1")));
		CreateObject(new Water(this, C("water1")));
		Lever *lever1 = CreateObject(new Lever(this, C("lever1"), false));
		Lever *lever2 = CreateObject(new Lever(this, C("lever2"), false));
		CreateObject(new Platform(this, C("lift1"), lift1, MoveType::STATE, Direction::VERTICAL, 79, 375, 75, 1, lever1));
		CreateObject(new Platform(this, C("lift2"), lift2, MoveType::STATE, Direction::VERTICAL, 79, 375, 75, -1, lever2));
		CreateObject(new Platform(this, C("hammer1"), hammer1, MoveType::ENGINE, Direction::VERTICAL, 155, 232, 150));
		CreateObject(new Platform(this, C("hammer2"), hammer2, MoveType::ENGINE, Direction::VERTICAL, 155, 232, 150));
		CreateObject(new Platform(this, C("hammer3"), hammer3, MoveType::ENGINE, Direction::VERTICAL, 155, 232, 150));
		CreateObject(new HideLand(this, C("tunel1"), tunel1));
		CreateObject(new HideLand(this, C("tunel2"), tunel2));
		SetCollide({hammer1, hammer2, hammer3, land2}, -1);
	}
};

// ------------------------------------------------------------------------------------------------ 6-10
struct Level_6 : Level {
	Presser *presser1Object;
	Platform *plat1Object;
	b2Body *plat4Body, *tunel1Sensor;
	Level_6(Library *l) : Level(l, 6) {
		Init();
		b2Body *land1 = CreateBody(C("land1"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(0));
		CreateBody(C("land2"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(1));
		CreateBody(C("land3"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(2));
		b2Body *plat1 = CreateBody(C("plat1"), b2_kinematicBody, true, Materials::WOOD, GeomType::POLYGON, G(3));
		CreateBody(C("plat2"), b2_kinematicBody, true, Materials::WOOD, GeomType::POLYGON, G(4));
		plat4Body = CreateBody(C("plat4"), b2_dynamicBody, true, Materials::WOOD, GeomType::POLYGON, G(5));
		b2Body *plat5 = CreateBody(C("plat5"), b2_dynamicBody, true, Materials::WOOD, GeomType::POLYGON, G(6));
		CreateBody(C("ball1"), b2_dynamicBody, true, Materials::STEEL, GeomType::CIRCLE, G(7));
		CreateBody(C("box1"), b2_dynamicBody, true, Mat(1, 0.4f, 0), GeomType::POLYGON, G(8));
		CreateBody(C("box2"), b2_dynamicBody, true, Mat(0.285f, 0.7f, 0), GeomType::POLYGON, G(9));
		CreateBody(C("stoper1"), b2_kinematicBody, false, Materials::STEEL, GeomType::POLYGON, G(10));
		CreateBody(C("stoper2"), b2_kinematicBody, false, Materials::STEEL, GeomType::POLYGON, G(11));
		tunel1Sensor = CreateBody(C("tunel1"), b2_staticBody, false, Materials::SENSOR, GeomType::POLYGON, G(12));
		CreateJoint(e_prismaticJoint, plat4Body, ground, false, {plat4Body->GetPosition(), b2Vec2(0, 1)});
		CreateJoint(e_prismaticJoint, plat5, ground, false, {plat5->GetPosition(), b2Vec2(0, 1)});
		CreateJoint(e_pulleyJoint, plat4Body, plat5, false, {165, 285, 1});
		CreateObject(new Killer(this, C("killer1")));
		CreateObject(new Water(this, C("water1")));
		presser1Object = CreateObject(new Presser(this, C("presser1"), false));
		plat1Object = CreateObject(new Platform(this, C("plat1"), plat1, MoveType::STATE, Direction::HORISONTAL, 186, 276, 75, -1, presser1Object));
		SetCollide({plat1, land1}, -1);
		SetSensor(tunel1Sensor, true);
	}
	void Update() override {
		Level::Update();
		plat1Object->set_speed(presser1Object->state ? 75 : 17.5f);
		bool moving = std::fabs(plat4Body->GetLinearVelocity().y) > 0.01f;
		for (const char *w : {"wheel1", "wheel2"})
			if (DisplayObject *c = C(w)) moving ? c->play() : c->stop();
	}
};

struct Level_7 : Level {
	b2WeldJoint *doorJoint;
	b2Body *door1Body, *door2Body, *tunel1Sensor;
	Lever *lever1Object;
	Water *water1Object;
	Level_7(Library *l) : Level(l, 7) {
		Init();
		b2Body *land1 = CreateBody(C("land1"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(0));
		CreateBody(C("land2"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(1));
		b2Body *land3 = CreateBody(C("land3"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(2));
		CreateBody(C("ball1"), b2_dynamicBody, true, Mat(0.8f, 0.4f, 0), GeomType::CIRCLE, G(3));
		b2Body *plat1 = CreateBody(C("plat1"), b2_kinematicBody, false, Materials::WOOD, GeomType::POLYGON, G(4));
		b2Body *plat2 = CreateBody(C("plat2"), b2_kinematicBody, false, Materials::WOOD, GeomType::POLYGON, G(5));
		b2Body *bridge1 = CreateBody(C("bridge1"), b2_kinematicBody, true, Materials::WOOD, GeomType::POLYGON, G(6));
		door1Body = CreateBody(C("door1"), b2_dynamicBody, true, Materials::WOOD, GeomType::POLYGON, G(7));
		door2Body = CreateBody(C("door2"), b2_dynamicBody, true, Materials::WOOD, GeomType::POLYGON, G(8));
		tunel1Sensor = CreateBody(C("tunel1"), b2_staticBody, false, Materials::SENSOR, GeomType::POLYGON, G(9));
		doorJoint = (b2WeldJoint *)CreateJoint(e_weldJoint, door1Body, door2Body, true,
			{b2Vec2(door1Body->GetPosition().x + 49.25f / PHYS_SCALE, door1Body->GetPosition().y)});
		CreateObject(new Killer(this, C("killer1")));
		water1Object = CreateObject(new Water(this, C("water1")));
		lever1Object = CreateObject(new Lever(this, C("lever1"), false));
		Presser *presser1 = CreateObject(new Presser(this, C("presser1"), false));
		CreateObject(new Platform(this, C("plat1"), plat1, MoveType::ENGINE, Direction::HORISONTAL, 1575, 2035, 100, -1));
		CreateObject(new Platform(this, C("plat2"), plat2, MoveType::ENGINE, Direction::HORISONTAL, 1575, 2035, 100, 1));
		CreateObject(new Platform(this, C("bridge1"), bridge1, MoveType::STATE, Direction::HORISONTAL, 2820, 2897, 75, -1, presser1));
		AngularSpring *jumper1 = CreateObject(new AngularSpring(this, C("jumper1")));
		SetCollide({land1, jumper1->body, bridge1, presser1->body, land3}, -1);
		SetSensor(tunel1Sensor, true);
		if (DisplayObject *f = C("flow")) f->goto_and_stop("in");
	}
	void Update() override {
		Level::Update();
		DisplayObject *w = water1Object->clip, *flow = C("flow");
		const char *to = lever1Object->state ? "out" : "in";
		if (lever1Object->state) {
			if (w->y() > 235) {
				w->set_y(w->y() - 0.75f);
				water1Object->bc->offset = -w->y() / PHYS_SCALE;
			}
		} else if (w->y() < 372) {
			w->set_y(w->y() + 0.75f);
			water1Object->bc->offset = -w->y() / PHYS_SCALE;
		}
		if (flow && flow->current_label() != to) {
			flow->goto_and_play(to);
			SOUND.Play("FxWaterFlow");
		}
		if (doorJoint && doorJoint->GetReactionForce(1 / PHYS_TIMESTEP).Length() > 14) {
			b2Joint *j = doorJoint;
			DestroyJoint(j);
			doorJoint = nullptr;
			SOUND.Play("FxCrack");
		}
	}
};

struct Level_8 : Level {
	static bool s1, s2, s3;
	Platform *gate1Object, *gate2Object;
	Level_8(Library *l) : Level(l, 8) {
		Init();
		b2Body *land1 = CreateBody(C("land1"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(0));
		CreateBody(C("skull1"), b2_dynamicBody, true, Materials::WOOD, GeomType::POLYGON, G(1));
		b2Body *gate1 = CreateBody(C("gate1"), b2_kinematicBody, false, Materials::STEEL, GeomType::POLYGON, G(2));
		b2Body *gate2 = CreateBody(C("gate2"), b2_kinematicBody, false, Materials::STEEL, GeomType::POLYGON, G(3));
		gate1Object = CreateObject(new Platform(this, C("gate1"), gate1, MoveType::STATE, Direction::ANGULAR, -70, 0, 20, -1));
		gate2Object = CreateObject(new Platform(this, C("gate2"), gate2, MoveType::STATE, Direction::ANGULAR, 0, 70, 20, 1));
		for (int i = 1; i <= 3; i++)
			if (DisplayObject *c = C(N("starShow", i))) c->goto_and_stop("off");
		SetCollide({gate1, gate2, land1}, -1);
	}
	void Update() override {
		Level::Update();
		// (a star taken is gone from the level when it is played again: s1..s3 remember it)
		bool *s[3] = {&s1, &s2, &s3};
		for (int i = 0; i < 3; i++) {
			DisplayObject *star = C(N("goldStar", i + 1));
			if (star && star->current_label() != "static") *s[i] = true;
			if (*s[i])
				if (DisplayObject *c = C(N("starShow", i + 1))) c->goto_and_stop("on");
		}
		gate1Object->state = gate2Object->state = s1 && s2 && s3;
	}
};
bool Level_8::s1 = false, Level_8::s2 = false, Level_8::s3 = false;

struct Level_9 : Level {
	Level_9(Library *l) : Level(l, 9) {
		Init();
		CreateBody(C("land1"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(0));
		CreateBody(C("skyJump1"), b2_staticBody, false, Materials::WOOD, GeomType::POLYGON, G(1));
		CreateBody(C("skyJump2"), b2_staticBody, false, Materials::WOOD, GeomType::POLYGON, G(2));
		CreateBody(C("skyJump3"), b2_staticBody, false, Materials::WOOD, GeomType::POLYGON, G(3));
		b2Body *lift1 = CreateBody(C("lift1"), b2_kinematicBody, true, Materials::WOOD, GeomType::POLYGON, G(4));
		CreateBody(C("stoper1"), b2_kinematicBody, false, Mat(0, 0.4f, 0.4f), GeomType::POLYGON, G(5));
		b2Body *truck1 = CreateBody(C("truck1"), b2_dynamicBody, true, Mat(2, 0.4f, 0), GeomType::POLYGON, G(6));
		b2Body *wheel1 = CreateBody(C("wheel1"), b2_dynamicBody, true, Mat(10, 0.4f, 0), GeomType::CIRCLE, G(7));
		b2Body *wheel2 = CreateBody(C("wheel2"), b2_dynamicBody, true, Mat(10, 0.4f, 0), GeomType::CIRCLE, G(8));
		b2Body *tunel1 = CreateBody(C("tunel1"), b2_staticBody, false, Materials::SENSOR, GeomType::POLYGON, G(9));
		CreateJoint(e_revoluteJoint, truck1, wheel1, false, {wheel1->GetPosition()});
		CreateJoint(e_revoluteJoint, truck1, wheel2, false, {wheel2->GetPosition()});
		Presser *presser1 = CreateObject(new Presser(this, C("presser1"), false));
		CreateObject(new Platform(this, C("lift1"), lift1, MoveType::STATE, Direction::VERTICAL, -79.2f, 330.8f, 75, 1, presser1));
		CreateObject(new Killer(this, C("killer1")));
		CreateObject(new HideLand(this, C("tunel1"), tunel1));
	}
};

struct Level_10 : Level {
	Platform *hand1Object;
	b2Body *beard1Body;
	bool beard1Touched = false;
	Level_10(Library *l) : Level(l, 10) {
		Init();
		b2Body *land1 = CreateBody(C("land1"), b2_staticBody, false, Materials::STONE, GeomType::POLYGON, G(0));
		b2Body *sphinx1 = CreateBody(C("sphinx1"), b2_staticBody, false, Materials::STONE, GeomType::POLYGON, G(1));
		CreateBody(C("pyramid1"), b2_staticBody, false, Materials::STONE, GeomType::POLYGON, G(2));
		CreateBody(C("ball1"), b2_dynamicBody, true, Mat(1.5f, 0.4f, 0.2f), GeomType::CIRCLE, G(3));
		b2Body *hand1 = CreateBody(C("hand1"), b2_kinematicBody, true, Materials::STONE, GeomType::POLYGON, G(4));
		beard1Body = CreateBody(C("beard1"), b2_kinematicBody, true, Materials::STONE, GeomType::POLYGON, G(5));
		b2Body *tail1 = CreateBody(C("tail1"), b2_kinematicBody, true, Materials::STONE, GeomType::POLYGON, G(6));
		b2Body *tunel1 = CreateBody(C("tunel1"), b2_staticBody, false, Materials::SENSOR, GeomType::POLYGON, G(7));
		b2Body *door1 = CreateBody(C("door1"), b2_kinematicBody, true, Materials::STONE, GeomType::POLYGON, G(8));
		Lever *lever1 = CreateObject(new Lever(this, C("lever1"), false));
		Presser *presser1 = CreateObject(new Presser(this, C("presser1"), false));
		hand1Object = CreateObject(new Platform(this, C("hand1"), hand1, MoveType::STATE, Direction::ANGULAR, 0, 45, 12, 1));
		CreateObject(new Platform(this, C("tail1"), tail1, MoveType::STATE, Direction::ANGULAR, 0, 38, 25, -1, lever1));
		CreateObject(new Platform(this, C("door1"), door1, MoveType::STATE, Direction::VERTICAL, -86, -46, 30, -1, presser1));
		CreateObject(new Killer(this, C("killer1")));
		CreateObject(new HideLand(this, C("tunel1"), tunel1));
		SetCollide({land1, sphinx1, hand1, beard1Body, tail1}, -1);
	}
	void Update() override {
		Level::Update();
		if (player->live && contactListener.Touch(player->body, beard1Body)) {
			if (!beard1Touched) SOUND.Play("FxSphinx");
			beard1Touched = true;
		}
		beard1Body->SetAngularVelocity(beard1Touched && C("beard1")->rotation() < 8 ? 30 * PI / 180 : 0);
		hand1Object->state = beard1Touched;
	}
};

// ------------------------------------------------------------------------------------------------ 11-15
struct Level_11 : Level {
	Level_11(Library *l) : Level(l, 11) {
		Init();
		b2Body *land1 = CreateBody(C("land1"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(0));
		b2Body *land2 = CreateBody(C("land2"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(1));
		CreateBody(C("land3"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(2));
		b2Body *ball1 = CreateBody(C("ball1"), b2_dynamicBody, true, Materials::WOOD, GeomType::CIRCLE, G(3));
		b2Body *ball2 = CreateBody(C("ball2"), b2_dynamicBody, true, Materials::WOOD, GeomType::CIRCLE, G(4));
		CreateBody(C("stand1"), b2_staticBody, false, Materials::WOOD, GeomType::POLYGON, G(5));
		for (int i = 1; i <= 4; i++) CreateObject(new LinearSpring(this, C(N("lJumper", i))));
		AngularSpring *a1 = CreateObject(new AngularSpring(this, C("aJumper1")));
		AngularSpring *a2 = CreateObject(new AngularSpring(this, C("aJumper2"), -1));
		CreateObject(new AngularSpring(this, C("aJumper3")));
		const float S = PHYS_SCALE;
		b2DistanceJoint *j1 = (b2DistanceJoint *)CreateJoint(e_distanceJoint, ground, ball1, false, {b2Vec2(2733 / S, -7.5f / S), b2Vec2(2816 / S, 73 / S)});
		b2DistanceJoint *j2 = (b2DistanceJoint *)CreateJoint(e_distanceJoint, ground, ball2, false, {b2Vec2(3114 / S, -7.5f / S), b2Vec2(3033.5f / S, 74 / S)});
		j1->SetFrequency(50);
		j2->SetFrequency(50);
		SetCollide({land1, a1->body}, -1);
		SetCollide({land2, a2->body}, -1);
		b2Body *killer1 = CreateBody(C("killer1"), b2_staticBody, false, Materials::WOOD, GeomType::POLYGON, G(6));
		SetSensor(killer1, true);
		CreateObject(new KillerBody(this, C("killer1"), killer1));
	}
};

struct Level_12 : Level {
	Lever *lever1Object;
	b2WeldJoint *magnet1WeldJoint = nullptr;
	b2DistanceJoint *magnet1Joint;
	b2Body *magnet1Body;
	Presser *presser2Object;
	Level_12(Library *l) : Level(l, 12) {
		Init();
		CreateBody(C("land1"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(0));
		for (int i = 1; i <= 5; i++) CreateBody(C(N("box", i)), b2_dynamicBody, true, Materials::STEEL, GeomType::POLYGON, G(1));
		CreateBody(C("cabine1WheelOut1"), b2_kinematicBody, false, Materials::STEEL, GeomType::POLYGON, G(2));
		CreateBody(C("cabine1WheelOut2"), b2_kinematicBody, false, Materials::STEEL, GeomType::POLYGON, G(3));
		b2Body *cabine1 = CreateBody(C("cabine1"), b2_kinematicBody, false, Materials::STEEL, GeomType::POLYGON, G(4));
		magnet1Body = CreateBody(C("magnet1"), b2_dynamicBody, true, Mat(50, 0.4f, 0), GeomType::POLYGON, G(5));
		C("magnet1")->goto_and_stop(61);
		const float S = PHYS_SCALE;
		magnet1Joint = (b2DistanceJoint *)CreateJoint(e_distanceJoint, cabine1, magnet1Body, true, {b2Vec2(594 / S, 70 / S), b2Vec2(594 / S, 114 / S)});
		CreateJoint(e_prismaticJoint, cabine1, magnet1Body, true, {magnet1Body->GetPosition(), b2Vec2(0, 1)});
		CreateObject(new Water(this, C("water1")));
		CreateObject(new LinearSpring(this, C("jumper1")));
		Presser *presser1 = CreateObject(new Presser(this, C("presser1"), false));
		presser2Object = CreateObject(new Presser(this, C("presser2"), false));
		lever1Object = CreateObject(new Lever(this, C("lever1"), false));
		Platform *cab = CreateObject(new Platform(this, C("cabine1"), cabine1, MoveType::ENGINE, Direction::HORISONTAL, 392, 1189, 70, 1, presser1));
		for (const char *w : {"wheelIn3", "wheelIn4"})
			if (DisplayObject *x = C("cabine1")->child(w)) cab->wheels.push_back(x);
		lever1Object->body->SetAngularDamping(2);
	}
	static b2Body *Other(b2Contact *c, b2Body *b) {
		return c->GetFixtureA()->GetBody() == b ? c->GetFixtureB()->GetBody() : c->GetFixtureA()->GetBody();
	}
	void Update() override {
		Level::Update();
		b2Body *box = nullptr;
		DisplayObject *magnet = C("magnet1");
		if (!contactListener.IsTouching(magnet1Body)) {
			float a = magnet1Body->GetAngle() * 180 / PI;
			if (std::fabs(a) > 15) magnet1Body->SetAngularVelocity(-a / 30);
		}
		if (lever1Object->state) {
			for (b2ContactEdge *e = magnet1Body->GetContactList(); e; e = e->next) {
				if (!e->contact->IsTouching() || IsSensor(e->contact)) continue;
				box = Other(e->contact, magnet1Body);
				BodyData *ud = box ? UD(box) : nullptr;
				if (ud && ud->object && ud->object->clip->name.find("box") != std::string::npos && !magnet1WeldJoint) {
					b2WorldManifold wm;
					e->contact->GetWorldManifold(&wm);
					magnet1WeldJoint = (b2WeldJoint *)CreateJoint(e_weldJoint, magnet1Body, box, true, {wm.points[0]});
				}
			}
			if (magnet->current_label() != "on" && magnet->current_label() != "work") magnet->goto_and_play("on");
		} else {
			if (magnet1WeldJoint) {
				b2Joint *j = magnet1WeldJoint;
				DestroyJoint(j);
				magnet1WeldJoint = nullptr;
			}
			if (magnet->current_label() != "off") magnet->goto_and_play("off");
		}
		if (presser2Object->state) {
			bool under = false; // the box held stands on something
			if (magnet1WeldJoint && box) {
				for (b2ContactEdge *e = box->GetContactList(); e; e = e->next)
					if (e->contact->IsTouching() && !IsSensor(e->contact) && Other(e->contact, box) != magnet1Body) under = true;
			}
			if (magnet1Joint->GetLength() < 10 && (!contactListener.IsTouching(magnet1Body) || (magnet1WeldJoint && !under)))
				magnet1Joint->SetLength(magnet1Joint->GetLength() + 0.05f);
		} else if (magnet1Joint->GetLength() > 1.47f) {
			magnet1Joint->SetLength(magnet1Joint->GetLength() - 0.05f);
		}
	}
};

struct Level_13 : Level {
	Platform *press1Object, *press2Object;
	Level_13(Library *l) : Level(l, 13) {
		Init();
		CreateBody(C("land1"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(0));
		b2Body *tunel1 = CreateBody(C("tunel1"), b2_staticBody, false, Materials::SENSOR, GeomType::POLYGON, G(1));
		CreateBody(C("land2"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(2));
		b2Body *press1 = CreateBody(C("press1"), b2_kinematicBody, false, Materials::STEEL, GeomType::POLYGON, G(3));
		b2Body *press2 = CreateBody(C("press2"), b2_kinematicBody, false, Materials::STEEL, GeomType::POLYGON, G(4));
		CreateBody(C("box1"), b2_dynamicBody, true, Mat(0.3f, 0.5f, 0), GeomType::POLYGON, G(5));
		b2Body *plat1 = CreateBody(C("plat1"), b2_kinematicBody, false, Materials::WOOD, GeomType::POLYGON, G(6));
		b2Body *plat2 = CreateBody(C("plat2"), b2_kinematicBody, false, Materials::WOOD, GeomType::POLYGON, G(7));
		b2Body *plat3 = CreateBody(C("plat3"), b2_kinematicBody, false, Materials::WOOD, GeomType::POLYGON, G(8));
		CreateBody(C("plan1"), b2_dynamicBody, true, Materials::WOOD, GeomType::POLYGON, G(9));
		CreateBody(C("plan2"), b2_dynamicBody, true, Materials::WOOD, GeomType::POLYGON, G(10));
		CreateBody(C("plan3"), b2_dynamicBody, true, Materials::WOOD, GeomType::POLYGON, G(11));
		b2Body *exitPlat = CreateBody(C("exitPlat"), b2_dynamicBody, true, Mat(2, 0.4f, 0), GeomType::POLYGON, G(12));
		b2Body *exitBody = CreateBody(C("exit"), b2_dynamicBody, true, Mat(0.01f, 0, 0), GeomType::POLYGON, G(13));
		SetSensor(exitBody, true);
		CreateJoint(e_weldJoint, exitPlat, exitBody, false, {exitBody->GetPosition()});
		CreateJoint(e_revoluteJoint, exitPlat, ground, false, {exitPlat->GetPosition()});
		CreateObject(new LinearSpring(this, C("jumper1")));
		CreateObject(new LinearSpring(this, C("jumper2")));
		CreateObject(new Killer(this, C("killer1")));
		CreateObject(new Platform(this, C("plat1"), plat1, MoveType::ENGINE, Direction::VERTICAL, 55, 165, 60, 1));
		CreateObject(new Platform(this, C("plat2"), plat2, MoveType::ENGINE, Direction::VERTICAL, 55, 165, 60, -1));
		CreateObject(new Platform(this, C("plat3"), plat3, MoveType::ENGINE, Direction::VERTICAL, 55, 165, 60, 1));
		press1Object = CreateObject(new Platform(this, C("press1"), press1, MoveType::ENGINE, Direction::HORISONTAL, 103, 209, 27, 1));
		press2Object = CreateObject(new Platform(this, C("press2"), press2, MoveType::ENGINE, Direction::HORISONTAL, 229, 335, 27, -1));
		CreateObject(new HideLand(this, C("tunel1"), tunel1));
		if (checkPoint < 1) {
			SOUND.Play("FxPress");
		} else {
			press1Object->state = false;
			press2Object->state = false;
		}
	}
	void Update() override {
		Level::Update();
		float x1 = C("press1")->x() + 9, x2 = C("press2")->x() - 9;
		for (const char *p : {"pin1", "pin2"})
			if (DisplayObject *c = C(p)) c->set_x(x1);
		for (const char *p : {"pin3", "pin4"})
			if (DisplayObject *c = C(p)) c->set_x(x2);
		if (C("press1")->x() < 103.5f) press1Object->state = false;
		if (C("press2")->x() > 334.5f) press2Object->state = false;
	}
};

struct Level_14 : Level {
	b2Body *svinBody;
	int busekChannel = 0;
	Level_14(Library *l) : Level(l, 14) {
		Init();
		CreateBody(C("land1"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(0));
		CreateBody(C("land2"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(1));
		CreateBody(C("ball1"), b2_dynamicBody, true, Mat(3, 0.4f, 0), GeomType::CIRCLE, G(2));
		b2Body *lift1 = CreateBody(C("lift1"), b2_kinematicBody, true, Materials::WOOD, GeomType::POLYGON, G(3));
		b2Body *triangle1 = CreateBody(C("triangle1"), b2_staticBody, true, Materials::WOOD, GeomType::POLYGON, G(4));
		b2Body *plat1 = CreateBody(C("plat1"), b2_dynamicBody, true, Materials::WOOD, GeomType::POLYGON, G(5));
		CreateBody(C("plat2"), b2_staticBody, false, Materials::WOOD, GeomType::POLYGON, G(6));
		b2Body *tunel1 = CreateBody(C("tunel1"), b2_staticBody, false, Materials::SENSOR, GeomType::POLYGON, G(7));
		svinBody = CreateBody(C("svin"), b2_staticBody, false, Materials::WOOD, GeomType::POLYGON, G(8));
		CreateJoint(e_revoluteJoint, plat1, triangle1, false, {plat1->GetPosition()});
		Presser *presser1 = CreateObject(new Presser(this, C("presser1"), false));
		CreateObject(new Platform(this, C("lift1"), lift1, MoveType::STATE, Direction::VERTICAL, -8, 298, 75, -1, presser1));
		CreateObject(new HideLand(this, C("tunel1"), tunel1));
		for (int i = 1; i <= 9; i++) CreateObject(new LinearSpring(this, C(N("jump", i))));
	}
	void Update() override {
		Level::Update();
		if (busekChannel && !SOUND.playing(busekChannel)) busekChannel = 0; // (busekChannelComplite)
		if (player->live && contactListener.Touch(player->body, svinBody) && !busekChannel) busekChannel = SOUND.Play("FxBusek");
	}
};

struct Level_15 : Level {
	Platform *plat2Object, *door1Object, *door2Object, *door3Object, *door4Object;
	b2Body *nail1Body, *plat2Body, *truck1Body;
	Lever *lever1Object;
	Presser *presser1Object, *presser2Object;
	b2Joint *ball1Joint;
	std::vector<b2Body *> rope;
	Level_15(Library *l) : Level(l, 15) {
		Init();
		b2Body *land1 = CreateBody(C("land1"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(0));
		b2Body *land2 = CreateBody(C("land2"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(1));
		b2Body *ball1 = CreateBody(C("ball1"), b2_dynamicBody, true, Mat(0.5f, 0.4f, 0.2f), GeomType::CIRCLE, G(2));
		nail1Body = CreateBody(C("nail1"), b2_staticBody, true, Mat(0.5f, 0.4f, 0.2f), GeomType::CIRCLE, G(3));
		CreateBody(C("wall1"), b2_staticBody, false, Materials::WOOD, GeomType::POLYGON, G(4));
		b2Body *box1 = CreateBody(C("box1"), b2_dynamicBody, true, Mat(0.25f, 0.3f, 0), GeomType::POLYGON, G(5));
		for (int i = 0; i <= 6; i++) rope.push_back(CreateBody(C(N("rope", i)), b2_dynamicBody, true, Mat(3, 0.4f, 0), GeomType::POLYGON, G(6)));
		b2Body *door1 = CreateBody(C("door1"), b2_kinematicBody, false, Materials::STEEL, GeomType::POLYGON, G(7));
		b2Body *door2 = CreateBody(C("door2"), b2_kinematicBody, false, Materials::STEEL, GeomType::POLYGON, G(8));
		b2Body *door3 = CreateBody(C("door3"), b2_kinematicBody, false, Materials::STEEL, GeomType::POLYGON, G(9));
		b2Body *door4 = CreateBody(C("door4"), b2_kinematicBody, false, Materials::STEEL, GeomType::POLYGON, G(10));
		truck1Body = CreateBody(C("truck1"), b2_dynamicBody, true, Mat(0.5f, 0.4f, 0), GeomType::POLYGON, G(11));
		b2Body *wheel1 = CreateBody(C("wheel1"), b2_dynamicBody, true, Mat(10, 0.4f, 0), GeomType::CIRCLE, G(12));
		b2Body *wheel2 = CreateBody(C("wheel2"), b2_dynamicBody, true, Mat(10, 0.4f, 0), GeomType::CIRCLE, G(13));
		CreateBody(C("plat1"), b2_staticBody, false, Materials::WOOD, GeomType::POLYGON, G(14));
		plat2Body = CreateBody(C("plat2"), b2_kinematicBody, false, Mat(1, 0.2f, 0), GeomType::POLYGON, G(15));
		// (two more shapes on land1's place: the truck's rails)
		b2Body *rail1 = CreateBody(C("land1"), b2_staticBody, false, Mat(1, 0.4f, 0), GeomType::POLYGON, G(16));
		b2Body *rail2 = CreateBody(C("land1"), b2_staticBody, false, Mat(1, 0.4f, 0), GeomType::POLYGON, G(17));
		CreateJoint(e_revoluteJoint, nail1Body, rope[0], false, {nail1Body->GetPosition()});
		for (int i = 0; i <= 5; i++) CreateJoint(e_revoluteJoint, rope[i], rope[i + 1], false, {rope[i]->GetPosition()});
		ball1Joint = CreateJoint(e_revoluteJoint, rope[6], ball1, false, {rope[6]->GetPosition()});
		CreateJoint(e_revoluteJoint, truck1Body, wheel1, false, {wheel1->GetPosition()});
		CreateJoint(e_revoluteJoint, truck1Body, wheel2, false, {wheel2->GetPosition()});
		lever1Object = CreateObject(new Lever(this, C("lever1"), false));
		presser1Object = CreateObject(new Presser(this, C("presser1"), false));
		presser2Object = CreateObject(new Presser(this, C("presser2"), false));
		Presser *presser3 = CreateObject(new Presser(this, C("presser3"), false));
		door1Object = CreateObject(new Platform(this, C("door1"), door1, MoveType::STATE, Direction::VERTICAL, 134, 159, 0, -1, presser1Object));
		door2Object = CreateObject(new Platform(this, C("door2"), door2, MoveType::STATE, Direction::VERTICAL, 214, 239, 0, 1, presser1Object));
		door3Object = CreateObject(new Platform(this, C("door3"), door3, MoveType::STATE, Direction::VERTICAL, 134, 159, 0, -1, presser2Object));
		door4Object = CreateObject(new Platform(this, C("door4"), door4, MoveType::STATE, Direction::VERTICAL, 214, 239, 0, 1, presser2Object));
		plat2Object = CreateObject(new Platform(this, C("plat2"), plat2Body, MoveType::STATE, Direction::VERTICAL, 214, 314, 30, -1, presser3));
		SetCollide({land1, land2, door1, door2}, -1);
		SetCollide({player->body, box1}, 0, 1, 15);
		SetCollide({truck1Body}, 0, 17, 255);
		SetCollide({rail1, rail2}, 0, 16, 15);
	}
	void Update() override {
		Level::Update();
		if (lever1Object->state) DestroyJoint(ball1Joint); // (every frame in the original: once here)
		float s1 = presser1Object->state ? 175 : 30, s2 = presser2Object->state ? 175 : 30;
		door1Object->set_speed(s1);
		door2Object->set_speed(s1);
		door3Object->set_speed(s2);
		door4Object->set_speed(s2);
		plat2Body->SetLinearVelocity(b2Vec2(truck1Body->GetLinearVelocity().x, plat2Body->GetLinearVelocity().y));
		DisplayObject *plat2 = C("plat2"), *truck1 = C("truck1"), *spring1 = C("spring1");
		if (std::fabs(plat2->x() - truck1->x()) > 2)
			plat2Body->SetTransform(b2Vec2(truck1Body->GetPosition().x, plat2Body->GetPosition().y), plat2Body->GetAngle());
		if (spring1) {
			spring1->set_x(truck1->x());
			spring1->set_scale(0.8f + 0.4f * (plat2->y() - 214) / 100, 1 - 0.7f * (plat2->y() - 214) / 100);
		}
	}
};

// ------------------------------------------------------------------------------------------------ 16-20
struct Level_16 : Level {
	std::vector<b2Body *> dises, cracks;
	Level_16(Library *l) : Level(l, 16) {
		Init();
		CreateBody(C("land1"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(0));
		CreateBody(C("land2"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(1));
		for (int i = 1; i <= 11; i++) {
			b2Body *b = CreateBody(C(N("static", i)), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(2));
			UD(b)->oneSide = true;
		}
		for (int i = 1; i <= 4; i++) {
			DisplayObject *c = C(N("move", i));
			b2Body *b = CreateBody(c, b2_kinematicBody, false, Materials::GROUND, GeomType::POLYGON, G(3));
			UD(b)->oneSide = true;
			CreateObject(new Platform(this, c, b, MoveType::ENGINE, Direction::HORISONTAL, 153, 466, 50));
		}
		for (int i = 1; i <= 5; i++) {
			DisplayObject *c = C(N("crack", i));
			c->goto_and_stop("live");
			b2Body *b = CreateBody(c, b2_kinematicBody, false, Materials::GROUND, GeomType::POLYGON, G(4));
			UD(b)->oneSide = true;
			UD(b)->destroy = true;
			cracks.push_back(b);
		}
		for (int i = 1; i <= 7; i++) {
			DisplayObject *c = C(N("dis", i));
			b2Body *b = CreateBody(c, b2_kinematicBody, false, Materials::GROUND, GeomType::POLYGON, G(5));
			c->goto_and_stop("live");
			UD(b)->oneSide = true;
			dises.push_back(b);
		}
		CreateObject(new Killer(this, C("killer1")));
		CreateObject(new Killer(this, C("killer2")));
	}
	void Update() override {
		Level::Update();
		player->Up = true;
		for (b2Body *d : dises) {
			if (Dead(d) || !player->live) continue;
			if (contactListener.Touch(player->body, d)) {
				UD(d)->clip->goto_and_play("kill");
				DestroyBody(d);
				SOUND.Play("FxDisPlat");
			}
		}
	}
};

struct Level_17 : Level {
	Level_17(Library *l) : Level(l, 17) {
		Init();
		CreateBody(C("land1"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(0));
		b2Body *land2 = CreateBody(C("land2"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(1));
		CreateBody(C("land3"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(2));
		b2Body *swing1 = CreateBody(C("swing1"), b2_dynamicBody, true, Mat(4, 0.6f, 0), GeomType::POLYGON, G(3));
		b2Body *swing2 = CreateBody(C("swing2"), b2_dynamicBody, true, Mat(4, 0.6f, 0), GeomType::POLYGON, G(4));
		CreateBody(C("stand1"), b2_staticBody, false, Materials::WOOD, GeomType::POLYGON, G(5));
		b2Body *truck1 = CreateBody(C("truck1"), b2_dynamicBody, true, Mat(2, 0.4f, 0), GeomType::POLYGON, G(6));
		b2Body *wheel1 = CreateBody(C("wheel1"), b2_dynamicBody, true, Mat(10, 0.4f, 0), GeomType::CIRCLE, G(7));
		b2Body *wheel2 = CreateBody(C("wheel2"), b2_dynamicBody, true, Mat(10, 0.4f, 0), GeomType::CIRCLE, G(8));
		CreateBody(C("stoper1"), b2_staticBody, false, Mat(1, 0.2f, 0), GeomType::POLYGON, G(9));
		CreateBody(C("wall1"), b2_staticBody, false, Materials::WOOD, GeomType::POLYGON, G(10));
		CreateJoint(e_revoluteJoint, swing1, ground, false, {swing1->GetPosition()});
		CreateJoint(e_revoluteJoint, swing2, ground, false, {swing2->GetPosition()});
		CreateJoint(e_revoluteJoint, truck1, wheel1, false, {wheel1->GetPosition()});
		CreateJoint(e_revoluteJoint, truck1, wheel2, false, {wheel2->GetPosition()});
		AngularSpring *jumper1 = CreateObject(new AngularSpring(this, C("jumper1")));
		CreateObject(new LinearSpring(this, C("jumper2")));
		CreateObject(new Killer(this, C("killer1")));
		SetCollide({jumper1->body, land2}, -1);
	}
};

struct Level_18 : Level {
	Helicopter *helicopter1Object;
	Killer *killer1Object, *killer2Object;
	Level_18(Library *l) : Level(l, 18) {
		Init();
		b2Body *land1 = CreateBody(C("land1"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(0));
		CreateBody(C("land2"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(1));
		b2Body *land3 = CreateBody(C("land3"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(2));
		CreateBody(C("land4"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(3));
		b2Body *gate1 = CreateBody(C("gate1"), b2_kinematicBody, false, Materials::STEEL, GeomType::POLYGON, G(4));
		b2Body *gate2 = CreateBody(C("gate2"), b2_kinematicBody, false, Materials::STEEL, GeomType::POLYGON, G(5));
		Lever *lever1 = CreateObject(new Lever(this, C("lever1"), false));
		helicopter1Object = CreateObject(new Helicopter(this, C("helicopter1")));
		killer1Object = CreateObject(new Killer(this, C("killer1")));
		killer2Object = CreateObject(new Killer(this, C("killer2")));
		CreateObject(new Platform(this, C("gate1"), gate1, MoveType::STATE, Direction::ANGULAR, -70, 0, 20, -1, lever1));
		CreateObject(new Platform(this, C("gate2"), gate2, MoveType::STATE, Direction::ANGULAR, 0, 70, 20, 1, lever1));
		b2Fixture *stop1 = CreateFixture(land1, Materials::SENSOR, GeomType::POLYGON, G(6));
		b2Fixture *stop2 = CreateFixture(land3, Materials::SENSOR, GeomType::POLYGON, G(7));
		stop1->SetSensor(true);
		stop2->SetSensor(true);
		helicopter1Object->airStops.push_back(stop1);
		helicopter1Object->airStops.push_back(stop2);
		CreateObject(new Water(this, C("water1")));
		SetCollide({gate1, gate2, land3}, -1);
	}
	void IncrementTimers() override {
		Level::IncrementTimers();
		helicopter1Object->IncrementTimers();
	}
	void Update() override {
		Level::Update();
		if (helicopter1Object->HitTest(killer1Object, true)) helicopter1Object->health -= 7;
		if (helicopter1Object->HitTest(killer2Object, true)) helicopter1Object->health -= 7;
	}
};

struct Level_19 : Level {
	static int launched;
	int goTimerFrames = 0;
	b2Body *killer1Body;
	Level_19(Library *l) : Level(l, 19) {
		Init();
		launched++;
		CreateBody(C("land1"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(0));
		CreateBody(C("land2"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(1));
		CreateBody(C("land3"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(2));
		C("killer1")->goto_and_stop("live");
		killer1Body = CreateBody(C("killer1"), b2_dynamicBody, true, Mat(3, 0.4f, 0.2f), GeomType::CIRCLE, G(3));
		SetCollide({rightFrameBody, killer1Body}, -1);
		goTimerFrames = launched == 1 ? 101 : 22;
		if (launched != 1)
			if (DisplayObject *go = C("go")) go->goto_and_play("go");
	}
	void IncrementTimers() override {
		Level::IncrementTimers();
		if (goTimerFrames > 0) goTimerFrames--;
	}
	void Update() override {
		if (goTimerFrames == 0) Level::Update();
		if (killer1Body && player->live && contactListener.Touch(player->body, killer1Body)) player->Kill();
		if (winTimerFrames > 0 && killer1Body) {
			DestroyBody(killer1Body);
			killer1Body = nullptr;
			C("killer1")->goto_and_play("kill");
			SOUND.Play("FxCrash");
		}
		if (exitObject && C("killer1")->hit_test_object(exitObject->clip)) {
			exitObject->clip->goto_and_stop("burn");
			if (exitObject->work) SOUND.Play("FxFireFlag");
			exitObject->work = false;
		}
	}
};
int Level_19::launched = 0;

struct Level_20 : Level {
	static bool killBlack;
	Platform *door1Object, *door2Object, *door3Object, *door4Object;
	b2Body *nail1Body, *cage1Body, *magnet1Body, *killer1Body, *killer2Body, *land1Body;
	b2Joint *cage1Joint;
	Player *pink, *black = nullptr;
	HideLand *hideLand1, *hideLand2;
	bool helpChannel = false;
	int kickTimerFrames = 0, preFightTimerFrames = 0;
	std::vector<b2Body *> rope;
	Level_20(Library *l) : Level(l, 20) {
		Init();
		land1Body = CreateBody(C("land1"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(0));
		CreateBody(C("land2"), b2_staticBody, false, Materials::GROUND, GeomType::POLYGON, G(1));
		b2Body *door1 = CreateBody(C("door1"), b2_kinematicBody, false, Materials::GROUND, GeomType::POLYGON, G(2));
		b2Body *door2 = CreateBody(C("door2"), b2_kinematicBody, false, Materials::GROUND, GeomType::POLYGON, G(3));
		b2Body *door3 = CreateBody(C("door3"), b2_kinematicBody, false, Materials::GROUND, GeomType::POLYGON, G(4));
		b2Body *door4 = CreateBody(C("door4"), b2_kinematicBody, false, Materials::GROUND, GeomType::POLYGON, G(5));
		C("cage1")->goto_and_stop("ok");
		cage1Body = CreateBody(C("cage1"), b2_dynamicBody, true, Mat(0.25f, 0.4f, 0), GeomType::POLYGON, G(6));
		door1Object = CreateObject(new Platform(this, C("door1"), door1, MoveType::STATE, Direction::HORISONTAL, 243, 316, 25, -1));
		door2Object = CreateObject(new Platform(this, C("door2"), door2, MoveType::STATE, Direction::HORISONTAL, 316, 389, 25, 1));
		door3Object = CreateObject(new Platform(this, C("door3"), door3, MoveType::STATE, Direction::ANGULAR, 0, 90, 30, 1));
		door4Object = CreateObject(new Platform(this, C("door4"), door4, MoveType::STATE, Direction::ANGULAR, -90, 0, 30, -1));
		killer1Body = CreateBody(C("killer1"), b2_dynamicBody, true, Materials::STEEL, GeomType::POLYGON, G(7));
		killer2Body = CreateBody(C("killer2"), b2_dynamicBody, true, Materials::STEEL, GeomType::POLYGON, G(8));
		nail1Body = CreateBody(C("nail1"), b2_kinematicBody, true, Mat(2, 0.4f, 0.2f), GeomType::CIRCLE, G(9));
		for (int i = 0; i <= 9; i++) rope.push_back(CreateBody(C(N("rope", i)), b2_dynamicBody, true, Mat(2, 0.4f, 0), GeomType::POLYGON, G(10)));
		magnet1Body = CreateBody(C("magnet1"), b2_dynamicBody, true, Mat(0.25f, 0.4f, 0), GeomType::POLYGON, G(11));
		C("magnet1")->goto_and_stop(61);
		b2RevoluteJoint *k1 = (b2RevoluteJoint *)CreateJoint(e_revoluteJoint, land1Body, killer1Body, false, {killer1Body->GetPosition()});
		k1->EnableMotor(true);
		k1->SetMaxMotorTorque(100);
		k1->SetMotorSpeed(5);
		b2RevoluteJoint *k2 = (b2RevoluteJoint *)CreateJoint(e_revoluteJoint, land1Body, killer2Body, false, {killer2Body->GetPosition()});
		k2->EnableMotor(true);
		k2->SetMaxMotorTorque(100);
		k2->SetMotorSpeed(-5);
		CreateJoint(e_revoluteJoint, nail1Body, rope[0], false, {nail1Body->GetPosition()});
		for (int i = 0; i <= 8; i++) CreateJoint(e_revoluteJoint, rope[i], rope[i + 1], false, {rope[i]->GetPosition()});
		CreateJoint(e_revoluteJoint, rope[9], magnet1Body, false, {rope[9]->GetPosition()});
		cage1Joint = CreateJoint(e_weldJoint, magnet1Body, cage1Body, true, {cage1Body->GetPosition()});
		// The cage rests on the trapdoor through the fight; when the doors slide apart they dragged it round by a
		// corner, tilted it some 45 degrees and wedged it between the two hinged doors, where it stuck for seconds
		// (or fell onto the saws). Hanging from the magnet, the cage stays upright; let go, it turns freely.
		cage1Body->SetFixedRotation(true);
		hideLand1 = CreateObject(new HideLand(this, C("tunel1")));
		hideLand2 = CreateObject(new HideLand(this, C("tunel2")));
		pink = CreateObject(new Player(this, C("pinkMC")));
		door1Object->state = door2Object->state = door3Object->state = door4Object->state = false;
		hideLand1->visible = hideLand2->visible = true;
		DisplayObject *fight = C("fight");
		if (killBlack) {
			C("healthShow")->visible = false;
			Remove(C("blackMC"));
			fight->goto_and_play("help");
			SOUND.StopLoop();
			SOUND.Play("LoopHelp");
			helpChannel = true;
		} else {
			black = CreateObject(new Player(this, C("blackMC")));
			player->control = false;
			fight->visible = false;
			fight->stop();
			preFightTimerFrames = 23;
			SOUND.Play("LoopBattle");
		}
	}
	void IncrementTimers() override {
		Level::IncrementTimers();
		if (black) black->IncrementTimers();
		pink->IncrementTimers();
		if (kickTimerFrames > 0) kickTimerFrames--;
		if (preFightTimerFrames > 0 && --preFightTimerFrames == 0) {
			// preFightHandler
			C("fight")->visible = true;
			C("fight")->play();
			player->control = true;
		}
	}
	void Update() override {
		Level::Update();
		if (black && player->control) {
			black->Up = true;
			black->Left = black->clip->x() > player->clip->x();
			black->Right = !black->Left;
			if (player->live && black->live && contactListener.Touch(player->body, black->body) && kickTimerFrames == 0) {
				if (player->clip->y() < black->clip->y()) {
					float h = black->health - 2 * player->body->GetLinearVelocity().Length();
					SOUND.Play(h > 0 ? "FxKick1" : "FxKick3");
					black->health = h;
				} else {
					player->health -= 2 * black->body->GetLinearVelocity().Length();
					SOUND.Play("FxKick2");
				}
				kickTimerFrames = 16;
			}
			if (DisplayObject *hs = C("healthShow")) {
				if (DisplayObject *r = hs->child("red")) r->set_scale(std::max(0.0f, player->health / 100), r->scale_y());
				if (DisplayObject *b = hs->child("black")) b->set_scale(std::max(0.0f, black->health / 100), b->scale_y());
			}
		}
		if (killBlack || !black->live) {
			if (!helpChannel) {
				SOUND.Play("LoopHelp");
				helpChannel = true;
			}
			if (!killBlack) C("fight")->goto_and_play("help");
			killBlack = true;
			door1Object->state = door2Object->state = door3Object->state = door4Object->state = true;
			hideLand1->visible = hideLand2->visible = false;
			C("healthShow")->visible = false;
			if (C("nail1")->y() < -160 && cage1Joint) {
				nail1Body->SetLinearVelocity(b2Vec2(0, 0.89f));
			} else {
				nail1Body->SetLinearVelocity(b2Vec2(0, -0.89f));
				if (cage1Joint) {
					DestroyJoint(cage1Joint);
					if (!Dead(cage1Body)) cage1Body->SetFixedRotation(false);
					SOUND.StopLoop();
					SOUND.Play("FxHelpEnd");
				}
			}
			if (!Dead(cage1Body) &&
				(contactListener.Touch(cage1Body, land1Body) || contactListener.Touch(cage1Body, killer1Body) || contactListener.Touch(cage1Body, killer2Body))) {
				if (cage1Joint) cage1Joint = nullptr; // (destroyed with the body)
				DestroyBody(cage1Body);
				C("cage1")->goto_and_play("kill");
			}
			if (player->live && (contactListener.Touch(player->body, killer1Body) || contactListener.Touch(player->body, killer2Body))) player->Kill();
			if (pink->live && (contactListener.Touch(pink->body, killer1Body) || contactListener.Touch(pink->body, killer2Body))) pink->Kill();
			if (player->live && pink->live && contactListener.Touch(player->body, pink->body)) {
				if (winTimerFrames == 0) SOUND.Play("FxKiss");
				Win();
			}
			if (!pink->live) Lose();
		}
	}
};
bool Level_20::killBlack = false;

// ------------------------------------------------------------------------------------------------
Level *CreateLevel(Library *lib, int n) {
	switch (n) {
	case 1: return new Level_1(lib);
	case 2: return new Level_2(lib);
	case 3: return new Level_3(lib);
	case 4: return new Level_4(lib);
	case 5: return new Level_5(lib);
	case 6: return new Level_6(lib);
	case 7: return new Level_7(lib);
	case 8: return new Level_8(lib);
	case 9: return new Level_9(lib);
	case 10: return new Level_10(lib);
	case 11: return new Level_11(lib);
	case 12: return new Level_12(lib);
	case 13: return new Level_13(lib);
	case 14: return new Level_14(lib);
	case 15: return new Level_15(lib);
	case 16: return new Level_16(lib);
	case 17: return new Level_17(lib);
	case 18: return new Level_18(lib);
	case 19: return new Level_19(lib);
	case 20: return new Level_20(lib);
	}
	return nullptr;
}

// Game.ResetLevelInfo's statics (and level 8's stars, which the original never reset: a new run starts without them)
void ResetLevelStatics(bool newLevel) {
	Level_19::launched = 0;
	Level_20::killBlack = false;
	if (newLevel) Level_8::s1 = Level_8::s2 = Level_8::s3 = false;
}

// ------------------------------------------------------------------------------------------------ frame scripts
void SetupFrameScripts(Library *lib) {
	DisplayObject::clear_frame_scripts();
	auto set = [&](const char *cls, DisplayObject::FrameScript fn) {
		if (Symbol *s = lib->by_class(cls)) DisplayObject::set_frame_script(s, fn);
		else plat::log("rb3: no class %s for its frame script", cls);
	};
	auto stops = [&](const char *cls, std::initializer_list<int> frames) {
		std::vector<int> v(frames);
		set(cls, [v](DisplayObject *o, int f) {
			for (int x : v)
				if (f == x) o->stop();
		});
	};
	stops("redball3_fla.Blackball_252", {1, 13});
	stops("redball3_fla.Cage1_266", {15});
	stops("redball3_fla.Checkpoint_31", {20});
	stops("redball3_fla.Fight_274", {55, 116});
	stops("redball3_fla.Finish_10", {20});
	stops("redball3_fla.Goldstar_26", {20});
	set("redball3_fla.Helicopterpart11_226", [](DisplayObject *o, int f) {
		if (f == 35) o->goto_and_play("right loop");
		if (f == 60 || f == 119) o->stop();
		if (f == 94) o->goto_and_play("left loop");
	});
	set("redball3_fla.Helicopterpart12_227", [](DisplayObject *o, int f) {
		if (f == 35) o->goto_and_play("up loop");
		if (f == 60) o->stop();
	});
	stops("redball3_fla.Helicopterpart5_220", {6, 11});
	stops("redball3_fla.Killer1_317", {18});
	stops("redball3_fla.Lightpart2_228", {48});
	set("redball3_fla.Magnet1_272", [](DisplayObject *o, int f) {
		if (f == 49) o->goto_and_play("work");
		if (f == 61) o->stop();
	});
	stops("redball3_fla.Motion_6", {16});
	stops("redball3_fla.Pinkball_249", {1, 2, 14});
	stops("redball3_fla.PlatCrack_326", {11});
	stops("redball3_fla.PlatDis_329", {11});
	stops("redball3_fla.Redball_13", {1, 13, 14, 26, 27});
	stops("redball3_fla.Redball_230", {1, 13});
	stops("redball3_fla.Silverstar_23", {12});
	set("redball3_fla.Timeline_345", [](DisplayObject *o, int f) {
		if (f == 5) o->goto_and_play(1);
	});
	stops("redball3_fla.Timeline_392", {1});
	stops("redball3_fla.Timeline_411", {187});
	stops("redball3_fla.Timeline_414", {29});
	stops("redball3_fla.Timeline_460", {23});
	stops("redball3_fla.Timeline_463", {951});
	stops("redball3_fla.boomHelicopter_229", {13});
	set("redball3_fla.go_321", [](DisplayObject *o, int f) {
		if (f == 1 || f == 26 || f == 51) SOUND.Play("Fx321");
		if (f == 75) SOUND.Play("FxGo");
		if (f == 100) {
			o->stop();
			o->visible = false; // (removed from its parent: the level keeps its pointer)
		}
	});
	stops("redball3_fla.tube2part_138", {150, 300});
	set("redball3_fla.wheel1_37", [](DisplayObject *o, int f) {
		if (f == 24) o->goto_and_play("rotate");
	});
	stops("redball3_fla.Embeded_8", {1});
	stops("Splash", {49});
}

} // namespace rb3
