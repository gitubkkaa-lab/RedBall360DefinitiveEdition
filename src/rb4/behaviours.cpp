// Red Ball 4's scripts, ported from the game's code (Il2CppDumper + Ghidra of libil2cpp.so): the same fields,
// constants and order of things, on the scene's Unity-like components (scene.h).
#include "behaviours.h"
#include "game_state.h"
#include "../engine/audio.h"
#include "../engine/platform.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace rb4 {

static const float kRad = 57.29578f;

// ------------------------------------------------------------------ AnimationCurve
float Curve::eval(float t) const {
	if (keys.empty()) return 0;
	if (t <= keys.front().t) return keys.front().v;
	if (t >= keys.back().t) return keys.back().v;
	for (size_t i = 0; i + 1 < keys.size(); i++) {
		const Key &a = keys[i], &b = keys[i + 1];
		if (t > b.t) continue;
		float dt = b.t - a.t;
		if (dt <= 0) return b.v;
		if (fabsf(a.out) > 1e20f || fabsf(b.in) > 1e20f) return a.v; // stepped
		float s = (t - a.t) / dt, s2 = s * s, s3 = s2 * s;
		float h00 = 2 * s3 - 3 * s2 + 1, h10 = s3 - 2 * s2 + s, h01 = -2 * s3 + 3 * s2, h11 = s3 - s2;
		return h00 * a.v + h10 * dt * a.out + h01 * b.v + h11 * dt * b.in;
	}
	return keys.back().v;
}

Curve Curve::from(const Json &j) {
	Curve c;
	const Json &k = j["curve"];
	for (size_t i = 0; i < k.size(); i++) c.keys.push_back({k[i][(size_t)0].f(), k[i][1].f(), k[i][2].f(), k[i][3].f()});
	return c;
}

// the game's data objects (ScriptableObjects), by "Class/name"
const Json &named_data(const char *key) {
	const Json &ref = Scene::common()["named"][key];
	return Scene::common()["assets"][ref["a"].s()]["f"];
}

// ------------------------------------------------------------------ tags and the like (Tag)
bool Tag::IsPlayer(const GameObject *g) { return g && g->tag == "GameController"; }
bool Tag::IsEnemy(const GameObject *g) {
	if (!g) return false;
	const std::string &t = g->tag;
	return t == "RollBox" || t == "TaranBox" || t == "NinjaBox" || t == "BombBox" || t == "AlienBox" || t == "BoomBox" ||
		t.compare(0, 7, "BossBox") == 0 || t == "NinjaBoxSpawned" || t == "RollBoxSpawned";
}
bool Tag::Is(const GameObject *g, const char *tag) { return g && g->tag == tag; }

// ------------------------------------------------------------------ BodyCollision
// What a body touches, from the contacts of the last step, by the angle of each contact's normal against gravity's
// direction: under it (bottom, landed), on its sides, over it. Starts over after each step (AfterStep).
static const float topAngle = 135, middleAngle = 90, landedAngle = 75, underAngle = 90, bottomAngle = 45;

void BodyCollision::Awake() {
	body = go->rb;
	collider = go->get<Collider2D>();
	isPlayer = Tag::IsPlayer(go);
	ResetCollisions();
}

void BodyCollision::ResetCollisions() {
	topCrusherCollision = bottomCrusherCollision = leftCrusherCollision = rightCrusherCollision = false;
	topCollision = bottomCollision = leftCollision = rightCollision = false;
	topPlayerCollision = bottomPlayerCollision = leftPlayerCollision = rightPlayerCollision = false;
	underPlayerCollision = landedPlayerCollision = landedNotCharacterCollision = topHammerPressCollision = false;
	velocityJumpBottomCollision = impulseJumpBottomCollision = false;
	landedBefore = landed;
	landed = false;
	bottomLeftStuck = bottomRightStuck = false;
	landedNormal = Vec2();
	topLeftStuck = topRightStuck = rollingLeft = rollingRight = false;
	dynamicCollision = anyCollision = anyNotBorderCollision = playerCollision = enemyCollision = notCrusherCollision = false;
	ladderWallDirection = 0;
	floorCollision = false;
	bottomDirection = Vec2(0, -1); // Gravity.direction
	crushImpulse = 0;
	pushAxis = 0;
}

void BodyCollision::AfterStep() {
	ResetCollisions();
	if (body) velocityBefore = body->velocity();
}

float BodyCollision::GetContactAngle(const Vec2 &n) const {
	const Vec2 &d = bottomDirection;
	float l = sqrtf((n.x * n.x + n.y * n.y) * (d.x * d.x + d.y * d.y));
	float a = 0;
	if (l >= 1e-15f) {
		float c = (d.y * -n.y - n.x * d.x) / l;
		c = std::max(-1.0f, std::min(1.0f, c));
		a = acosf(c) * kRad;
	}
	return (n.y * d.x - n.x * d.y) >= 0 ? a : -a;
}

void BodyCollision::OnCollisionEnter2D(Collision2D &c) { OnCollision2D(c, false); }
void BodyCollision::OnCollisionStay2D(Collision2D &c) {
	OnCollision2D(c, true);
	if (!c.contacts.empty()) crushImpulse += fabsf(c.contacts[0].normalImpulse);
}

void BodyCollision::OnCollision2D(Collision2D &c, bool solved) {
	Vec2 pos = body ? body->position() : go->position();
	for (auto &cp : c.contacts) {
		if (!cp.enabled) continue;
		// the normal towards this body
		Vec2 n = cp.normal;
		if (n.x * (pos.x - cp.point.x) + n.y * (pos.y - cp.point.y) < 0) n = -n;
		SetCollisions(c.collider ? c.collider->go : nullptr, n, solved);
		float a = fabsf(GetContactAngle(n));
		if (a <= landedAngle) {
			// the most upward of the landed normals (Gravity.sign: -1)
			if (n.y >= landedNormal.y && ladderWallDirection == 0) {
				landedNormal = n;
				float ang = GetContactAngle(n);
				rollingLeft = ang > bottomAngle && ang < landedAngle;
				rollingRight = ang < -bottomAngle && ang > -landedAngle;
			}
		}
	}
	// SetDynamicCollision, SetTagCollisions
	if (c.rigidbody && c.rigidbody->bodyType == 0) dynamicCollision = true;
	GameObject *o = c.gameObject;
	if (Tag::IsPlayer(o)) playerCollision = true;
	if (Tag::IsEnemy(o)) enemyCollision = true;
	if (Tag::Is(o, "NotCrusher")) notCrusherCollision = true;
	if (o && o->name.find("Border") == std::string::npos) anyNotBorderCollision = true;
}

void BodyCollision::SetCollisions(GameObject *o, const Vec2 &n, bool solved) {
	float ang = GetContactAngle(n), a = fabsf(ang);
	bool notCrusher = Tag::Is(o, "NotCrusher"), player = Tag::IsPlayer(o), enemy = Tag::IsEnemy(o);
	bool notJumper = Tag::Is(o, "PlayerJumpDisabler"), hammer = Tag::Is(o, "HammerPress");
	if (a >= topAngle) {
		topCollision = true;
		if (!notCrusher) topCrusherCollision = true;
		if (player) topPlayerCollision = true;
		if (hammer) topHammerPressCollision = true;
	}
	if (a <= bottomAngle) {
		bottomCollision = true;
		if (!notJumper) {
			velocityJumpBottomCollision = true;
			if (solved) impulseJumpBottomCollision = true;
		}
		if (!notCrusher) bottomCrusherCollision = true;
		if (player) bottomPlayerCollision = true;
	}
	if (a <= underAngle && player) underPlayerCollision = true;
	if (ang > bottomAngle && ang < topAngle) {
		leftCollision = true;
		if (!notCrusher) leftCrusherCollision = true;
		if (player) leftPlayerCollision = true;
	}
	if (ang < -bottomAngle && ang > -topAngle) {
		rightCollision = true;
		if (!notCrusher) rightCrusherCollision = true;
		if (player) rightPlayerCollision = true;
	}
	if (ang > landedAngle) topLeftStuck = true;
	if (ang < -landedAngle) topRightStuck = true;
	if (ang > bottomAngle && ang < middleAngle) bottomLeftStuck = true;
	if (ang < -bottomAngle && ang > -middleAngle) bottomRightStuck = true;
	if (a <= landedAngle) {
		landed = true;
		if (player) landedPlayerCollision = true;
		else if (!enemy) landedNotCharacterCollision = true;
	}
	if (ang == 0) floorCollision = true;
	anyCollision = true;
}

// ------------------------------------------------------------------ BodyMove
void BodyMove::Awake() {
	body = go->rb;
	bodyCollision = go->get<BodyCollision>();
	if (!data) {
		const Json &a = scene()->asset(field("bodyMoveData"));
		data = a.has("f") ? &a["f"] : &named_data("BodyMoveData/PlayerBall");
	}
	const Json &d = *data;
	landedAcceleration = d["landedAcceleration"].f();
	landedCurve = Curve::from(d["landedAccelerationCurve"]);
	unlandedAcceleration = d["unlandedAcceleration"].f();
	unlandedMaxVelocity = d["unlandedMaxVelocity"].f();
	rotationAcceleration = d["rotationAcceleration"].f();
	rotationMaxVelocityRad = d["rotationMaxVelocityRad"].f();
}

void BodyMove::SetData(const Json *d) {
	data = d;
	if (awoken) Awake();
}

float BodyMove::BodySpeedX() const { return body->velocity().x - conveyorSpeed; }

float BodyMove::LandedAccelerationRatio() const {
	float v = BodySpeedX();
	if ((moveAxis > 0 && v > 0) || (moveAxis < 0 && v < 0)) return landedCurve.eval(fabsf(v));
	return 1;
}

void BodyMove::Move(float axis) {
	moveAxis = axis;
	if (axis == 0 || !body || !bodyCollision) return;
	BodyCollision *bc = bodyCollision;
	if (bc->bottomCollision) {
		// along the ground under it
		float f = axis * body->get_mass() * LandedAccelerationRatio() * landedAcceleration;
		body->add_force(Vec2(bc->landedNormal.y * f, -bc->landedNormal.x * f));
	}
	if (!bc->landed || (bc->bottomLeftStuck && bc->bottomRightStuck)) {
		float v = BodySpeedX();
		bool use = unlandedMoveEnabled && ((axis > 0 && v < unlandedMaxVelocity) || (axis < 0 && v > -unlandedMaxVelocity));
		if (use) body->add_force(Vec2(axis * body->get_mass() * unlandedAcceleration, 0));
	}
	// rolling: torque up to the most angular speed, in the input's direction (Gravity.sign: -1)
	float w = body->angular_velocity(), maxw = rotationMaxVelocityRad * kRad;
	bool rot = (axis > 0 && w > -maxw) || (axis < 0 && w < maxw);
	if (rot) body->add_torque(axis * -1.0f * body->get_mass() * rotationAcceleration);
}

// ------------------------------------------------------------------ BodyJump
void BodyJump::Awake() {
	body = go->rb;
	bodyCollision = go->get<BodyCollision>();
	jumpMode = field("jumpMode").i();
	if (!data) {
		const Json &a = scene()->asset(field("bodyJumpData"));
		data = a.has("f") ? &a["f"] : &named_data("BodyJumpData/PlayerBall");
	}
	jumpVelocity = (*data)["jumpVelocity"].f();
	jumpCooldownTime = (*data)["jumpCooldownTime"].f();
	impulseCurve = Curve::from((*data)["impulseCurve"]);
}

bool BodyJump::jumpBottomCollision() const {
	if (!bodyCollision) return false;
	return jumpMode == 0 ? bodyCollision->impulseJumpBottomCollision : bodyCollision->velocityJumpBottomCollision;
}

bool BodyJump::IsJumpCooldown() const { return cooldown > 0; }

bool BodyJump::Jump() {
	if (IsJumpCooldown()) return false;
	MakeJump();
	cooldown = jumpCooldownTime;
	return true;
}

bool BodyJump::DoubleJump() {
	if (IsJumpCooldown()) return false;
	Vec2 v = body->velocity();
	if (v.y < 0) body->set_velocity(Vec2(v.x, 0));
	MakeJump();
	cooldown = jumpCooldownTime;
	return true;
}

void BodyJump::MakeJump() {
	if (!body) return;
	if (jumpMode == 1) {
		// VelocityJump
		body->set_velocity(Vec2(body->velocity().x, jumpVelocity));
	} else {
		// ImpulseJump: less the faster it already goes up
		float ratio = impulseCurve.eval(body->velocity().y);
		body->add_impulse(Vec2(0, body->get_mass() * ratio * jumpVelocity));
	}
}

void BodyJump::FixedUpdate() {
	if (cooldown > 0) cooldown -= scene()->dt * scene()->timeScale;
}

} // namespace rb4
