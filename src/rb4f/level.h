// Red Ball 4 Volumes 1 and 2 (Flash, Tournament Edition): Level, the characters (the player, the boxes, the bosses),
// the water, the stars and the pits, ported from the games' ActionScript 3 (Box2DFlash 2.1a) to C++ (Box2D 2.1.2,
// namespace b21). The SWFs' names are obfuscated: the classes are named here by what they do, with Volume 1's name
// beside them (e.g. Character, §_-Cz§) and Volume 2's (LiveObject) where it has its own. Volume 2 is Volume 1's
// engine grown: buttons, doors, sliding platforms, saws, ledges the ball jumps up through, the ninja box, its boss.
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
// Volume 2's collision categories (Level.§=<§ §%,§ § =§ §94§): the stoppers of the platforms, the woods, the
// buttons, what moves along the woods (platforms, doors)
namespace Cat { enum : unsigned { ALL = 65535, STOPPER = 2, WOOD = 4, BUTTON = 8, MOVING = 22 }; }

extern int VOLUME;     // the volume being played (1 or 2): where the two games differ
const char *LibName(); // its common library: rb4f, rb4f2

// SoundManager (§_-48§): effects by their class name; one music streamed
class Sounds {
public:
	void Play(const std::string &id); // §_-JK§
	void Jump();                      // §_-L3§: PlayerJump1..3
	void Music(const std::string &id, bool loop);
	void StopMusic();
	void Fade(float seconds); // §_-Kq§: the music down to nothing, then stopped
	int PlayAt(const std::string &id, float ms, bool loop = false); // a channel: the sound from a point in it
	void Stop(int &channel);
	void Volume(int channel, float v);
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
	virtual bool Hurt() const { return true; } // WasKicked costs it health (the bosses: only when tired)

	float density = 1, friction = 0.15f, restitution = 0;
	float jumpVy0 = -2, jumpVy1 = -5;                                  // §_-6a§, §_-NN§
	float maxSpeed = 0, softSpeed = 0, landForce = 0, airMaxVx = 0, airForce = 0, maxSpin = 0, torque = 0, jumpImpulse = 0,
		crushImpulse = 0;                                                // §_-3K§ §_-JI§ §_-Cv§ §_-A8§ §_-4p§ §_-E2§ §_-N3§ §_-EO§ §_-L6§
	bool left = false, right = false, up = false;                      // §_-7m§ §_-Cc§ §_-Kb§
	int condition = AIR;
	bool landedNow = false, jumped = false, control = true;            // §_-4W§ §_-NP§
	float kickTimer = 0, health = 0, jumpTimer = 0;                    // §_-It§ §_-Kg§ §_-0J§
	float jumpWait = 0.1f;                                             // (Volume 2: §%7§)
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
	void Sawn(); // Volume 2's §5A§: cut by a saw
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
	int score = 200;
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

// Volume 2's §23§: the ninja box, which jumps all the time and kicks back
class Ninja : public RollBox {
public:
	Ninja(Level *level, DisplayObject *sprite, float x1, float x2, int runPhase);
	void Update() override;
	void WasKicked() override;
private:
	int kicks_ = 0; // §6F§ (in one jump of the player: the achievement)
};

class Saw;

// Volume 2's BossBox: the big box of level 15 (its stages: jumps on the ball, ninja boxes from the sky, saws)
class BossBox : public Enemy {
public:
	enum { TIRED = 2, FURIOUS = 3 };                  // §]@§ §"$§ (§?1§)
	enum { START = 1, JUMPS = 2, NINJAS = 3, SAWS = 4 }; // §40§
	BossBox(Level *level, DisplayObject *sprite, float x1, float x2, int runPhase);
	void Update() override;
	bool Hurt() const override { return mood == TIRED; }
	void Landed();         // §;4§
	void ChangeDirection() override;
	void WasKicked() override;
	void Kill() override;
	void Jump() override;
	void Furious();        // §+>§
	void Tired();          // §8M§
	void Jumps();          // §,&§
	void Ninjas();         // §@H§
	int mood = 1, stage = START;      // §?1§ §40§
	float wait = 0;                   // §-A§
	int step3 = 0, step4 = 0, drops = 0; // §&9§ §5K§ §9E§
private:
	Ninja *ninjas_[3] = {};
	DisplayObject *blade1_, *blade2_;
	Saw *saw1_ = nullptr, *saw2_ = nullptr;
};

// Volume 2's §+%§: a button (pressed while something is on it) or a switch (pressed once, for good)
class Button : public Object {
public:
	enum { PRESS = 1, SWITCH = 2 }; // §1#§ §"K§
	Button(Level *level, DisplayObject *sprite, int type, int dir);
	void Update() override;
	int type, dir;
	bool on = false, changed = false; // §7%§ §8O§
	b2PrismaticJoint *joint;
	DisplayObject *light;             // its lamp (name + "Light"): 1 off, 2 on, 3 blinking
private:
	float low_ = 0.1f, high_;
};

// Volume 2's § M§: a door, up while its button is pressed (and a while after)
class Door : public Object {
public:
	Door(Level *level, DisplayObject *sprite, Button *button, float wait);
	void Update() override;
	b2PrismaticJoint *joint;
	Button *button;
	float wait, delay = 0;
private:
	float blink_ = 0;
	int channel_ = 0;
};

// Volume 2's §21§: a platform sliding to and fro, or out and in by its button
class Slider : public Object {
public:
	Slider(Level *level, DisplayObject *sprite, int dir, int start, Button *button, float wait);
	void Update() override;
	float speed = 1.2f; // §`%§
	bool light = true;  // §&?§: it blinks its button's lamp
	b2PrismaticJoint *joint;
private:
	int dir_, start_;
	Button *button_;
	float wait_, delay_ = 0, left_, right_, blink_ = 0, soundFrom_ = 0, soundTo_ = 2499;
	bool resume_ = false;
	int channel_ = 0;
};

// Volume 2's §4J§: a saw rolling along a rail between x1 and x2 (runPhase 0: still)
class Saw : public Object {
public:
	Saw(Level *level, DisplayObject *sprite, float x1, float x2, int runPhase);
	~Saw() override { StopSound(); }
	void Update() override;
	void StopSound(); // §]'§
	float x1, x2;
	int runPhase;
	b2PrismaticJoint *joint;
	b2Body *baseBody;
private:
	int channel_ = 0;
};

// Volume 2's §&N§: a ledge, an edge the ball goes up through (its body: §>K§)
class Ledge : public Object {
public:
	Ledge(Level *level, DisplayObject *sprite, b2Body *b) : Object(level, sprite) { SetBody(b); }
	void Update() override {}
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
	// Volume 2's
	b2Body *Wood(DisplayObject *s, int shape, const char *geom);                         // §?#§: static, a wood
	Ledge *CreateLedge(DisplayObject *s, const char *geom);                               // §>K§
	b2Body *Stopper(Point p);                                                             // §[D§
	Ninja *CreateNinja(DisplayObject *s, float x1, float x2, int runPhase = 1);         // §01§
	RollBox *CreateStaticBox(DisplayObject *s);                                           // §77§
	BossBox *CreateBossBox(DisplayObject *s, float x1, float x2, int runPhase = 1);     // §+0§
	Button *CreateButton(DisplayObject *s, int dir);                                      // §'C§
	Button *CreateSwitch(DisplayObject *s, int dir);                                      // §7?§
	Slider *CreateSlider(DisplayObject *s, int dir, int start, Button *b = nullptr, float wait = 0); // §,#§
	Door *CreateDoor(DisplayObject *s, Button *b, float wait = 0);                        // §'<§
	Saw *CreateSaw(DisplayObject *s, float x1, float x2, int runPhase = 1);             // §#-§
	void Shake(float dx);                                                                 // Camera.Shake
	void StopSounds();                                                                    // Game.StopBladeSounds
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
	float shake = 0, shakeT = 1;                     // Camera.Shake's tween (Volume 2)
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
	b2ContactListener *listener_ = nullptr;
};

Level *CreateLevel(Library *lib, int id);
void SetupFrameScripts(Library *lib); // the classes' addFrameScript calls
void Achievement(Level *level, int n); // Game.§_-Ml§
Boss *LevelBoss(Level *level);          // Level_15.§_-1h§
BossBox *LevelBossBox(Level *level);    // Volume 2's Level_15.§45§
Level *CreateLevel2(Library *lib, int id);
void SetupFrameScripts2(Library *lib);

} // namespace rb4f
