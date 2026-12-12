// Red Ball 4's scripts (behaviours.cpp): the player's ball and what it meets, the level's camera and effectors.
#pragma once
#include "scene.h"
#include <algorithm>

namespace rb4 {

// Unity's AnimationCurve (Hermite keys, clamped outside)
struct Curve {
	struct Key {
		float t, v, in, out;
	};
	std::vector<Key> keys;
	float eval(float t) const;
	static Curve from(const Json &j);
};

const Json &named_data(const char *key);

struct Tag {
	static bool IsPlayer(const GameObject *g);
	static bool IsEnemy(const GameObject *g);
	static bool Is(const GameObject *g, const char *tag);
};

// counts down in fixed steps (the game's Timer)
struct Timer {
	float time = 0, duration = 0;
	void Set(float t) { time = duration = t > 0 ? t : 0; }
	void Stop() { time = duration = 0; }
	bool isRunning() const { return time > 0 && duration > 0; }
	void step(float dt) {
		if (time > 0) time = std::max(0.0f, time - dt);
	}
};

class BodyCollision : public Behaviour {
public:
	Rigidbody2D *body = nullptr;
	Collider2D *collider = nullptr;
	bool isPlayer = false;
	Vec2 bottomDirection{0, -1};
	bool bottomLeftStuck = false, bottomRightStuck = false, landedBefore = false;
	bool topCrusherCollision = false, bottomCrusherCollision = false, leftCrusherCollision = false, rightCrusherCollision = false;
	bool topCollision = false, bottomCollision = false, leftCollision = false, rightCollision = false;
	bool topPlayerCollision = false, bottomPlayerCollision = false, leftPlayerCollision = false, rightPlayerCollision = false;
	bool underPlayerCollision = false, landedPlayerCollision = false, landedNotCharacterCollision = false;
	bool topHammerPressCollision = false, velocityJumpBottomCollision = false, impulseJumpBottomCollision = false;
	bool landed = false;
	Vec2 landedNormal;
	bool topLeftStuck = false, topRightStuck = false, rollingLeft = false, rollingRight = false;
	bool dynamicCollision = false, anyCollision = false, anyNotBorderCollision = false, playerCollision = false;
	bool enemyCollision = false, notCrusherCollision = false;
	float crushImpulse = 0;
	int pushAxis = 0;
	Vec2 velocityBefore;
	int ladderWallDirection = 0;
	bool floorCollision = false;
	bool justUnlanded() const { return landedBefore && !landed; }
	bool justLanded() const { return !landedBefore && landed; }
	bool bottomStuck() const { return bottomLeftStuck && bottomRightStuck; }
	bool crushCollision() const {
		return (topCrusherCollision && bottomCrusherCollision) || (leftCrusherCollision && rightCrusherCollision);
	}

	void Awake() override;
	void AfterStep() override;
	void OnCollisionEnter2D(Collision2D &c) override;
	void OnCollisionStay2D(Collision2D &c) override;
	float GetContactAngle(const Vec2 &n) const;

private:
	void ResetCollisions();
	void OnCollision2D(Collision2D &c, bool solved);
	void SetCollisions(GameObject *other, const Vec2 &normal, bool solved);
};

class BodyMove : public Behaviour {
public:
	const Json *data = nullptr;
	Rigidbody2D *body = nullptr;
	BodyCollision *bodyCollision = nullptr;
	float conveyorSpeed = 0;
	float moveAxis = 0;
	bool unlandedMoveEnabled = true;
	float landedAcceleration = 0, unlandedAcceleration = 0, unlandedMaxVelocity = 0;
	float rotationAcceleration = 0, rotationMaxVelocityRad = 0;
	Curve landedCurve;
	void Awake() override;
	void SetData(const Json *d);
	void Move(float axis);
	bool AnyInput() const { return moveAxis != 0; }
	float BodySpeedX() const;
	float LandedAccelerationRatio() const;
};

class BodyJump : public Behaviour {
public:
	const Json *data = nullptr;
	int jumpMode = 0; // 0 impulse, 1 velocity
	Rigidbody2D *body = nullptr;
	BodyCollision *bodyCollision = nullptr;
	float jumpVelocity = 0, jumpCooldownTime = 0, cooldown = 0;
	Curve impulseCurve;
	void Awake() override;
	void FixedUpdate() override;
	bool Jump();
	bool DoubleJump();
	bool jumpBottomCollision() const;
	void SetJumpCooldownManually(float t) { cooldown = t; }
	void UseImpulseJump() { jumpMode = 0; }
	void UseVelocityJump() { jumpMode = 1; }
	bool IsJumpCooldown() const;

private:
	void MakeJump();
};

// PowerTools' SpriteAnim: plays an AnimationClip's sprite frames on the object's SpriteRenderer
class SpriteAnim : public Behaviour {
public:
	const Clip *clip = nullptr;
	float time = 0, speed = 1;
	bool playing = false, paused = false;
	SpriteRenderer *sr = nullptr;
	void Awake() override;
	void Start() override;
	void Update() override;
	void Play(const Clip *c, float speed = 1);
	void Stop() { playing = false; }
	bool IsPlaying(const Clip *c) const { return playing && clip == c; }
	bool finished() const { return clip && !clip->loop && time >= clip->length; }
};

class CharacterHealth : public Behaviour {
public:
	int health = 1, maxHealth = 1;
	bool killed = false;
	void Awake() override;
	void Damage(int n);
	bool IsKillingDamage(int n) const { return health <= n; }
	void set_Health(int h) { health = std::max(1, std::min(maxHealth, h)); }
};

// the hooks the scripts reach each other by (the game's static events)
void on_star_taken(GameObject *star);
void on_object_score(GameObject *g);

Behaviour *make_player_behaviour(const std::string &cls);
Behaviour *make_level_behaviour(const std::string &cls);
Behaviour *make_enemy_behaviour(const std::string &cls);

} // namespace rb4
