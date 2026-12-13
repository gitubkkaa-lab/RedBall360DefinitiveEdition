// Red Ball 4 Volume 1 (Flash, Tournament Edition): Level, the characters (the player, the boxes, the boss), the
// water, the stars and the pits, ported from the game's ActionScript 3 (Box2DFlash 2.1a) to C++ (Box2D 2.1.2,
// namespace b21). The SWF's names are obfuscated: the classes are named here by what they do, with the
// original's name beside them (e.g. Character, §_-Cz§).
#pragma once
#include "../engine/display.h"
#include "../rb2/fx.h"
#include <Box2D/Box2D.h>
#include <set>
#include <string>
#include <vector>

namespace rb4f {
using namespace b21;

const int WIDTH = 640, HEIGHT = 480, FPS = 30, TOTAL_LEVELS = 15;
const float GRAVITY = 15, DT = 1.0f / 30, SCALE = 30;

namespace Shape { enum { POLYGON, CIRCLE, EDGES }; } // Level.POLYGON, §_-8G§, §_-Nw§
namespace Status { enum { PLAY, WIN, LOSE }; }       // §_-2r§, §_-Hj§, §_-45§

// SoundManager (§_-48§): effects by their class name; one music streamed
class Sounds {
public:
	void Play(const std::string &id); // §_-JK§
	void Jump();                      // §_-L3§: PlayerJump1..3
	void Music(const std::string &id, bool loop);
	void StopMusic();
	void Fade(float seconds); // §_-Kq§: the music down to nothing, then stopped
	void Unload();
	void Update();
	int Load(const std::string &id);
	bool ON = true;

private:
	std::vector<std::pair<std::string, int>> sounds_;
	std::string music_;
	bool loop_ = false;
	float volume_ = 0.8f, fade_ = 0;
};
extern Sounds SOUND;

// the controller as the original's keys (arrows/WASD, space): set by the game before each frame
struct Keys {
	bool left = false, right = false, up = false;
};
extern Keys KEYS;

// Box2DFlash's b2BuoyancyController (not in Box2D 2.1.2)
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

class Level;
class Object;

// a body's user data: its clip (a Sprite) or its object (§_-Ip§)
struct BodyData {
	DisplayObject *clip = nullptr;
	Object *object = nullptr;
};
inline BodyData *UD(b2Body *b) { return (BodyData *)b->GetUserData(); }

// §_-Ip§: a clip and its body
class Object {
public:
	Object(Level *level, DisplayObject *sprite);
	virtual ~Object() {}
	void SetBody(b2Body *b);
	virtual void Update();
	DisplayObject *sprite;
	Level *level;
	b2Body *body = nullptr;
};

// §_-Cz§: what rolls and jumps by forces, the player and the boxes
class Character : public Object {
public:
	static constexpr float SLOPE = 45, MAX_GROUND = 75; // §_-2u§, §_-Eh§
	static constexpr float KICK_TIME = 0.5f;          // §_-0u§
	enum { AIR, LAND };
	Character(Level *level, DisplayObject *sprite);
	void Update() override;
	virtual void Jump();
	void ApplyImpulse(b2Vec2 v);
	void ApplyForce(b2Vec2 v);
	void ApplyTorque(float t);
	virtual void Die();
	virtual void Kill();
	virtual void Crush();
	virtual void Drawn();
	virtual void Fall();
	virtual void Kick();
	virtual void WasKicked();

	float density = 1, friction = 0.15f, restitution = 0;
	float jumpVy0 = -2, jumpVy1 = -5;                                  // §_-6a§, §_-NN§
	float maxSpeed = 0, softSpeed = 0, landForce = 0, airMaxVx = 0, airForce = 0, maxSpin = 0, torque = 0, jumpImpulse = 0,
		crushImpulse = 0;                                                // §_-3K§ §_-JI§ §_-Cv§ §_-A8§ §_-4p§ §_-E2§ §_-N3§ §_-EO§ §_-L6§
	bool left = false, right = false, up = false;                      // §_-7m§ §_-Cc§ §_-Kb§
	int condition = AIR;
	bool landedNow = false, jumped = false, control = true;            // §_-4W§ §_-NP§
	float kickTimer = 0, health = 0, jumpTimer = 0;                    // §_-It§ §_-Kg§ §_-0J§
	bool alive = true;
	DisplayObject *bubble = nullptr;                                   // §_-6z§ (§_-FM§)
	bool slopeLeft = false, slopeRight = false;                        // §_-1T§ §_-Dk§
	bool steepLeft = false, steepRight = false;                        // §_-Bw§ §_-0Z§
	bool wallLeft = false, wallRight = false;                          // §_-30§ §_-34§
};

class Boss;

// §_-Mn§
class Player : public Character {
public:
	static constexpr float DIAMETER = 40; // §_-Dl§
	static int drowned, fallen;           // §_-6n§ §_-Me§ (achievements)
	Player(Level *level, DisplayObject *sprite);
	void Update() override;
	void Jump() override;
	void Kick() override;
	void WasKicked() override;
	void Drawn() override;
	void Kill() override;
	void Fall() override;
	int kickDirection = 1;
private:
	float coyote_ = 0, kickCooldown_ = 0; // §_-2R§ §_-Gg§
};

// §_-1E§: what walks between two x
class Enemy : public Character {
public:
	Enemy(Level *level, DisplayObject *sprite, float x1, float x2, int runPhase);
	void Update() override;
	virtual void ChangeDirection();
	void Kick() override;
	float x1, x2;
	int runPhase = 1;
};

// §_-3Y§
class RollBox : public Enemy {
public:
	RollBox(Level *level, DisplayObject *sprite, float x1, float x2, int runPhase);
	void Update() override;
	void Fall() override;
	void Crush() override;
	void Die() override;
	void Drawn() override;
	void Kill() override;
protected:
	float lookTimer_ = 0;
};

// §_-2N§: the box with the helmet, angry (fast) when it sees the player
class TaranBox : public RollBox {
public:
	TaranBox(Level *level, DisplayObject *sprite, float x1, float x2, int runPhase);
	void Update() override;
	void WasKicked() override;
	void Kill() override;
	void Crush() override;
	void Die() override;
	void ChangeDirection() override;
	bool angry() const { return angry_; }
	void set_angry(bool a); // §_-IU§
private:
	bool angry_ = false, sawBefore_ = false;
	float x1Base_, x2Base_;
};

// §_-Nl§: the boss of level 15
class Boss : public Enemy {
public:
	enum { HURT = 1, TIRED = 2, FURIOUS = 3 };          // §_-Ns§, §_-2w§, §_-4z§ (§_-9U§)
	enum { START = 1, RUN = 2, BOXES = 3, JUMPS = 4 };   // §_-Jo§ §_-NS§ §_-DA§ §_-NX§ (§_-Ds§)
	Boss(Level *level, DisplayObject *sprite, float x1, float x2, int runPhase);
	void Update() override;
	void ChangeDirection() override;
	void WasKicked() override;
	void Kick() override;
	void Kill() override;
	void Jump() override;
	void Landed();   // §_-8Q§
	void Furious();  // §_-3§
	void Tired();    // §_-GQ§
	void Run();      // §_-Kw§
	void Boxes();    // §_-A1§
	int mood = HURT, stage = START, step = 0; // §_-9U§ §_-Ds§ §_-IA§
	float wait = 2, jumpTime = 0;             // §_-Ar§ §_-5g§
private:
	DisplayObject *rollBox1_, *rollBox2_, *taranBox1_, *taranBox2_;
	RollBox *roll1_ = nullptr, *roll2_ = nullptr;
	TaranBox *taran1_ = nullptr, *taran2_ = nullptr;
};

// §_-KU§
class Water : public Object {
public:
	Water(Level *level, DisplayObject *sprite);
	void Update() override;
	BuoyancyController *bc;
private:
	bool first_ = true;
};

// §_-38§: a star; taken, it flies to the score
class Star : public Object {
public:
	Star(Level *level, DisplayObject *sprite, int score);
	void Update() override;
	bool taken = false;
	int score;
private:
	float way_ = 0;
};

// §_-C7§: a pit: what touches it falls
class Pit : public Object {
public:
	Pit(Level *level, const std::vector<std::vector<b2Vec2>> &polys);
	void Update() override;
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

struct Point {
	float x = 0, y = 0;
	Point() {}
	Point(float x, float y) : x(x), y(y) {}
};

class Level {
public:
	static int checkpoint; // §_-C-§ (level 15: the boss's stage)
	static int score;      // banked score of the level
	static bool debug;
	static Level *current; // the level being played (Game.§_-Dj§.level)

	Level(Library *lib, int id);
	virtual ~Level();
	void Init(); // Level() (the base constructor) after the library's clip
	virtual void Update();
	// CreateBody: shapes as the level code's array literals (text: "[[x,y],...]")
	b2Body *CreateBody(Point p, float angle, b2BodyType type, const float mat[3], bool sensor, int shape, const char *geom);
	b2Body *CreateSpriteBody(DisplayObject *s, b2BodyType type, std::initializer_list<float> mat, bool sensor, int shape, const char *geom);
	b2Body *Land(DisplayObject *s, const char *geom); // §_-L8§: static, edges, friction 0.4
	b2Fixture *AddShape(b2Body *b, std::initializer_list<float> mat, bool sensor, int shape, const char *geom); // §_-3h§
	b2Fixture *AddShape(b2Body *b, const float mat[3], bool sensor, int shape, const std::vector<std::vector<b2Vec2>> &geom, float circle);
	b2Joint *Joint(b2JointType type, b2Body *a, b2Body *b, bool collide, bool draw, std::initializer_list<JA> args); // §_-1g§
	void Rope(Point a, Point b, b2Body *bodyA, b2Body *bodyB, float parts, float density); // §_-0B§
	void Rope(Point a, Point b, float parts, float density);                             // §_-M4§: ground to ground
	Player *CreatePlayer(DisplayObject *s);
	Water *CreateWater(DisplayObject *s);                                                 // §_-79§
	RollBox *CreateRollBox(DisplayObject *s, float x1, float x2, int runPhase = 1);
	TaranBox *CreateTaranBox(DisplayObject *s, float x1, float x2, int runPhase = 1);
	Boss *CreateBoss(DisplayObject *s, float x1, float x2, int runPhase = 1);            // §_-E-§
	Pit *CreatePit(const char *polys);                                                    // §_-K4§
	bool Active(DisplayObject *s);                                                        // §_-7n§: past the checkpoint
	b2Vec2 V(Point p) const { return b2Vec2(p.x / SCALE, p.y / SCALE); }                  // §_-FO§
	b2Vec2 V(float x, float y) const { return b2Vec2(x / SCALE, y / SCALE); }             // §_-5-§
	void SetCollide(std::initializer_list<b2Body *> bodies, int group, unsigned category = 1, unsigned mask = 65535); // §_-DS§
	void SetDensity(b2Body *b, float d);
	void SetFriction(b2Body *b, float f);
	b2Body *BodyAt(b2Vec2 p, bool includeStatic = true);                                  // §_-Gl§
	void Checkpoint(Point p);                                                             // §_-2a§
	void Win();                                                                           // §_-Ay§
	void Lose();
	void NeedReset();                                                                     // §_-68§
	void EarnScore(int s);
	void PutIntoLevelScore();
	void SetViewPoint(float x, float focusX, float y) { camX_.push_back(x), camFocus_.push_back(focusX), camY_.push_back(y); }
	void Camera(); // §_-O4§.Update
	void DestroyBody(b2Body *b);
	bool Dead(b2Body *b) const { return dead_.count(b) != 0; }
	BuoyancyController *AddController();
	DisplayObject *C(const std::string &name); // the level's clip by instance name (this.name, getChildByName)
	void Remove(DisplayObject *o);              // removeChild: kept for the code's pointers
	Rect Bounds(DisplayObject *o, DisplayObject *space) const; // getBounds
	template <class T> T *Own(T *o) {
		objects_.push_back(o);
		return o;
	}

	Library *lib;
	int id;
	int status = Status::PLAY;
	DisplayObject *sprite = nullptr; // the level's clip
	rb2::Graphics *ropes = nullptr;  // §_-Io§
	b2World *world = nullptr;
	b2Body *ground = nullptr;
	Player *player = nullptr;
	Rect frame;          // §_-LF§
	float leftX, exitX;  // §_-Db§ §_-BB§
	DisplayObject *back1 = nullptr, *back2 = nullptr;
	std::vector<Point> checkpoints; // §_-K7§
	int levelScore = 0;  // §_-86§
	float delay = 0;
	float camera_x = 0, camera_y = 0, focusX = 0.5f; // §_-O4§: x, y, focusX
	std::string pendingSound;
	int achievement = 0; // the last one won (§_-Ml§), for the board

private:
	void FirstPoint(); // §_-0l§
	void Stars();      // §_-Gw§
	void DrawRope(b2Vec2 a, b2Vec2 b);
	std::vector<float> camX_, camFocus_, camY_;
	float camEL_ = 0;
	std::vector<BodyData *> datas_;
	std::vector<BuoyancyController *> controllers_;
	std::vector<DisplayObject *> removed_;
	std::vector<Object *> objects_;
	std::set<b2Body *> dead_;
	std::set<b2Joint *> drawn_;
};

Level *CreateLevel(Library *lib, int id);
void SetupFrameScripts(Library *lib); // the classes' addFrameScript calls
void Achievement(Level *level, int n); // Game.§_-Ml§
Boss *LevelBoss(Level *level);          // Level_15.§_-1h§

} // namespace rb4f
