// Red Ball 1 (Tournament Edition): Levels.Level, PlayerBox and MyContactListener, ported from
// the game's ActionScript 3 to C++. Names follow the original so the two can be read side by side.
#pragma once
#include "../engine/display.h"
#include "Box2D.h"
#include "mobile_ball.h"
#include <string>
#include <vector>

namespace rb1 {

struct Sounds {
	int ballDie = 0, ballJump = 0, ballDown = 0, level = 0, checkBox = 0, jumpPlatform = 0, car = 0, train = 0, bell = 0,
	    click = 0, over = 0, gameLoop = 0;
};
extern Sounds snd;
extern bool soundIs; // Game.soundIs

// A SoundChannel as the game uses it: null once the sound has completed.
struct Channel {
	int id = 0;
	explicit operator bool() const;
	void play(int sound, float volume = 1, int loops = 1);
	void stop();
	void volume(float v);
};

class MyContactListener : public b2ContactListener {
public:
	std::vector<b2Body *> playerContactBodies;
	DisplayObject *player = nullptr;
	Channel ballDownSoundChannel;
	void Add(const b2ContactPoint *p) override;
	void Remove(const b2ContactPoint *p) override;
	void Result(const b2ContactResult *p) override;
	bool has(b2Body *b) const;
};

class Level;

class PlayerBox {
public:
	PlayerBox(Level *level, float x, float y);
	b2Body *body = nullptr;
	DisplayObject *clip = nullptr;
	float x() const { return clip ? clip->x() : last_x; }
	float y() const { return clip ? clip->y() : last_y; }
	bool HitTestObjectControlPoints(DisplayObject *o) const;
	bool hitTestObject(DisplayObject *o) const { return clip && o && clip->hit_test_object(o); }
	bool IsLive() const { return live; }
	void Kill();

private:
	Level *level_;
	bool live = true;
	float last_x = 0, last_y = 0;
	float testPoints[16][2];
};

class Level {
public:
	static constexpr float m_physScale = 30;
	static constexpr float defaultDensity = 1;
	static constexpr int m_iterations = 10;
	// Physics steps per frame. 1 everywhere, as in the original; level 15's shopping cart rides on 3 px wheels
	// over a ramp made of many short segments, and at one 1/30 s step per frame the wheels bounce off each
	// segment and the cart loses about a third of its speed, so it no longer launches off the end of the pit.
	int m_substeps = 1;
	static constexpr float defaultRestitution = 0.2f;
	static constexpr float m_timeStep = 1.0f / 30;
	static constexpr float defaultFriction = 1;
	static constexpr int deathDelayFrames = 39;
	static int lastCheckNum;
	static bool beginFlag;

	Level(Library *lib, const char *cls, int id);
	virtual ~Level();
	virtual void Update();

	bool Win() const { return isWin; }
	bool Lose() const { return isLose; }
	int GetID() const { return id; }
	void OutControl();
	void SetControl();
	void PlayerDie();
	void PlayerWin();
	void DestroyBody(b2Body *b);

	// keys, as KeyboardEvents set them
	void KeyDown(int key);
	void KeyUp(int key);
	enum { KEY_LEFT = 1, KEY_RIGHT, KEY_UP };

	DisplayObject *m_sprite = nullptr; // the level's clip; the game owns it
	b2World *m_world = nullptr;
	// counters ClockDisp delivers, as its "Counter" and "DeathCounter" events
	void OnCounter() { if (winListening) isWin = true; }
	void OnDeathCounter() { if (dieListening) isLose = true; }
	bool controlled = false; // KeyboardEvent listeners attached

protected:
	b2Body *CreateBody(const std::string &name, const char *type, float density, float friction, float restitution, const char *shapes);
	b2Body *GetBodyAtPoint(float x, float y, bool includeStatic);
	DisplayObject *child(const std::string &name) const;
	// A named clip of the level; a hidden stand-in if the level has none, so a missing one can't crash.
	DisplayObject *C(const std::string &name);

	int id = 0;
	b2Body *m_ground = nullptr;
	MyContactListener *myContactListener = nullptr;
	PlayerBox *playerBox = nullptr;
	std::vector<DisplayObject *> checkPoints;
	Channel checkBoxSoundChannel, jumpPlatformSoundChannel;
	static constexpr float transformCheckBoxSound = 4;

private:
	friend class PlayerBox;
	bool isEnd = false, isDying = false, isWin = false, isLose = false;
	bool winListening = false, dieListening = false;
	bool Left = false, Right = false, Up = false, Down = false;
	bool aVariable = false, wVariable = false, dVariable = false;
	DisplayObject *backGround = nullptr;
	DisplayObject *levelAim = nullptr;
	LineLayer *m_joint = nullptr;
	float backGroundStartX = 0, backGroundStartY = 0;
	float playerStartX = 0, playerStartY = 0;
	Channel ballDieSoundChannel, ballJumpSoundChannel, levelSoundChannel;
	DisplayObject dummy_;
	bool nan_logged_ = false;
	// the mobile Red Ball's controller and gravity (mobile_ball.h): its levels are these at 10.5 px / 0.208 a unit
	static constexpr float kUnit = 10.5f / 0.208f / m_physScale; // metres a Unity unit
	MobileBall mobileBall_;
};

// ClockDisp: the speedrun clock; counts frames and delivers the win and death delays.
struct ClockDisp {
	int frames = 0;
	int m_freeze = 0, m_deathDelay = 0;
	bool m_pause = true;
	int lastLevelCompleted = 0;
	Level *level = nullptr; // the level listening for its events
	std::string text = "Time: 00:00.000";
	void Update();
	void reset();
	void Pause() { m_pause = true; }
	void unpause() { m_pause = false; }
	void Freeze(int f) { m_freeze = f; }
	void DeathDelay(int f) { m_deathDelay = f; }
	static std::string cvt(int f);
};
extern ClockDisp clockDisp;

Level *CreateLevel(Library *lib, int id);
void ResetLevelStatics(); // Level_7.redCheckLevel and the like, as Game.ExitGame clears them

} // namespace rb1
