// What a level has besides the player: its camera (ProCamera2D with the game's offsets and boundaries), its
// background, stars, water, checkpoints, the effectors at its end, and the little tweens and effects.
#include "behaviours.h"
#include "game_state.h"
#include <cmath>

namespace rb4 {

void player_send(const char *method);

static float fdt(const Component *c) { return c->scene()->dt * c->scene()->timeScale; }
static float half_width() { return game().cameraSize * 16.0f / 9.0f; }

// ------------------------------------------------------------------ the camera
// Camera Y from CameraOffsetY's nodes (absolute, by the target's x), X the target's plus CameraOffsetX's (by the
// camera's half width), smoothed as ProCamera2D does, kept inside the level's numeric boundaries.
struct CameraState {
	std::vector<Vec2> offsetX, offsetY;
	bool useLeft = false, useRight = false, useTop = false, useBottom = false;
	float left = 0, right = 0, top = 0, bottom = 0;
	float smoothX = 0.02f, smoothY = 0.02f;
	Vec2 smoothed, prevTarget;
	bool started = false;
};
static CameraState g_cam;

static float node_value(const std::vector<Vec2> &n, float x) {
	if (n.empty()) return 0;
	if (n.size() == 1) return n[0].y;
	size_t i = 1;
	while (i < n.size() - 1 && n[i].x <= x) i++;
	const Vec2 &a = n[i - 1], &b = n[i];
	float r = b.x != a.x ? (x - a.x) / (b.x - a.x) : 0;
	r = std::max(0.0f, std::min(1.0f, r));
	return a.y + (b.y - a.y) * r;
}

static void read_nodes(const Json &j, std::vector<Vec2> &out) {
	out.clear();
	for (size_t i = 0; i < j.size(); i++) out.push_back(Vec2(j[i]["x"].f(), j[i]["y"].f()));
}

// ProCamera2D's Utils.SmoothApproach
static float smooth_approach(float past, float pastTarget, float target, float speed, float dt) {
	float t = dt * speed;
	if (t <= 0) return past;
	float v = (target - pastTarget) / t;
	float f = past - pastTarget + v;
	return target - v + f * expf(-t);
}

static Vec2 camera_target() {
	Game &g = game();
	Vec2 p = g.cameraTarget;
	if (g.player && !g.player->destroyed) {
		GameObject *t = g.player->child("CameraTarget");
		p = t ? t->position() : g.player->position();
	}
	return p;
}

static Vec2 camera_goal(const Vec2 &t) {
	Vec2 c = t;
	if (!g_cam.offsetX.empty()) c.x += node_value(g_cam.offsetX, t.x) * half_width();
	if (!g_cam.offsetY.empty()) c.y = node_value(g_cam.offsetY, t.x);
	return c;
}

static Vec2 clamp_camera(Vec2 c) {
	float hw = half_width(), hh = game().cameraSize;
	if (g_cam.useLeft && c.x - hw < g_cam.left) c.x = g_cam.left + hw;
	if (g_cam.useRight && c.x + hw > g_cam.right) c.x = g_cam.right - hw;
	if (g_cam.useLeft && g_cam.useRight && g_cam.right - g_cam.left < 2 * hw) c.x = (g_cam.left + g_cam.right) * 0.5f;
	if (g_cam.useBottom && c.y - hh < g_cam.bottom) c.y = g_cam.bottom + hh;
	if (g_cam.useTop && c.y + hh > g_cam.top) c.y = g_cam.top - hh;
	return c;
}

class ProCamera2D : public Behaviour {
public:
	void Awake() override {
		g_cam = CameraState();
		g_cam.smoothX = std::max(0.001f, field("HorizontalFollowSmoothness").f(0.02f));
		g_cam.smoothY = std::max(0.001f, field("VerticalFollowSmoothness").f(0.02f));
		game().cameraSize = 5.396f;
	}
	void place(bool snap) {
		Game &g = game();
		Vec2 t = camera_goal(camera_target());
		if (snap || !g_cam.started) {
			g_cam.smoothed = g_cam.prevTarget = t;
			g_cam.started = true;
		} else {
			float dt = scene()->dt * scene()->timeScale;
			Vec2 s;
			s.x = smooth_approach(g_cam.smoothed.x, g_cam.prevTarget.x, t.x, 1 / g_cam.smoothX, dt);
			s.y = smooth_approach(g_cam.smoothed.y, g_cam.prevTarget.y, t.y, 1 / g_cam.smoothY, dt);
			g_cam.smoothed = s;
			g_cam.prevTarget = t;
		}
		g.camera = clamp_camera(g_cam.smoothed);
		g.cameraTarget = clamp_camera(t);
	}
	void Start() override { place(true); }
	void LateUpdate() override { place(false); }
};

class CameraOffsetX : public Behaviour {
public:
	void Awake() override { read_nodes(field("offsetNodes"), g_cam.offsetX); }
};
class CameraOffsetY : public Behaviour {
public:
	void Awake() override { read_nodes(field("offsetNodes"), g_cam.offsetY); }
};
class ProCamera2DNumericBoundaries : public Behaviour {
public:
	void Awake() override {
		if (!field("UseNumericBoundaries").b(true)) return;
		g_cam.useLeft = field("UseLeftBoundary").b();
		g_cam.useRight = field("UseRightBoundary").b();
		g_cam.useTop = field("UseTopBoundary").b();
		g_cam.useBottom = field("UseBottomBoundary").b();
		g_cam.left = field("LeftBoundary").f();
		g_cam.right = field("RightBoundary").f();
		g_cam.top = field("TopBoundary").f();
		g_cam.bottom = field("BottomBoundary").f();
	}
};

// the sky follows the camera; its top and bottom parts slide by the camera's place in the level
class CameraBackground : public Behaviour {
public:
	GameObject *topPart = nullptr, *bottomPart = nullptr;
	float topY = 0, bottomY = 0;
	bool constantX = false;
	void Awake() override {
		topPart = field_go("topPartTransform");
		bottomPart = field_go("bottomPartTransform");
		constantX = field("constantX").b();
		if (topPart) topY = topPart->lpos.y;
		if (bottomPart) bottomY = bottomPart->lpos.y;
	}
	static bool extent(GameObject *g, float &lo, float &hi) {
		SpriteRenderer *sr = g->get<SpriteRenderer>();
		if (!sr || !sr->lib) return false;
		Symbol *s = sr->lib->symbol(sr->sym);
		if (!s || s->images.empty() || !s->images[0]) return false;
		Image *im = s->images[0];
		lo = im->ox * 0.01f * g->lscale.x;
		hi = (im->ox + im->pw / im->zoom) * 0.01f * g->lscale.x;
		return true;
	}
	void slide(GameObject *part, float y, float t) {
		if (!part) return;
		float hw = half_width(), lo = 0, hi = 0;
		float x = -hw;
		if (extent(part, lo, hi)) {
			float w = hi - lo;
			x = -hw - lo + t * (2 * hw - w);
			if (constantX || w <= 2 * hw) x = -(lo + hi) * 0.5f;
		}
		part->set_local_position(Vec2(x, y));
	}
	void LateUpdate() override {
		Game &g = game();
		go->set_position(g.camera);
		float t = 0.5f;
		if (g_cam.useLeft && g_cam.useRight) {
			float hw = half_width(), a = g_cam.left + hw, b = g_cam.right - hw;
			t = b > a ? (g.camera.x - a) / (b - a) : 0.5f;
			t = std::max(0.0f, std::min(1.0f, t));
		}
		slide(topPart, topY, t);
		slide(bottomPart, bottomY, t);
	}
	void Start() override { LateUpdate(); }
};

// ------------------------------------------------------------------ the level's settings
class LevelGravity : public Behaviour {
public:
	void Awake() override {
		float gy = field("GravityY").f(-15);
		scene()->physics.gravity = Vec2(0, gy);
		if (scene()->world) scene()->world->SetGravity(b2Vec2(0, gy));
	}
};

// time starts slow and comes up to speed (timeScaleCurve over its first moments)
class LevelSoftStart : public Behaviour {
public:
	Curve curve;
	float t = 0;
	static constexpr float kTime = 0.2f;
	void Awake() override {
		curve = Curve::from(field("timeScaleCurve"));
		scene()->timeScale = std::max(0.05f, curve.eval(0));
	}
	void Update() override {
		if (t >= kTime) return;
		t += scene()->dt;
		scene()->timeScale = t >= kTime ? 1.0f : std::max(0.05f, curve.eval(t / kTime));
	}
};

// ------------------------------------------------------------------ stars
class Star : public Behaviour {
public:
	bool taken = false;
	void Start() override { game().starsTotal++; }
	bool Call(const std::string &m) override {
		if (m != "TakeStar") return false;
		if (taken) return true;
		taken = true;
		scene()->play_sound("star");
		game().stars++;
		scene()->destroy(go);
		return true;
	}
};

// what was before the checkpoint the level restarts at is gone (its stars among them)
static GameObject *checkpoint_object(Scene *s, int index) {
	for (auto &o : s->objs) {
		if (o->destroyed) continue;
		Behaviour *cp = o->behaviour("CheckpointFlag");
		if (!cp) cp = o->behaviour("CheckpointManual");
		if (cp && cp->field("index").i() == index) return o.get();
	}
	return nullptr;
}

class BeforeCheckpointDestroyEffect : public Behaviour {
public:
	void Start() override {
		int cp = game().checkpoint;
		if (cp <= 0) return;
		GameObject *c = checkpoint_object(scene(), cp);
		if (c && go->position().x < c->position().x) scene()->destroy(go);
	}
};

// the star's picture in the season the game is in (ours: always the default one, not Christmas')
class SeasonSpriteVariations : public Behaviour {
public:
	void Awake() override {
		const Json &a = scene()->asset(field("defaultSprite"));
		SpriteRenderer *sr = go->get<SpriteRenderer>();
		if (sr && a["sym"].is_num()) sr->sym = a["sym"].i();
	}
};

// ------------------------------------------------------------------ DOTweenAnimation (the stars' swing and the like)
static float ease(int type, float t) {
	const float PI = 3.14159265f;
	switch (type) {
	case 2: return 1 - cosf(t * PI / 2);
	case 3: return sinf(t * PI / 2);
	case 4: return -(cosf(PI * t) - 1) / 2;
	case 5: return t * t;
	case 6: return 1 - (1 - t) * (1 - t);
	case 7: return t < 0.5f ? 2 * t * t : 1 - powf(-2 * t + 2, 2) / 2;
	case 8: return t * t * t;
	case 9: return 1 - powf(1 - t, 3);
	case 10: return t < 0.5f ? 4 * t * t * t : 1 - powf(-2 * t + 2, 3) / 2;
	default: return t;
	}
}

class DOTweenAnimation : public Behaviour {
public:
	GameObject *target = nullptr;
	int type = 0, easeType = 1, loops = 1, loopType = 0;
	float duration = 1, delay = 0, t = 0;
	bool relative = false, from = false, done = false;
	Vec2 startP, endP, startS, endS;
	float startR = 0, endR = 0;
	void Start() override {
		target = field("targetIsSelf").b(true) ? go : field_go("targetGO");
		if (!target) target = go;
		type = field("animationType").i();
		easeType = field("easeType").i(1);
		loops = field("loops").i(1);
		loopType = field("loopType").i();
		duration = std::max(0.001f, field("duration").f(1));
		delay = field("delay").f();
		relative = field("isRelative").b();
		from = field("isFrom").b();
		const Json &v = field("endValueV3");
		Vec2 e(v["x"].f(), v["y"].f());
		startP = type == 1 ? target->position() : target->lpos;
		startR = target->lrot;
		startS = target->lscale;
		endP = relative ? startP + e : e;
		endR = relative ? startR + v["z"].f() : v["z"].f();
		endS = Vec2(v["x"].f(), v["y"].f());
		if (type == 5 && field("optionalBool0").b()) endS = Vec2(field("endValueFloat").f(), field("endValueFloat").f());
		if (from) {
			std::swap(startP, endP);
			std::swap(startR, endR);
			std::swap(startS, endS);
		}
		if (!field("autoPlay").b(true)) done = true;
	}
	void apply(float k) {
		switch (type) {
		case 1: target->set_position(startP + (endP - startP) * k); break;
		case 2: target->set_local_position(startP + (endP - startP) * k); break;
		case 3:
		case 4: target->set_local_rotation(startR + (endR - startR) * k); break;
		case 5: target->set_local_scale(startS + (endS - startS) * k); break;
		default: break;
		}
	}
	void Update() override {
		if (done || !target) return;
		t += scene()->dt * scene()->timeScale;
		float r = t - delay;
		if (r < 0) return;
		int cycle = (int)(r / duration);
		if (loops >= 0 && cycle >= std::max(1, loops)) {
			done = true;
			bool back = loopType == 1 && (std::max(1, loops) % 2 == 0);
			apply(back ? 0.0f : 1.0f);
			return;
		}
		float k = fmodf(r, duration) / duration;
		if (loopType == 1 && (cycle & 1)) k = 1 - k;
		apply(ease(easeType, k));
	}
};

// ------------------------------------------------------------------ effectors
// what falls out of the level: boxes go, the player dies
class DestroyEffector : public Behaviour {
public:
	void OnTriggerEnter2D(Collider2D *o) override {
		GameObject *g = o->attached ? o->attached->go : o->go;
		if (Tag::IsPlayer(g)) {
			player_send("ManuallyKill");
			return;
		}
		if (Tag::Is(g, "BombBox")) {
			g->SendMessage("Boom");
			return;
		}
		scene()->destroy(g);
	}
};

class PlayerVelocityJumpEffector : public Behaviour {
public:
	void OnTriggerEnter2D(Collider2D *o) override {
		GameObject *g = o->attached ? o->attached->go : o->go;
		if (!Tag::IsPlayer(g)) return;
		if (BodyJump *j = g->get<BodyJump>()) j->UseVelocityJump();
	}
	void OnTriggerExit2D(Collider2D *o) override {
		GameObject *g = o->attached ? o->attached->go : o->go;
		if (!Tag::IsPlayer(g)) return;
		if (BodyJump *j = g->get<BodyJump>()) j->UseImpulseJump();
	}
};

class PlayerPassLevelEffector : public Behaviour {
public:
	bool used = false;
	void OnTriggerEnter2D(Collider2D *o) override {
		GameObject *g = o->attached ? o->attached->go : o->go;
		if (used || !Tag::IsPlayer(g)) return;
		used = true;
		Behaviour *pb = g->behaviour("PlayerBall");
		if (Fsm *f = pb ? dynamic_cast<Fsm *>(pb->field_comp("fsm")) : nullptr) f->SendEvent("Pass");
		scene()->play_sound("new_level");
		Game &gm = game();
		gm.passed = true;
		gm.passDelay = 1.5f;
	}
};

class WaterSplash : public Behaviour {
public:
	void OnTriggerEnter2D(Collider2D *o) override {
		GameObject *g = o->attached ? o->attached->go : o->go;
		if (!Tag::Is(g, "NotSplasher")) scene()->play_sound("water_splash");
		if (Rigidbody2D *rb = o->attached) {
			Vec2 v = rb->velocity();
			if (Vec2::dot(v, v) > 64) rb->set_velocity(v.norm() * 8);
		}
	}
};

// a box the player gets stuck past: the ball is sad (the level can't be won from there)
class PlayerSadBoundaries : public Behaviour {
public:
	float top = 0, bottom = 0, left = 0, right = 0;
	int checkpointIndex = 0;
	bool sent = false;
	void Awake() override {
		top = field("top").f();
		bottom = field("bottom").f();
		left = field("left").f();
		right = field("right").f();
		checkpointIndex = field("checkpointIndex").i();
	}
	void FixedUpdate() override {
		if (sent || checkpointIndex > game().checkpoint) return;
		if (top == 0 && bottom == 0 && left == 0 && right == 0) return;
		Vec2 p = go->position();
		if (top != 0 && !(p.y > top)) return;
		if (bottom != 0 && !(p.y < bottom)) return;
		if (left != 0 && !(p.x < left)) return;
		if (right != 0 && !(p.x > right)) return;
		sent = true;
		player_send("OnPlayerSadEvent");
	}
};

// the bridge's planks start heavy in the air, then free
class BodyStartDragEffect : public Behaviour {
public:
	float effectDrag = 10, effectTime = 1, t = 0, defaultDrag = 0;
	Rigidbody2D *body = nullptr;
	void Awake() override {
		effectDrag = field("effectDrag").f(10);
		effectTime = std::max(0.001f, field("effectTime").f(1));
		body = go->rb;
		if (body) defaultDrag = body->linearDrag;
		if (body && body->body) body->body->SetLinearDamping(effectDrag);
	}
	void FixedUpdate() override {
		if (!body || !body->body || t >= effectTime) return;
		t += fdt(this);
		float k = std::min(1.0f, t / effectTime);
		body->body->SetLinearDamping(effectDrag + (defaultDrag - effectDrag) * k);
	}
};

// ------------------------------------------------------------------ checkpoints
class CheckpointBorder : public Behaviour {
public:
	void EnableBorder(bool on) {
		if (on) {
			g_cam.useLeft = true;
			g_cam.left = go->position().x + 0.0333f;
		} else
			scene()->destroy(go);
	}
};

class CheckpointFlag : public Behaviour {
public:
	int index = 0;
	GameObject *flag = nullptr;
	float flagY0 = 0, raise = -1;
	void Awake() override {
		index = field("index").i();
		flag = field_go("flagTransform");
		if (flag) flagY0 = flag->lpos.y;
		if (flag && game().checkpoint >= index) flag->set_local_position(Vec2(flag->lpos.x, 1.5f));
	}
	void Start() override {
		if (auto *b = dynamic_cast<CheckpointBorder *>(field_comp("checkpointBorder"))) b->EnableBorder(index == game().checkpoint);
	}
	void ApplyCheck() {
		Game &g = game();
		if (index <= g.checkpoint) return;
		g.checkpoint = index;
		raise = 0;
		scene()->play_sound("checkpoint");
		player_send("OnPlayerSmileEvent");
	}
	void Update() override {
		if (raise < 0 || !flag) return;
		raise += scene()->dt;
		float k = std::min(1.0f, raise / 0.5f);
		k = 1 - (1 - k) * (1 - k);
		flag->set_local_position(Vec2(flag->lpos.x, flagY0 + (1.5f - flagY0) * k));
		if (k >= 1) raise = -1;
	}
	bool Call(const std::string &m) override {
		if (m == "ApplyCheck") {
			ApplyCheck();
			return true;
		}
		return false;
	}
};

class CheckpointCrossCheck : public Behaviour {
public:
	CheckpointFlag *flag = nullptr;
	void Awake() override { flag = go->get<CheckpointFlag>(); }
	void Update() override {
		Game &g = game();
		if (!flag || !g.player || g.player->destroyed || flag->index <= g.checkpoint) return;
		if (g.player->position().x > go->position().x) {
			Behaviour *pb = g.player->behaviour("PlayerBall");
			Fsm *f = pb ? dynamic_cast<Fsm *>(pb->field_comp("fsm")) : nullptr;
			if (!f || f->ActiveStateName() == "Alive") flag->ApplyCheck();
		}
	}
};

// ------------------------------------------------------------------ the factory
Behaviour *make_level_behaviour(const std::string &c) {
	if (c == "ProCamera2D") return new ProCamera2D;
	if (c == "CameraOffsetX") return new CameraOffsetX;
	if (c == "CameraOffsetY") return new CameraOffsetY;
	if (c == "ProCamera2DNumericBoundaries") return new ProCamera2DNumericBoundaries;
	if (c == "CameraBackground") return new CameraBackground;
	if (c == "LevelGravity") return new LevelGravity;
	if (c == "LevelSoftStart") return new LevelSoftStart;
	if (c == "Star") return new Star;
	if (c == "BeforeCheckpointDestroyEffect") return new BeforeCheckpointDestroyEffect;
	if (c == "SeasonSpriteVariations") return new SeasonSpriteVariations;
	if (c == "DOTweenAnimation") return new DOTweenAnimation;
	if (c == "DestroyEffector") return new DestroyEffector;
	if (c == "PlayerVelocityJumpEffector") return new PlayerVelocityJumpEffector;
	if (c == "PlayerPassLevelEffector") return new PlayerPassLevelEffector;
	if (c == "WaterSplash") return new WaterSplash;
	if (c == "PlayerSadBoundaries") return new PlayerSadBoundaries;
	if (c == "BodyStartDragEffect") return new BodyStartDragEffect;
	if (c == "CheckpointBorder") return new CheckpointBorder;
	if (c == "CheckpointFlag") return new CheckpointFlag;
	if (c == "CheckpointCrossCheck") return new CheckpointCrossCheck;
	return nullptr;
}

Behaviour *make_behaviour(const std::string &c) {
	if (c == "BodyCollision") return new BodyCollision;
	if (c == "BodyMove") return new BodyMove;
	if (c == "BodyJump") return new BodyJump;
	if (Behaviour *b = make_player_behaviour(c)) return b;
	if (Behaviour *b = make_enemy_behaviour(c)) return b;
	return make_level_behaviour(c);
}

// the game's events the HUD listens to
void on_star_taken(GameObject *) {}
void on_object_score(GameObject *) {}

} // namespace rb4
