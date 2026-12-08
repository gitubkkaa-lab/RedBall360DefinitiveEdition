// The Red Ball of the mobile Red Ball (Unity): RedBallController.FixedUpdate, its gravity and its ball, for both
// worlds of the port. Unity runs it 50 times a second in Unity units (the ball 0.208 across its radius, gravity
// 9.81); the port steps Box2D 30 times a second in metres: km metres a Unity unit, and the controller's ticks are
// counted out at 50 a second over the 30 frames.
#pragma once
#include "Box2D.h"
#include <cmath>

namespace rb1 {

struct MobileBall {
	static constexpr float kGravity = 9.81f;   // Physics2D.gravity
	static constexpr float kRadius = 0.208f;   // CircleCollider2D
	static constexpr float kFriction = 1;      // its PhysicsMaterial2D
	static constexpr float kBounce = 0;
	static constexpr float kAngularDrag = 0.05f;

	// Running, and steering in the air (Unity units a second, gained each FixedUpdate up to the most): between the
	// mobile controller's (0.5 a FixedUpdate up to 3.5 on the ground, 0.25 up to 2 in the air), which runs away, and
	// the Flash game's of the first port (the same as 0.18 up to 2.97, 0.09 up to 1.49), too slow to keep on top of
	// World 2's rolling steel balls; the jump stays the mobile one
	static constexpr float kGroundStep = 0.35f, kGroundMax = 3.3f;
	static constexpr float kAirStep = 0.18f, kAirMax = 1.8f;

	float km = 1;          // metres a Unity unit
	int jumpCoolDown = -1;
	float ticks = 0;       // FixedUpdates owed

	// One frame of the port (1/30 s) of the controller. solidAt(x, y): the body of a solid shape (not the ball) at
	// that point (metres), or null. Returns true when the ball jumped.
	template <class SolidAt> bool frame(b2Body *body, bool left, bool right, bool jump, SolidAt solidAt) {
		bool jumped = false;
		ticks += 50.0f / 30;
		while (ticks >= 1) {
			ticks -= 1;
			jumped |= tick(body, left, right, jump, solidAt);
		}
		return jumped;
	}

	// RedBallController.FixedUpdate
	template <class SolidAt> bool tick(b2Body *body, bool left, bool right, bool jump, SolidAt solidAt) {
		// on the ground: one of 7 rays down from the centre (-22.5 to -157.5 degrees) meets something at 0.21 to
		// 0.22: something solid 0.22 out, just past the ball's edge (Box2D 2.0 lets the ball sink a little in what
		// it rests on: the 0.21 is not asked)
		bool jumpOk = false;
		b2Vec2 c = body->GetPosition();
		float gx = 0; // how fast what the ball stands on moves under it, Unity units a second
		static const int kRays[7] = {3, 2, 4, 1, 5, 0, 6}; // straight down first
		for (int i : kRays) {
			float a = (-22.5f - 22.5f * i) * 3.14159265f / 180;
			// Unity's y is up, Box2D's down here
			b2Vec2 p(c.x + cosf(a) * 0.22f * km, c.y - sinf(a) * 0.22f * km);
			if (b2Body *g = solidAt(p.x, p.y)) {
				jumpOk = true;
				b2Vec2 gc = g->GetWorldCenter();
				gx = (g->GetLinearVelocity().x - g->GetAngularVelocity() * (p.y - gc.y)) / km;
				break;
			}
		}
		bool inAir = !jumpOk;
		b2Vec2 v = body->GetLinearVelocity();
		float vx = v.x / km, vy = -v.y / km; // Unity units, y up
		// the most is how fast the ball runs on what it stands on: the same on the ground, and on a moving platform
		// or a rolling steel ball it keeps up with it (level 15 of World 2: the big steel ball rolls downhill faster
		// than the ball runs, and it was left behind)
		float rx = inAir ? vx : vx - gx;
		if (left) {
			body->WakeUp();
			if (!inAir) {
				if (rx > -kGroundMax) vx -= kGroundStep;
			} else if (rx > -kAirMax) vx -= kAirStep;
		}
		if (right) {
			body->WakeUp();
			if (!inAir) {
				if (rx < kGroundMax) vx += kGroundStep;
			} else if (rx < kAirMax) vx += kAirStep;
		}
		bool jumped = false;
		if (jump && jumpOk && jumpCoolDown == -1) {
			body->WakeUp();
			if (vy > 0) vy *= 0.6f;
			vy += 255 * 0.02f / 1; // AddForce(0, 255) for a FixedUpdate on its mass of 1
			jumpCoolDown = 30;
			jumped = true;
		}
		if (jumpCoolDown > -1) jumpCoolDown--;
		body->SetLinearVelocity(b2Vec2(vx * km, -vy * km));
		return jumped;
	}
};

} // namespace rb1
