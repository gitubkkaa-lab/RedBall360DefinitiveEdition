// Red Ball 2 (Tournament Edition): Level, Player, GameObject, the contact listener and filter and the buoyancy
// controller, ported from the game's ActionScript 3 to C++. Names follow the original so the two can be read side
// by side.
#pragma once
#include "../engine/display.h"
#include "Box2D.h"
#include "fx.h"
#include "value.h"
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace rb2 {

// ---- Types/*
namespace BodyType { enum { PLAYER, STATIC, STANDART, DROP, UP_AND_DROP, MOVE_X, MOVE_Y, MOVE_XY, JUMP, LOST, DISAP }; }
namespace GeomType { enum { POLYGON, CIRCLE }; }
namespace JointType { enum { DISTANCE, REVOLUTE, PRISMATIC, PULLEY, GEAR, REVOLUTE_ANGLE_TARGET }; }
namespace ControllerType { enum { BUOYANCY, SPRING, GRAVITY }; }
namespace Damage { enum { NO, KILL, INJURE }; }
namespace LevelStatus { enum { PLAY, WIN, LOSE }; }
namespace ObjectType { enum { PIN = 1001, BUTTON, FLAG, CHECKPOINT, STAR }; }
namespace Materials {
enum { PLAYER, GROUND, STONE, WOOD, STEEL, GLASS, SNOW, ICE, WATER, STAR, TOXIC };
}
extern const double materialParams[11][3]; // density, friction, restitution

// ---- sounds (Types/SoundID and SoundManager)
enum SoundID {
	SND_TURN_PAGE, SND_MENU_MOVE, SND_MENU_SELECT, SND_NOT_AVAILABLE, SND_PAUSE, SND_JUMP, SND_STAR_COLLECT, SND_CHECKPOINT,
	SND_FLAG, SND_WATER_IN, SND_CREEK, SND_DIE, SND_WATER_STREAM, SND_PULLEY, SND_CANNON, SND_FIRE, SND_BUTTON, SND_REMOVE,
	SND_CROWN, SND_CHANGE, SND_APPEAR, SND_COUNT
};
class SoundManager {
public:
	void load();
	void unload();
	int sound_id(int id) const { return id >= 0 && id < SND_COUNT ? ids_[id] : 0; }
	void Play(int id);
	void Stop(int id);
	void StopFX();   // the looping effects (creek, water stream, pulley, fire)
	void StopAll();
	// music: a random one of the four loops, one after another
	void PlayRandomLoop();
	void PlayLoop(int n); // 1..4
	void StopLoop();
	void Update(); // once a frame: the next loop when one ends
	bool isSoundFX = true, isMusic = true;

private:
	int ids_[SND_COUNT] = {};
	int channels_[SND_COUNT] = {}; // the effects that play once at a time
	bool loop_on_ = false;
};
extern SoundManager sound;

// ---- Info/*
struct BodyInfo {
	DisplayObject *clip = nullptr;
	int bodyType = 0, geomType = 0;
	V bodyParams, geomParams;
	bool outBoundary = false;
};
struct JointInfo {
	std::vector<DisplayObject *> clip;
	int jointType = 0;
	V jointParams;
};

// com.boristhebrave's b2BuoyancyController (the only controller the levels use)
struct Controller {
	int controllerType = ControllerType::BUOYANCY;
	std::vector<DisplayObject *> clip;
	V controllerParams;
	std::vector<b2Body *> bodies, centerInBodies;
	b2Vec2 normal{0, -1};
	float offset = 0, density = 0, linearDrag = 2, angularDrag = 1;
	b2Vec2 velocity{0, 0};
	bool has(b2Body *b) const;
	void AddBody(b2Body *b) { if (!has(b)) bodies.push_back(b); }
	void RemoveBody(b2Body *b);
	void Step(b2World *world);
};

struct CustomContactPoint {
	uint32 key = 0;
	b2Shape *shape1 = nullptr, *shape2 = nullptr;
	b2Vec2 position, normal;
	float normalImpulse = 0;
	bool Equal(uint32 k, const b2Shape *s1, const b2Shape *s2) const { return key == k && shape1 == s1 && shape2 == s2; }
};

class BodyContactListener : public b2ContactListener {
public:
	std::vector<CustomContactPoint> contactPoints;
	void Add(const b2ContactPoint *p) override;
	void Persist(const b2ContactPoint *p) override;
	void Remove(const b2ContactPoint *p) override;
	void Result(const b2ContactResult *p) override;
	void RemoveBodiesCommonPoints(b2Body *a, b2Body *b);
	void RemoveBodyPoints(b2Body *b);
	std::vector<CustomContactPoint> IsTouching(b2Body *b) const;
	bool Touch(b2Body *a, b2Body *b) const;
};

class BodyContactFilter : public b2ContactFilter {
public:
	bool ShouldCollide(b2Shape *a, b2Shape *b) override;
};

class Level;

class Player {
public:
	Player(float x, float y, Level *level);
	static constexpr float JUMP_FORCE = 120, JUMP_FRAME = 2, MAX_VX = 6, MAX_VY = 10, DV_FRAME = 0.55f, FLY_VK = 0.5f;
	DisplayObject *clip = nullptr;  // the Player MovieClip
	DisplayObject *smile = nullptr;
	DisplayObject *light = nullptr, *crown = nullptr;
	b2Body *body = nullptr;
	float health = 100;
	float x() const { return clip->x(); }
	float y() const { return clip->y(); }
	float rotation() const { return clip->rotation(); }
	bool Live() const { return live; }
	bool Tell(const std::string &text);
	bool HitTestObjectControlPoints(DisplayObject *o, bool shape = false) const;
	bool hitTestObject(DisplayObject *o) const { return o && clip->hit_test_object(o); }
	void Destroy();
	void Injure(float v) { health -= v; }
	void Update();
	void Kill();
	// the help text over the ball ("You need to collect 3 more stars.")
	std::string helpText;
	float helpAlpha = 0;
	int helpTextFramesExist = 0;
	bool hasHelp = false;

private:
	Level *levelIn;
	bool live = true;
	float testPoints[16][2];
};

class GameObject {
public:
	GameObject(Level *level, DisplayObject *clip, int type, V params);
	void Update();
	DisplayObject *clip;
	int type;

private:
	Level *levelIn;
	V objParams;
	bool shipFlag = false, reached = false; // the boats' flag (levels 10, 20): kept with its cloth up
};

class Level {
public:
	static constexpr float m_physScale = 30;
	static constexpr float m_timeStep = 1.0f / 30;
	static constexpr int m_iterations = 10;
	static std::vector<int> starsCollectedNumbers;
	static bool instructions[5];
	static int starsCollected, lastCheckNum, diesOnThisLevel;
	static bool beginFlag, fullRunFlag;
	static bool bonusPlaying; // Preloader.bonusPlaying: the crown

	Level(Library *lib, int id);
	virtual ~Level();
	// Level.Update; false where the original stopped with an error that frame (see the jump in level.cpp)
	virtual bool Update();
	void incrementTimers();
	void WaterWaves(); // the water clips' WaterGlare, once a frame
	int GetStatus() const { return status; }
	void SetStatus(int s);
	void OutControl();
	void SetControl();
	void KeyDown(int key);
	void KeyUp(int key);
	enum { KEY_LEFT = 1, KEY_RIGHT, KEY_UP, KEY_DOWN };

	b2Body *CreateBody(DisplayObject *clip, int bodyType, int geomType, V bodyParams, V geomParams);
	b2Body *CreateBody(const std::string &name, int bodyType, int geomType, V bodyParams, V geomParams) {
		return CreateBody(C(name), bodyType, geomType, bodyParams, geomParams);
	}
	b2Joint *CreateJoint(V clips, int jointType, V params);
	Controller *CreateController(V clips, int controllerType, V params);
	b2Joint *CreateSimpleJoint(b2Body *body, b2Vec2 axis, V params); // PRISMATIC "ByAxis", the only kind used
	void SetBodiesFilter(V list, int group);
	void DestroyBody(b2Body *b, bool animate = false);
	void DestroyJoint(b2Joint *j);
	b2Body *GetBodyByClip(DisplayObject *clip);
	b2Body *GetBodyByClip(const std::string &name) { return GetBodyByClip(C(name)); }
	b2Joint *GetJointByClip(DisplayObject *clip);
	Controller *GetControllerByClip(DisplayObject *clip);
	std::vector<b2Body *> GetBodyAtPoint(float x, float y, bool includeStatic = true);
	bool BodyInBuoyancy(b2Body *b, int material = -1, const Controller *except = nullptr) const;
	void DrawRope(float x0, float y0, float x1, float y1, float offset = 1);
	void DrawNail(float x, float y, float r = 2);
	void DestroyObject(GameObject *o);

	// The level's clip by instance name, as the AS3 class's members saw it (also once removed from the stage);
	// a clip added at run time by its name.
	DisplayObject *C(const std::string &name);
	// getBounds(this): a clip's bounds in the level's space
	Rect BoundsInLevel(DisplayObject *o) const;
	// removeChild: the clip leaves the stage but lives on with the level (code keeps pointers to it)
	void Remove(DisplayObject *o);

	Library *lib;
	int id = 0;
	int starsNeed = 0;
	float killHeight = 5000;
	bool levelWinTerm = true;
	int status = LevelStatus::PLAY;
	int checkPointsNum = 0;
	std::vector<int> starCheckPoint;
	DisplayObject *m_sprite = nullptr; // the level's clip; the game owns it
	Graphics *m_joint = nullptr;
	DisplayObject *background = nullptr;
	b2World *m_world = nullptr;
	b2Body *m_ground = nullptr;
	Player *player = nullptr;
	BodyContactListener contactListener;
	BodyContactFilter filterListener;
	std::vector<std::unique_ptr<Controller>> m_controllers;
	std::vector<GameObject *> m_objects;
	bool dialogues[1] = {false};
	bool isEnd = false;

protected:
	void CreateFinishedObjects();
	b2Vec2 playerStartPosition;

private:
	friend class Player;
	friend class GameObject;
	class BoundaryListener : public b2BoundaryListener {
	public:
		void Violation(b2Body *b) override;
	} m_boundaryListener;
	void DrawJoint(b2Joint *j);
	BodyInfo *info(b2Body *b) const { return (BodyInfo *)b->GetUserData(); }
	std::vector<std::unique_ptr<BodyInfo>> infos_;
	std::vector<std::unique_ptr<JointInfo>> jointInfos_;
	std::vector<DisplayObject *> removed_; // off the stage, kept for the code's pointers
	std::map<std::string, DisplayObject *> names_;
	std::vector<b2Body *> m_bodies;
	int jumpTimerFrames = 0, winTimerFrames = 0, loseTimerFrames = 0;
	bool Left = false, Right = false, Up = false, Down = false;
	bool LeftCheck = false, RightCheck = false, UpCheck = false, DownCheck = false;
	bool aVariable = false, dVariable = false, wVariable = false, sVariable = false;
	bool controlled_ = false;
	DisplayObject dummy_;
};

// ClockDisp: the speedrun clock (30 fps), and the frame timers of the win and loss delays
struct ClockDisp {
	int frames = 0, m_freeze = 0;
	bool m_pause = true;
	int lastLevelCompleted = 0;
	std::string text = "Time: 00:00.000";
	void Update();
	void reset();
	void Pause() { m_pause = true; }
	void unpause() { m_pause = false; }
	void Freeze(int f = -1) { m_freeze = f; }
	static std::string cvt(int f);
};
extern ClockDisp clockDisp;
extern int score; // Preloader.score

Level *CreateLevel(Library *lib, int id);
void SetupFrameScripts(Library *lib); // the SWF's addFrameScript calls
std::string tr(const std::string &english); // the game's English texts in the language chosen

} // namespace rb2
