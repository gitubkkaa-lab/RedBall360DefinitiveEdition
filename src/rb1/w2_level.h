// Red Ball 1's World 2: the 16 levels of the Unity edition's second world (LevelNWorld2), read from data/rb1w2
// (tools/rb1w2/convert.py) and played with World 1's ball and physics: Box2D 2.0 at 30 px a metre, gravity 10,
// one 1/30 s step a frame, and Level.as's ball (its size, its pushes and its jump).
// The Unity scripts (LevelController, RedBallController's deaths, CheckPoint, FlagWorld2, MovePlat*, Sawblade, ...)
// are ported here; names follow them. Positions the scripts read are in Unity units (y up), as theirs.
#pragma once
#include "../engine/display.h"
#include "Box2D.h"
#include "level.h"
#include "mobile_ball.h"
#include <map>
#include <set>
#include <string>
#include <vector>

namespace rb1 {

class W2Level;

// a shape as the level file gives it, created when its object is active
struct W2ShapeDef {
	int owner = -1; // the object whose body it is on (-1: the ground)
	bool sensor = false, enabled = true, circle = false;
	float friction = 0.4f, restitution = 0, density = 1;
	float cx = 0, cy = 0, r = 0;            // circle (stage px, in its body's space)
	std::vector<float> pts;                 // polygon
};

struct W2Script {
	std::string type;
	std::map<std::string, std::string> args;
	float f(const char *k, float d = 0) const;
	float vx(const char *k) const; // "x,y" fields
	float vy(const char *k) const;
	int ref(const char *k) const;  // "@n": an object of the level
	// state
	float timer = 0, speed = 0;
	int count = 0;
	bool started = false;
};

struct W2Object {
	int idx = 0, parent = -1;
	bool activeSelf = true, destroyed = false, triggerOff = false;
	std::string tag, name;
	float parentX = 0, parentY = 0; // its parent's world position (Unity units)
	float worldX = 0, worldY = 0;   // its own, as the level starts
	std::vector<int> children;
	// body (its own, if it has a rigidbody or a script moves it)
	bool hasBody = false, kinematic = false, created = false;
	b2Body *body = nullptr;
	b2Body *staticBody = nullptr;   // its static colliders (no rigidbody)
	float bx = 0, by = 0, bangle = 0, mass = 1, gravityScale = 1, linDrag = 0, angDrag = 0;
	int constraints = 0;
	float kvx = 0, kvy = 0, kw = 0;  // a kinematic body's velocity (m/s, rad/s)
	int follow = -2;                 // a kinematic child's moving parent (-1: none; -2: not looked for yet)
	b2Vec2 followP;                  // its place in that parent's frame (m), and its angle there
	float followA = 0;
	int owner = -1;                  // the object whose body carries it (-1: the ground)
	std::vector<W2ShapeDef> shapeDefs;
	std::vector<b2Shape *> shapes;
	// sprite
	DisplayObject *clip = nullptr;
	int sym = 0, altSym = 0;
	Matrix rel;                      // in its body's space
	float z = 0, order = 0;
	bool autoPlay = false, rendererOn = true;
	uint32_t rgba = 0xffffffff;
	// text
	bool hasText = false;
	std::string text;
	float textX = 0, textY = 0, textSize = 0;
	uint32_t textRgba = 0;
	// a line to a point (LineRenderer, Star)
	float lineWidth = 0;
	uint32_t lineRgb = 0x202020;
	int lineOwner = -1;              // the body its points are in (its own frame's): -1, a Star's, in the world
	std::vector<float> linePts;      // x, y pairs (stage px)
	std::vector<W2Script> scripts;
	bool inHierarchy(const W2Level *l) const;
};

struct W2Joint {
	std::string type;
	int a = -1, b = -1;
	float ax = 0, ay = 0, cx = 0, cy = 0;
	bool collide = false;
	std::vector<float> extra;
	b2Joint *joint = nullptr;
};

class W2Level : public b2ContactListener {
public:
	// stage px per Unity unit: the ball's 10.5 px its 0.208, as World 1's levels (tools/rb1w2/convert.py: the same);
	// kWorld scales the levels from that, 1: the mobile ball (mobile_ball.h) plays them at their own size
	static constexpr float kWorld = 1;
	static constexpr float S = 10.5f / 0.208f * kWorld;
	static constexpr float kPhys = 30;           // Level.m_physScale
	static constexpr float K = S / kPhys;        // metres per Unity unit
	static constexpr float kStep = 1.0f / 30;
	static constexpr int kIterations = 10;
	static float kMass;                          // the port's ball's mass for the Unity ball's 1 kg
	static int highestCheckpointReached;         // LevelController.highestCheckpointReached

	W2Level(Library *lib, int id);
	~W2Level() override;
	bool ok() const { return ok_; }
	void Update();      // one frame (31 a second, as World 1)
	void KeyDown(int key);
	void KeyUp(int key);
	enum { KEY_LEFT = 1, KEY_RIGHT, KEY_UP };
	bool Win() const { return winDone_; }
	bool Lose() const { return loseDone_; }
	bool completed() const { return levelCompleted; }
	void OutControl();
	void SetControl();
	void render(const Matrix &view) const;  // the level, the camera on the ball
	void render_background() const;
	int id() const { return id_; }
	static std::string title(int id);
	float camX = 0, camY = 0;               // stage px

	std::vector<W2Object> objs;
	W2Object &O(int i) { return objs[i]; }

private:
	friend struct W2Object;
	bool load(const std::string &file, bool prefab, std::vector<W2Object> &into, std::vector<W2Joint> &joints, int base);
	void create(W2Object &o);
	void createShapes(W2Object &o);
	void destroyShapes(W2Object &o);
	void setActive(int i, bool on);
	void refresh(int i);                    // creates or removes what activation changed, down its children
	void destroy(int i);
	void makeJoint(W2Joint &j);
	int instantiate(const std::string &prefab, float ux, float uy, float scale);
	void killBall();
	void onTriggerEnter(int self, int other);
	void onCollisionEnter(int self, int other);
	void startScripts(int i);
	void runScripts(float dt);
	void syncClip(W2Object &o);
	// Unity-side helpers: positions in Unity units, y up
	float ux(const W2Object &o) const;
	float uy(const W2Object &o) const;
	void setKinVel(W2Object &o, float vx, float vy);   // Unity units/s
	void addImpulse(W2Object &o, float ix, float iy);  // Unity N.s
	void addForce(W2Object &o, float fx, float fy);    // Unity N, for a step
	b2Body *GetBodyAtPoint(float px, float py);

	// b2ContactListener
	void Add(const b2ContactPoint *p) override;
	void Remove(const b2ContactPoint *p) override;
	void Result(const b2ContactResult *p) override;

	int id_;
	bool ok_ = false;
	Library *lib_;
	b2World *world_ = nullptr;
	b2Body *ground_ = nullptr, *triggers_ = nullptr;
	std::vector<W2Joint> joints_;
	std::map<std::string, std::vector<std::string>> prefabFiles_;
	std::vector<int> drawOrder_;
	bool orderDirty_ = true;
	int background_ = 0;
	DisplayObject *bg_ = nullptr;
	// the ball: Level.as's PlayerBox
	b2Body *ball_ = nullptr;
	DisplayObject *ballClip_ = nullptr;
	int ballObj_ = -1;
	std::vector<b2Body *> playerContactBodies;
	bool Left = false, Right = false, Up = false, aVariable = false, dVariable = false, wVariable = false;
	MobileBall mobileBall_;           // the mobile Red Ball's controller (mobile_ball.h)
	bool controlled = true;
	// contacts this frame: (shape owner object, shape owner object, sensor)
	struct Hit { int a, b; bool sensor; };
	std::vector<Hit> hits_;
	std::map<std::pair<int, int>, int> touching_;
	// LevelController
	bool redBallDie = false, redBallDied = false, levelCompleted = false;
	int restartFrames_ = -1, winFrames_ = -1;
	bool winDone_ = false, loseDone_ = false;
	int rng_ = 12345;
	float frand(float a, float b);
	int checkpointSounds_ = 0;
	Channel ballDownChannel_, jumpChannel_;
	std::vector<std::pair<int, int>> jumpForces_; // (object, steps left) JumpPlatform.applyForceCount
};

} // namespace rb1
