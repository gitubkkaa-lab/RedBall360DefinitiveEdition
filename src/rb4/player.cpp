// The player's ball: PlayerBalls (puts it in the level), PlayerBall (its states, driven by its two PlayMaker FSMs),
// PlayerMove / PlayerJump (the pad on BodyMove / BodyJump), and what touches it: stars, water, falls.
#include "behaviours.h"
#include "game_state.h"
#include <cmath>

namespace rb4 {

static float fdt(const Component *c) { return c->scene()->dt * c->scene()->timeScale; }

// ------------------------------------------------------------------ SpriteAnim
void SpriteAnim::Awake() { sr = go->get<SpriteRenderer>(); }
void SpriteAnim::Start() {
	if (!clip) {
		const Clip *c = scene()->clip(field("m_defaultAnim"));
		if (c) Play(c);
	}
}
void SpriteAnim::Play(const Clip *c, float s) {
	if (!sr) sr = go->get<SpriteRenderer>();
	clip = c;
	speed = s;
	time = 0;
	playing = c != nullptr;
	if (sr && c) {
		int sym = c->sym_at(0);
		if (sym) sr->sym = sym;
	}
}
void SpriteAnim::Update() {
	if (!playing || paused || !clip || !sr) return;
	time += scene()->dt * scene()->timeScale * speed;
	int sym = clip->sym_at(clip->loop ? time : std::min(time, clip->length));
	if (sym) sr->sym = sym;
}

// ------------------------------------------------------------------ CharacterHealth
void CharacterHealth::Awake() {
	health = maxHealth = std::max(1, field("health").i(1));
}
void CharacterHealth::Damage(int n) {
	if (killed) return;
	health = std::max(0, health - n);
	go->SendMessage("OnCharacterDamaged");
	if (health == 0) {
		killed = true;
		on_object_score(go);
		go->SendMessage("OnCharacterKilled");
	}
}

// ------------------------------------------------------------------ PlayerMove
class PlayerMove : public Behaviour {
public:
	BodyCollision *bodyCollision = nullptr;
	BodyMove *bodyMove = nullptr;
	bool inputEnabled = true;
	void Awake() override {
		bodyCollision = go->get<BodyCollision>();
		bodyMove = go->get<BodyMove>();
	}
	void FixedUpdate() override {
		Game &g = game();
		float axis = inputEnabled && g.inputEnabled ? g.moveAxis : 0;
		if (bodyCollision && bodyCollision->ladderWallDirection != 0) {
			if (g.jump) axis = (float)-bodyCollision->ladderWallDirection;
			axis *= 0.9f;
		}
		if (bodyMove) bodyMove->Move(axis);
	}
};

// ------------------------------------------------------------------ PlayerJump
class PlayerJump : public Behaviour {
public:
	static constexpr float jumpHelpTime = 0.2f, jumpHelpCancelTime = 0.1f;
	static constexpr int doubleJumpAttempts = 8;
	BodyJump *bodyJump = nullptr;
	BodyCollision *bodyCollision = nullptr;
	Timer jumpHelpTimer, jumpHelpCancelTimer, jumpCancelTimer;
	bool jumpButtonBefore = false, inputEnabled = true, jumpEnabled = true, jumpHelpEnabled = true;
	bool doubleJumpListen = false;
	int doubleJumpAttempt = 0;

	void Awake() override {
		bodyJump = go->get<BodyJump>();
		bodyCollision = go->get<BodyCollision>();
	}
	bool JumpButton() const { return game().jump && game().inputEnabled; }
	bool JumpCollision() const {
		return (bodyJump && bodyJump->jumpBottomCollision()) || (bodyCollision && bodyCollision->bottomStuck());
	}
	bool MakeJump() {
		if (jumpCancelTimer.isRunning() || !bodyJump) return false;
		if (!bodyJump->Jump()) return false;
		scene()->play_sound("pl_jump");
		return true;
	}
	bool MakeDoubleJump() {
		if (jumpCancelTimer.isRunning() || !bodyJump) return false;
		if (!bodyJump->DoubleJump()) return false;
		scene()->play_sound("pl_jump");
		return true;
	}
	void UpdateJumpHelp() {
		// a moment after it leaves the ground it can still jump
		if (bodyCollision && bodyCollision->justUnlanded() && !jumpHelpCancelTimer.isRunning()) jumpHelpTimer.Set(jumpHelpTime);
	}
	void UpdateDoubleJump() {
		if (!doubleJumpListen) return;
		if (bodyCollision && bodyCollision->justLanded() && !bodyCollision->enemyCollision) {
			doubleJumpAttempt = 0;
			doubleJumpListen = false;
			return;
		}
		if (inputEnabled && jumpEnabled && JumpButton() && !jumpButtonBefore && ++doubleJumpAttempt >= doubleJumpAttempts &&
			MakeDoubleJump()) {
			doubleJumpAttempt = 0;
			doubleJumpListen = false;
		}
	}
	void FixedUpdate() override {
		float dt = fdt(this);
		jumpHelpTimer.step(dt);
		jumpHelpCancelTimer.step(dt);
		jumpCancelTimer.step(dt);
		UpdateDoubleJump();
		UpdateJumpHelp();
		if (!jumpEnabled) jumpHelpTimer.Stop();
		if (inputEnabled && jumpEnabled && JumpButton()) {
			bool can = (jumpHelpEnabled && jumpHelpTimer.isRunning()) || JumpCollision();
			if (can && MakeJump()) {
				jumpHelpTimer.Stop();
				jumpHelpCancelTimer.Set(jumpHelpCancelTime);
				doubleJumpAttempt = 0;
				doubleJumpListen = true;
			}
		}
		jumpButtonBefore = inputEnabled && jumpEnabled && JumpButton();
		jumpEnabled = jumpHelpEnabled = true;
	}
	void OnTriggerStay2D(Collider2D *o) override {
		if (Tag::Is(o->go, "PlayerJumpDisabler")) jumpEnabled = false;
		if (Tag::Is(o->go, "PlayerJumpHelpDisabler")) jumpHelpEnabled = false;
	}
};

// ------------------------------------------------------------------ BodyFrictionEffect / BodyAngularDragEffect
// off the ground and against something: no friction (it slides down walls), and a little angular drag when spun fast
class BodyFrictionEffect : public Behaviour {
public:
	Rigidbody2D *body = nullptr;
	BodyCollision *bc = nullptr;
	bool effect = false;
	float defaultFriction = 0.4f;
	void Awake() override {
		body = go->rb;
		bc = go->get<BodyCollision>();
		if (body && body->friction >= 0) defaultFriction = body->friction;
	}
	void FixedUpdate() override {
		if (!body || !bc) return;
		bool want = !bc->landed && bc->anyCollision;
		if (want != effect) {
			effect = want;
			scene()->set_friction(body, want ? 0.0f : defaultFriction);
		}
	}
};

class BodyAngularDragEffect : public Behaviour {
public:
	float effectAngularDrag = 0.5f, defaultAngularDrag = 0;
	Rigidbody2D *body = nullptr;
	BodyCollision *bc = nullptr;
	BodyMove *bm = nullptr;
	void Awake() override {
		body = go->rb;
		bc = go->get<BodyCollision>();
		bm = go->get<BodyMove>();
		if (body) defaultAngularDrag = body->angularDrag;
	}
	void FixedUpdate() override {
		if (!body || !body->body || !bc) return;
		bool fast = bm && fabsf(body->angular_velocity()) > bm->rotationMaxVelocityRad * 57.29578f;
		body->body->SetAngularDamping(!bc->landed && bc->anyCollision && fast ? effectAngularDrag : defaultAngularDrag);
	}
};

// ------------------------------------------------------------------ PlayerBall
class PlayerBall : public Behaviour {
public:
	Fsm *fsm = nullptr, *aliveFsm = nullptr;
	SpriteRenderer *sprite = nullptr;
	SpriteAnim *spriteAnim = nullptr;
	Rigidbody2D *body = nullptr;
	BodyCollision *bodyCollision = nullptr;
	PlayerMove *playerMove = nullptr;
	PlayerJump *playerJump = nullptr;
	CharacterHealth *characterHealth = nullptr;
	const Clip *blink = nullptr, *sad = nullptr, *sadFinish = nullptr, *hurt = nullptr, *smile = nullptr, *swim = nullptr,
		*fall = nullptr, *afraid = nullptr, *boom = nullptr, *electro = nullptr;
	bool IsSad = false, alive = false, dead = false;
	std::string waitAnim; // the FSM event to send when the playing clip ends
	Fsm *waitFsm = nullptr;
	float stateTime = 0, fade = -1;
	std::string state;

	void Awake() override {
		fsm = dynamic_cast<Fsm *>(field_comp("fsm"));
		aliveFsm = dynamic_cast<Fsm *>(field_comp("aliveFsm"));
		sprite = go->get<SpriteRenderer>();
		spriteAnim = go->get<SpriteAnim>();
		body = go->rb;
		bodyCollision = go->get<BodyCollision>();
		playerMove = go->get<PlayerMove>();
		playerJump = go->get<PlayerJump>();
		characterHealth = go->get<CharacterHealth>();
		const Json &art = named_data("PlayerArtData/Player"), &skin = named_data("PlayerSkinData/Player_01");
		Scene *s = scene();
		blink = s->clip(skin["blinkAnimation"]);
		sad = s->clip(skin["sadAnimation"]);
		sadFinish = s->clip(skin["sadFinishAnimation"]);
		hurt = s->clip(skin["hurtAnimation"]);
		smile = s->clip(skin["smileAnimation"]);
		swim = s->clip(skin["swimAnimation"]);
		fall = s->clip(skin["fallAnimation"]);
		afraid = s->clip(skin["afraidAnimation"]);
		boom = s->clip(art["boomAnimation"]);
		electro = s->clip(art["electroAnimation"]);
		game().player = go;
	}
	void OnDestroy() override {
		if (game().player == go) game().player = nullptr;
	}
	void EnableInput(bool v) {
		if (playerMove) playerMove->inputEnabled = v;
		if (playerJump) playerJump->inputEnabled = v;
	}
	void play(const Clip *c, Fsm *f = nullptr, const char *done = nullptr) {
		if (spriteAnim && c) spriteAnim->Play(c);
		waitFsm = f;
		waitAnim = done ? done : "";
	}
	void Update() override {
		if (waitFsm && spriteAnim && spriteAnim->finished()) {
			Fsm *f = waitFsm;
			waitFsm = nullptr;
			f->SendEvent(waitAnim);
		}
		if (fade >= 0 && sprite) {
			fade += scene()->dt;
			sprite->color[3] = std::max(0.0f, 1 - fade / 0.5f);
		}
	}
	void FixedUpdate() override { stateTime += fdt(this); }
	// what the FSMs and others call
	bool IsAliveState() const { return fsm && fsm->ActiveStateName() == "Alive"; }
	bool IsStarAllowed() const { return IsAliveState(); }
	bool IsSwimAllowed() const { return IsAliveState(); }
	bool IsFallAllowed() const { return IsAliveState(); }
	void ApplySwim() {
		if (fsm) fsm->SendEvent("Swim");
	}
	void ApplyFall() {
		if (fsm) fsm->SendEvent("Fall");
	}
	void ManuallyKill() {
		if (IsAliveState() && fsm) fsm->SendEvent("Fall");
	}
	void Kill(float delay) {
		if (dead) return;
		dead = true;
		Game &g = game();
		g.failed = true;
		g.failDelay = delay;
	}
	void enter(const std::string &st) {
		state = st;
		stateTime = 0;
	}
	bool Call(const std::string &m) override {
		Game &g = game();
		if (m == "StartState") {
			enter(m);
			if (fsm) fsm->SendEvent("Alive");
		} else if (m == "AliveState") {
			enter(m);
			alive = true;
			EnableInput(true);
		} else if (m == "AliveStateUpdate") {
		} else if (m == "AliveStateFinished") {
			alive = false;
			EnableInput(false);
		} else if (m == "BlinkState") {
			play(blink);
		} else if (m == "BlinkStateUpdate") {
		} else if (m == "SadState") {
			IsSad = true;
			g.sad = true;
			play(sad);
		} else if (m == "SadCheckState") {
			if (aliveFsm) aliveFsm->SendEvent(IsSad ? "SadTrue" : "SadFalse");
		} else if (m == "SadFinishState") {
			play(sadFinish);
		} else if (m == "HurtState") {
			play(hurt, aliveFsm, "HurtFinished");
		} else if (m == "SmileState") {
			play(smile, aliveFsm, "SmileFinished");
		} else if (m == "AfraidCheckState") {
			if (aliveFsm) aliveFsm->SendEvent("AfraidFalse");
		} else if (m == "AfraidState") {
			play(afraid);
		} else if (m == "AfraidStateUpdate") {
		} else if (m == "FallEffectState") {
			play(fall);
		} else if (m == "SwimState") {
			enter(m);
			play(swim);
			scene()->play_sound("pl_drown");
			Kill(1.6f);
		} else if (m == "SwimStateUpdate") {
			if (stateTime > 1.0f && fsm) fsm->SendEvent("FadeOut");
		} else if (m == "FallState") {
			enter(m);
			play(fall);
			scene()->play_sound("pl_fall");
			Kill(1.2f);
		} else if (m == "FallStateUpdate") {
		} else if (m == "BoomState") {
			enter(m);
			if (body) body->set_simulated(false);
			play(boom);
			scene()->play_sound("box_boom");
			Kill(1.5f);
		} else if (m == "ElectroState") {
			enter(m);
			if (body) body->set_simulated(false);
			play(electro);
			Kill(1.5f);
		} else if (m == "PassState") {
			enter(m);
			EnableInput(false);
		} else if (m == "FadeOutState") {
			fade = 0;
		} else if (m == "FitState" || m == "PassFitState" || m == "TeleportFinishState") {
			if (fsm) fsm->SendEvent("FitFinished");
		} else if (m == "TeleportStartState") {
			if (fsm) fsm->SendEvent("TeleportStartFinished");
		} else if (m == "OnCharacterDamaged") {
			if (characterHealth && characterHealth->health > 0) {
				scene()->play_sound("pl_damage");
				if (aliveFsm) aliveFsm->SendEvent("Hurt");
			}
		} else if (m == "OnCharacterKilled") {
			scene()->play_sound("pl_damage");
			if (fsm) fsm->SendEvent("Boom");
		} else if (m == "OnPlayerSadEvent") {
			if (aliveFsm && !IsSad) aliveFsm->SendEvent("Sad");
		} else if (m == "OnPlayerSmileEvent") {
			if (aliveFsm && !IsSad) aliveFsm->SendEvent("Smile");
		} else
			return false;
		return true;
	}
};

PlayerBall *player_ball(GameObject *g) { return g ? g->get<PlayerBall>() : nullptr; }

void player_send(const char *method) {
	if (PlayerBall *p = player_ball(game().player)) p->Call(method);
}

// ------------------------------------------------------------------ PlayerStar, CharacterSwim, CharacterFall
class PlayerStar : public Behaviour {
public:
	void OnTriggerEnter2D(Collider2D *o) override {
		PlayerBall *p = go->get<PlayerBall>();
		if (!p || !p->IsStarAllowed() || !Tag::Is(o->go, "Star")) return;
		for (GameObject *g = o->go; g; g = g->parent)
			if (Behaviour *s = g->behaviour("Star")) {
				s->Call("TakeStar");
				return;
			}
	}
};

class CharacterSwim : public Behaviour {
public:
	void OnTriggerStay2D(Collider2D *o) override {
		if (!Tag::Is(o->go, "Water")) return;
		PlayerBall *p = go->get<PlayerBall>();
		bool allowed = p ? p->IsSwimAllowed() : true;
		if (!allowed) return;
		// under the water's middle
		if (!(go->position().y < o->go->position().y)) return;
		if (p) p->ApplySwim();
		else go->SendMessage("ApplySwim");
	}
};

class CharacterFall : public Behaviour {
public:
	void OnTriggerStay2D(Collider2D *o) override {
		if (!Tag::Is(o->go, "Fall") && !Tag::Is(o->go, "FallUp")) return;
		PlayerBall *p = go->get<PlayerBall>();
		if (p) {
			if (p->IsFallAllowed()) p->ApplyFall();
		} else
			go->SendMessage("ApplyFall");
	}
};

// ------------------------------------------------------------------ PlayerBalls
class PlayerBalls : public Behaviour {
public:
	void Start() override {
		Scene *s = scene();
		Vec2 pos;
		float angVel = 0;
		Game &g = game();
		bool placed = false;
		if (g.checkpoint > 0) {
			// the checkpoint's own player point
			for (auto &o : s->objs) {
				Behaviour *cp = o->behaviour("CheckpointFlag");
				if (!cp) cp = o->behaviour("CheckpointManual");
				if (cp && cp->field("index").i() == g.checkpoint) {
					GameObject *pp = cp->field_go("playerPoints");
					GameObject *p0 = pp ? first_point(pp) : nullptr;
					pos = p0 ? p0->position() : o->position();
					placed = true;
					break;
				}
			}
		}
		if (!placed) {
			GameObject *sp = nullptr;
			for (auto &o : s->objs)
				if (o->behaviour("StartPoint")) sp = o.get();
			if (sp) {
				Behaviour *b = sp->behaviour("StartPoint");
				GameObject *pp = b->field_go("playerPoints");
				GameObject *p0 = pp ? first_point(pp) : nullptr;
				pos = p0 ? p0->position() : sp->position();
				angVel = -b->field("startRotation").f() * 286.47891f;
			}
		}
		GameObject *p = s->instantiate_named("PlayerSkin1", pos, 0);
		if (p && p->rb) p->rb->set_angular_velocity(angVel);
		g.cameraTarget = g.camera = pos;
	}
	static GameObject *first_point(GameObject *pp) {
		Behaviour *b = pp->behaviour("PlayerPoints");
		if (!b) return nullptr;
		const Json &l = b->field("playerPoints");
		return l.size() ? pp->scene->ref_go(l[(size_t)0], pp->base) : nullptr;
	}
};

Behaviour *make_player_behaviour(const std::string &c) {
	if (c == "SpriteAnim") return new SpriteAnim;
	if (c == "CharacterHealth") return new CharacterHealth;
	if (c == "PlayerMove") return new PlayerMove;
	if (c == "PlayerJump") return new PlayerJump;
	if (c == "BodyFrictionEffect") return new BodyFrictionEffect;
	if (c == "BodyAngularDragEffect") return new BodyAngularDragEffect;
	if (c == "PlayerBall") return new PlayerBall;
	if (c == "PlayerStar") return new PlayerStar;
	if (c == "CharacterSwim") return new CharacterSwim;
	if (c == "CharacterFall") return new CharacterFall;
	if (c == "PlayerBalls") return new PlayerBalls;
	return nullptr;
}

} // namespace rb4
