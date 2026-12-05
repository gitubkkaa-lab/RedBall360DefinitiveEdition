// Red Ball 3 (Tournament Edition): Level, Player and the GameObjects, the contact listener and the buoyancy
// controller, ported from the game's ActionScript 3 (Box2DFlash 2.1a) to C++ (Box2D 2.1.2, namespace b21). Names
// follow the original so the two can be read side by side.
#pragma once
#include "../engine/display.h"
#include "../rb2/fx.h"
#include <Box2D/Box2D.h>
#include <set>
#include <string>
#include <vector>

namespace rb3 {
using namespace b21;

const float PHYS_GRAVITY = 13.5f, PHYS_TIMESTEP = 1.0f / 30, PHYS_SCALE = 30;
const int PHYS_ITERATIONS = 10;
const int WIDTH = 630, HEIGHT = 420, TOTAL_LEVELS = 20; // Program

// ---- Types/*
namespace Materials { enum { NONE, SENSOR, PLAYER, GROUND, STEEL, WOOD, STONE }; }
namespace GeomType { enum { POLYGON, CIRCLE }; }
namespace Direction { enum { HORISONTAL, VERTICAL, ANGULAR }; }
namespace MoveType { enum { ENGINE, STATE }; }
namespace PlayerCondition { enum { AIR, LAND, WATER }; }
namespace LevelStatus { enum { PLAY, WIN, LOSE }; }

// a material: Materials.params[m] or a literal [density, friction, restitution]
struct Mat {
	float density, friction, restitution;
	Mat(int m);
	Mat(float d, float f, float r) : density(d), friction(f), restitution(r) {}
};

// a shape literal of the level code: from src/rb3/level_geometry.inc (polygons {parts, n, x, y...} or a circle
// {-1, diameter, x, y}), or written here (the game objects' own shapes)
struct Geom {
	const float *data = nullptr;
	std::vector<float> own;
	Geom(const float *d) : data(d) {}
	Geom(std::vector<float> v) : own(std::move(v)) { data = own.data(); }
	static Geom Circle(float diameter, float x = 0, float y = 0) { return Geom(std::vector<float>{-1, diameter, x, y}); }
	// one polygon {x, y, x, y...} or several
	static Geom Poly(std::initializer_list<std::initializer_list<float>> parts);
};

// ---- SoundManager: effects by their class name; the loops streamed
class SoundManager {
public:
	int Play(const std::string &id); // a channel, 0 if none
	int Load(const std::string &id); // an effect's sound id (audio::load), 0 if none
	void StopLoop();
	void StopLongFx();
	void StopAll();
	void Unload();
	bool playing(int channel) const;
	void Update(); // once a tick
	bool ON = true;
private:
	std::vector<std::pair<std::string, int>> sounds_;
	std::vector<int> longFx_;
	std::string loop_;
};
extern SoundManager SOUND;

// the controller as the original's keys (Input.isKeyPressed): set by the game before each frame
struct Keys {
	bool left = false, right = false, up = false, down = false;
};
extern Keys KEYS;

// ---- Box2DFlash's b2BuoyancyController (not in Box2D 2.1.2)
struct BuoyancyController {
	b2Vec2 normal{0, -1};
	float offset = 0, density = 0, linearDrag = 2, angularDrag = 1;
	b2Vec2 velocity{0, 0};
	std::vector<b2Body *> bodies;
	bool Has(b2Body *b) const;
	void AddBody(b2Body *b);
	void RemoveBody(b2Body *b);
	void Step(b2World *world);
};

class GamePhysicsObject;
struct BodyData {
	DisplayObject *clip = nullptr;
	bool destroy = false, oneSide = false;
	GamePhysicsObject *object = nullptr;
};
inline BodyData *UD(b2Body *b) { return (BodyData *)b->GetUserData(); }

class ContactListener : public b2ContactListener {
public:
	std::vector<b2Contact *> contacts;
	void BeginContact(b2Contact *c) override { contacts.push_back(c); }
	void EndContact(b2Contact *c) override;
	void PreSolve(b2Contact *c, const b2Manifold *old) override;
	bool IsTouching(b2Body *b) const;
	bool IsTouching(b2Fixture *f) const;
	bool Touch(b2Body *a, b2Body *b) const;
	bool Touch(b2Fixture *a, b2Fixture *b) const;
	bool Touch(b2Body *a, b2Fixture *b) const;
};
bool IsSensor(b2Contact *c); // Box2DFlash's b2Contact.IsSensor

class Level;

class GameObject {
public:
	GameObject(Level *level, DisplayObject *clip);
	virtual ~GameObject() {}
	virtual void Update() {}
	DisplayObject *clip;
	Level *levelIn;
};

class GamePhysicsObject : public GameObject {
public:
	GamePhysicsObject(Level *level, DisplayObject *clip, b2Body *body);
	void Update() override;
	b2Body *body;
};

class Water;

class Player : public GamePhysicsObject {
public:
	static constexpr float LAND_MAX_VY = 10.5f, LAND_MAX_VX = 6.5f, LAND_AX = 0.8f, LAND_AY = 7.75f, LAND_SLOW_K = 0.925f,
		LAND_STOP_K = 0.8f, AIR_MAX_VX = 5, AIR_AX = 0.4f, AIR_AY = 0.15f, WATER_MAX_VX = 4, WATER_AX = 0.8f, WATER_FY = 23;
	static const int HIT_NUMBER = 16;
	static constexpr float RADIUS = 13.65f;
	Player(Level *level, DisplayObject *clip);
	void Control();
	void Condition();
	void Update() override;
	void IncrementTimers();
	bool HitTest(GameObject *o, bool shape = true) const;
	void Kill();
	bool Left = false, Right = false, Up = false, Down = false;
	bool fall = false, land = false, live = true, control = false;
	Water *water = nullptr;
	int condition = PlayerCondition::AIR;
	float health = 100;
	int jumpTimerFrames = 0;
	b2Vec2 normal{0, 0};
	bool hasNormal = false;
private:
	float hitPoints[HIT_NUMBER][2];
};

class Exit : public GameObject {
public:
	Exit(Level *level, DisplayObject *clip);
	void Update() override;
	bool work = true;
};

class CheckPoint : public GameObject {
public:
	CheckPoint(Level *level, DisplayObject *clip, int number);
	void Update() override;
	int number;
};

class Star : public GameObject {
public:
	Star(Level *level, DisplayObject *clip, int value, const char *sound);
	void Update() override;
	bool takenNow = false;
private:
	int value_;
	const char *sound_;
};

class Water : public GameObject {
public:
	Water(Level *level, DisplayObject *clip);
	void Update() override;
	BuoyancyController *bc;
};

class Button : public GamePhysicsObject {
public:
	Button(Level *level, DisplayObject *clip, b2Body *body, bool state)
		: GamePhysicsObject(level, clip, body), state(state) {}
	bool state;
};

class Lever : public Button {
public:
	Lever(Level *level, DisplayObject *clip, bool state);
	void Update() override;
	b2RevoluteJoint *joint;
private:
	static b2Body *MakeBody(Level *level, DisplayObject *clip);
};

class Presser : public Button {
public:
	Presser(Level *level, DisplayObject *clip, bool state);
	void Update() override;
	b2PrismaticJoint *joint;
private:
	static b2Body *MakeBody(Level *level, DisplayObject *clip);
};

class Platform : public GamePhysicsObject {
public:
	Platform(Level *level, DisplayObject *clip, b2Body *body, int movetype, int direction, float lim0, float lim1, float speed,
		float way = 1, Button *button = nullptr);
	float speed() const { return speed_; }
	void set_speed(float v);
	float CalcSpeed(float p);
	void RotateWheels(bool on);
	void Update() override;
	int movetype, direction;
	bool state = true;
	float limits[2];
	float minSpeed = 0, dDown = 0, k = 0, way;
	Button *button;
	std::vector<DisplayObject *> wheels;
	bool hasWheels = false;
private:
	float speed_ = 0;
};

class Killer : public GameObject {
public:
	Killer(Level *level, DisplayObject *clip) : GameObject(level, clip) {}
	void Update() override;
};

class KillerBody : public GamePhysicsObject {
public:
	KillerBody(Level *level, DisplayObject *clip, b2Body *body) : GamePhysicsObject(level, clip, body) {}
	void Update() override;
};

class HideLand : public GamePhysicsObject {
public:
	HideLand(Level *level, DisplayObject *clip, b2Body *body = nullptr);
	void Update() override;
	bool visible = true;
};

class LinearSpring : public GamePhysicsObject {
public:
	LinearSpring(Level *level, DisplayObject *clip);
	void Update() override;
	b2Body *bodyB;
	b2PrismaticJoint *joint;
	DisplayObject *spring;
	int soundChannel = 0;
};

class AngularSpring : public GamePhysicsObject {
public:
	AngularSpring(Level *level, DisplayObject *clip, int invert = 1);
	void Update() override;
	int invert;
	b2RevoluteJoint *joint;
	int soundChannel = 0;
};

class Helicopter : public GamePhysicsObject {
public:
	static constexpr float AX = 0.45f, AY = 0.7f, AA = 0.05f, MAX_VX = 4.5f, MAX_VY = 5, MAX_VA = 0.2f, SLOW_K = 0.925f,
		STOP_K = 0.8f;
	Helicopter(Level *level, DisplayObject *clip);
	void IncrementTimers();
	void Kill();
	void Turn(bool on, bool sound = true);
	void Update() override;
	bool HitTest(GameObject *o, bool shape = true) const;
	b2Fixture *sensor = nullptr, *foot = nullptr;
	b2Body *door = nullptr;
	std::vector<b2Fixture *> airStops;
	bool control = false, live = true, hos = false, pih = false;
	bool Left = false, Right = false, Up = false;
	float health = 100;
	int loseTimerFrames = 0;
	int channel = 0;
private:
	bool LeftPress = false, RightPress = false, UpPress = false, LeftRelease = false, RightRelease = false, UpRelease = false;
	std::vector<float> hitPoints;
	DisplayObject *part(const char *name) const;
};

// a joint's arguments in the level code's array: points, numbers, joints
struct JA {
	b2Vec2 v{0, 0};
	float n = 0;
	b2Joint *j = nullptr;
	JA(b2Vec2 p) : v(p) {}
	JA(float x) : n(x) {}
	JA(double x) : n((float)x) {}
	JA(int x) : n((float)x) {}
	JA(b2Joint *x) : j(x) {}
};

class Level {
public:
	static int checkPoint, score;
	static std::vector<std::string> takenStars;

	Level(Library *lib, int number);
	virtual ~Level();
	void Init(); // the constructor's work before the level's own (Level())
	virtual void Update();
	virtual void IncrementTimers();
	void MoveCamera(bool tween);
	void TweenCamera(); // caurina's Tweener on the level, once a frame
	void Lose();
	void Win();
	b2Body *CreateBody(DisplayObject *clip, b2BodyType type, bool object, Mat m, int geomType, const Geom &g);
	b2Body *CreateBody2(float x, float y, float angle, b2BodyType type, Mat m, int geomType, const Geom &g);
	b2Fixture *CreateFixture(b2Body *b, Mat m, int geomType, const Geom &g);
	b2Joint *CreateJoint(b2JointType type, b2Body *a, b2Body *b, bool collide, std::initializer_list<JA> args);
	void SetCollide(std::initializer_list<b2Body *> bodies, int group, unsigned category = 1, unsigned mask = 65535);
	void SetSensor(b2Body *b, bool on);
	b2Body *GetBodyAtPoint(b2Vec2 p, bool includeStatic = true);
	template <class T> T *CreateObject(T *o) {
		gameObjects.push_back(o);
		return o;
	}
	void DestroyObject(GameObject *o);
	void DestroyBody(b2Body *b); // world.DestroyBody, and the body's pointer kept as dead
	void DestroyJoint(b2Joint *&j);
	bool Dead(b2Body *b) const { return dead_.count(b) != 0; }
	BuoyancyController *AddController();
	DisplayObject *C(const std::string &name); // the level's clip by instance name (also off the stage)
	void Remove(DisplayObject *o);              // removeChild: kept for the code's pointers
	Rect BoundsInLevel(DisplayObject *o) const; // getBounds(this)

	Library *lib;
	int number;
	DisplayObject *m_sprite = nullptr; // the level's clip
	rb2::Graphics *graphics = nullptr;
	b2World *world = nullptr;
	b2Body *ground = nullptr, *rightFrameBody = nullptr;
	Player *player = nullptr;
	Exit *exitObject = nullptr;
	ContactListener contactListener;
	std::vector<GameObject *> gameObjects;
	Rect frame;
	bool firstUpdate = true, isEnd = false, screenTween = false;
	int status = LevelStatus::PLAY;
	int winTimerFrames = 0, loseTimerFrames = 0;
	float pulleySpeed = 0, cameraSpeed = 200;
	int screenIn = -1;
	std::vector<std::pair<Rect, Rect>> screens;
	void (*onWin)(int number) = nullptr; // ClockDisp's freeze, in the game

private:
	void CreateFrame();
	void DrawJoint(b2Joint *j);
	void DashedLine(float x0, float y0, float x1, float y1, float offset = 0);
	std::vector<BodyData *> datas_;
	std::vector<BuoyancyController *> controllers_;
	std::vector<DisplayObject *> removed_;
	std::vector<GameObject *> destroyed_;
	std::set<b2Body *> dead_;
	struct Cam {
		bool on = false;
		float x0, y0, x1, y1;
		int frames = 0, t = 0;
	} cam_;
	friend class Water;
};

Level *CreateLevel(Library *lib, int number);
void ResetLevelStatics(bool newLevel); // Game.ResetLevelInfo's (Level_19.launched, Level_20.killBlack)
void SetupFrameScripts(Library *lib); // the SWF's addFrameScript calls (redball3_fla.*)

} // namespace rb3
