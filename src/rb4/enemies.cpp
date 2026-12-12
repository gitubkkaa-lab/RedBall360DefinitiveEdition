// The black boxes: how they and the ball hurt each other (CharacterKick: jumped on, a box loses a life; touched
// otherwise, the ball does), crushing, the boxes' patrols (EnemyMove), and the boxes themselves: RollBox, TaranBox
// (charges when it sees the ball) and the volume's boss (BossBox1, its fight simplified to rolling and hopping).
#include "behaviours.h"
#include "game_state.h"
#include <cmath>

namespace rb4 {

void player_send(const char *method);

static float fdt(const Component *c) { return c->scene()->dt * c->scene()->timeScale; }
static Fsm *fsm_of(Behaviour *b, const char *f) { return b ? dynamic_cast<Fsm *>(b->field_comp(f)) : nullptr; }

// ------------------------------------------------------------------ CharacterKick
class CharacterKick : public Behaviour {
public:
	static constexpr float kPlayerCooldown = 1.0f, kEnemyCooldown = 0.3f;
	bool isPlayer = false, isEnemy = false;
	Timer cooldown;
	CharacterHealth *health = nullptr;
	void Awake() override {
		isPlayer = Tag::IsPlayer(go);
		isEnemy = Tag::IsEnemy(go);
		health = go->get<CharacterHealth>();
	}
	void FixedUpdate() override { cooldown.step(fdt(this)); }
	bool alive() const { return health && !health->killed && health->health > 0; }
	// the enemy's side does the judging
	void OnCollisionEnter2D(Collision2D &c) override { judge(c); }
	void OnCollisionStay2D(Collision2D &c) override { judge(c); }
	void judge(Collision2D &c) {
		if (!isEnemy || !c.gameObject || !Tag::IsPlayer(c.gameObject) || c.contacts.empty()) return;
		CharacterKick *pk = c.gameObject->get<CharacterKick>();
		Behaviour *pb = c.gameObject->behaviour("PlayerBall");
		Fsm *pf = fsm_of(pb, "fsm");
		if (!pk || !alive() || !pk->alive() || (pf && pf->ActiveStateName() != "Alive")) return;
		if (cooldown.isRunning() || pk->cooldown.isRunning()) return;
		Behaviour *me = enemy_script();
		if (me && !me->Call("IsKickAllowed")) return;
		Rigidbody2D *prb = c.gameObject->rb;
		// the contact's normal points from the ball to this box: the ball is on top when it points down
		Vec2 n = c.contacts[0].normal;
		float dir = c.gameObject->position().x < go->position().x ? -1.0f : 1.0f; // where the ball goes
		bool fromAbove = n.y < -0.6f && c.gameObject->position().y > go->position().y;
		if (fromAbove && !(me && me->Call("IsTopProtected"))) {
			// stomped: the box loses a life, the ball bounces off it
			if (prb) prb->set_velocity(Vec2(prb->velocity().x, 8.5f));
			cooldown.Set(kEnemyCooldown);
			pk->cooldown.Set(kEnemyCooldown);
			if (health) health->Damage(1);
		} else {
			// the box hits the ball: a heart less, and it's thrown back
			if (prb) prb->set_velocity(Vec2(dir * 6.5f, 5.5f));
			pk->cooldown.Set(kPlayerCooldown);
			cooldown.Set(kEnemyCooldown);
			if (me) me->Call("OnKickedPlayer");
			if (pk->health) pk->health->Damage(1);
		}
	}
	Behaviour *enemy_script() const {
		for (auto &cp : go->comps) {
			Behaviour *b = dynamic_cast<Behaviour *>(cp.get());
			if (b && (b->cls == "RollBox" || b->cls == "TaranBox" || b->cls == "BossBox1")) return b;
		}
		return nullptr;
	}
};

// ------------------------------------------------------------------ CharacterCrush
// squeezed hard between two things: the ball dies, a box breaks
class CharacterCrush : public Behaviour {
public:
	bool crushEnabled = true, done = false;
	float crushImpulse = 15;
	BodyCollision *bc = nullptr;
	void Awake() override {
		crushEnabled = field("crushEnabled").b(true);
		crushImpulse = field("crushImpulse").f(15);
		bc = go->get<BodyCollision>();
	}
	void FixedUpdate() override {
		if (done || !crushEnabled || !bc) return;
		if (!bc->crushCollision() || bc->crushImpulse <= crushImpulse) return;
		done = true;
		if (Tag::IsPlayer(go)) {
			Behaviour *pb = go->behaviour("PlayerBall");
			if (Fsm *f = fsm_of(pb, "fsm"))
				if (f->ActiveStateName() == "Alive") f->SendEvent("Boom");
		} else if (CharacterHealth *h = go->get<CharacterHealth>())
			h->Damage(h->health);
	}
};

// ------------------------------------------------------------------ EnemyMove
class EnemyMove : public Behaviour {
public:
	static constexpr float kChangeDirectionCooldown = 0.5f;
	int moveAxis = 0, direction = 0;
	float left = 0, right = 0;
	BodyMove *bodyMove = nullptr;
	BodyCollision *bc = nullptr;
	Timer changeCooldown;
	void Awake() override {
		moveAxis = field("moveAxis").i();
		left = field("leftMoveLimit").f();
		right = field("rightMoveLimit").f();
		bodyMove = go->get<BodyMove>();
		bc = go->get<BodyCollision>();
	}
	bool NoLimits() const { return left == 0 && right == 0; }
	void Move(int d) {
		if (!changeCooldown.isRunning()) direction = d;
	}
	void StopMove() { direction = 0; }
	bool LimitReached() const {
		if (NoLimits() || !go->rb) return false;
		float x = go->rb->position().x;
		return (direction > 0 && x > right) || (direction < 0 && x < left);
	}
	bool StopCollision() const {
		if (!bc) return false;
		// a wall ahead (not the ball: that one gets pushed)
		return (direction > 0 && bc->rightCollision && !bc->rightPlayerCollision) ||
			   (direction < 0 && bc->leftCollision && !bc->leftPlayerCollision);
	}
	void FixedUpdate() override {
		changeCooldown.step(fdt(this));
		if (direction == 0) return;
		if (bodyMove) bodyMove->Move((float)direction);
		if ((StopCollision() || LimitReached()) && !changeCooldown.isRunning()) {
			direction = -direction;
			changeCooldown.Set(kChangeDirectionCooldown);
			go->SendMessage("OnEnemyMoveChangeDirection");
		}
	}
};

// ------------------------------------------------------------------ EnemyVision
// sees the ball: near enough, about its height, ahead of it, nothing between
class EnemyVision : public Behaviour {
public:
	float heightOffset = 1.2f, distance = 9, height = 2.5f;
	bool byDirection = true, byRay = true;
	void Awake() override {
		heightOffset = field("visionHeightOffset").f(1.2f);
		byDirection = field("isVisibleByMovingDirectrionRequired").b(true);
		byRay = field("isVisibleByRayRequired").b(true);
	}
	bool Sees(int facing) const {
		GameObject *p = game().player;
		if (!p || p->destroyed) return false;
		Vec2 a = go->position(), b = p->position();
		float dx = b.x - a.x;
		if (fabsf(dx) > distance || fabsf(b.y - a.y) > height) return false;
		if (byDirection && facing != 0 && dx * facing < 0) return false;
		if (byRay) {
			Scene::RayHit hit;
			Vec2 from(a.x, a.y + heightOffset * 0.25f), to = b - from;
			float d = to.len();
			if (d > 0.01f && scene()->raycast(from, to * (1 / d), d, hit)) {
				GameObject *h = hit.collider ? (hit.collider->attached ? hit.collider->attached->go : hit.collider->go) : nullptr;
				if (h && h != go && h != p && !Tag::IsEnemy(h)) return false;
			}
		}
		return true;
	}
};

// ------------------------------------------------------------------ the boxes' common part
class EnemyBox : public Behaviour {
public:
	Fsm *fsm = nullptr, *aliveFsm = nullptr;
	SpriteAnim *anim = nullptr;
	EnemyMove *move = nullptr;
	Rigidbody2D *body = nullptr;
	bool dying = false;
	float dieTime = 0;
	void awake_common() {
		fsm = fsm_of(this, "fsm");
		aliveFsm = fsm_of(this, "aliveFsm");
		anim = go->get<SpriteAnim>();
		move = go->get<EnemyMove>();
		body = go->rb;
	}
	void play(const Json &art, const char *k) {
		if (anim)
			if (const Clip *c = scene()->clip(art[k])) anim->Play(c);
	}
	void die(float after) {
		dying = true;
		dieTime = after;
		if (move) move->StopMove();
	}
	void Update() override {
		if (!dying) return;
		dieTime -= scene()->dt;
		if (dieTime <= 0) {
			dying = false;
			scene()->destroy(go);
		}
	}
	// what all the boxes answer the same
	bool common_call(const std::string &m, const Json &art, const char *swimClip, const char *boomClip) {
		if (m == "OnCharacterKilled") {
			if (fsm) fsm->SendEvent("Boom");
		} else if (m == "ApplySwim") {
			if (fsm && fsm->ActiveStateName() == "Alive") fsm->SendEvent("Swim");
		} else if (m == "ApplyFall") {
			if (fsm && fsm->ActiveStateName() == "Alive") fsm->SendEvent("Fall");
		} else if (m == "AliveState") {
		} else if (m == "AliveStateFinished") {
			if (move) move->StopMove();
			if (aliveFsm) aliveFsm->enabled = false;
		} else if (m == "BoomState") {
			play(art, boomClip);
			scene()->play_sound("box_boom");
			if (body) body->set_simulated(false);
			on_object_score(go);
			die(0.6f);
		} else if (m == "SwimState") {
			play(art, swimClip);
			scene()->play_sound("box_drown");
			die(1.5f);
		} else if (m == "FallState") {
			scene()->play_sound("box_fall");
			die(1.0f);
		} else if (m == "IsKickAllowed") {
			return fsm && fsm->ActiveStateName() == "Alive";
		} else
			return false;
		return true;
	}
};

// ------------------------------------------------------------------ RollBox
class RollBox : public EnemyBox {
public:
	const Json *art = nullptr;
	EnemyVision *vision = nullptr;
	bool looking = false;
	void Awake() override {
		awake_common();
		art = &scene()->asset(field("rollBoxArt"))["f"];
		vision = go->get<EnemyVision>();
	}
	void FixedUpdate() override {
		if (!looking || !aliveFsm) return;
		// it waits for the ball, then rolls at it
		GameObject *p = game().player;
		if (p && !p->destroyed && (vision ? vision->Sees(0) : fabsf(p->position().x - go->position().x) < 8)) {
			looking = false;
			if (move) move->moveAxis = p->position().x < go->position().x ? -1 : 1;
			aliveFsm->SendEvent("Move");
		}
	}
	bool Call(const std::string &m) override {
		if (m == "StartState") {
			if (aliveFsm) aliveFsm->SendEvent(move && move->moveAxis != 0 ? "Move" : "Look");
		} else if (m == "LookState") {
			looking = true;
			play(*art, "lookAnimation");
		} else if (m == "MoveState") {
			play(*art, "moveAnimation");
			if (move) move->Move(move->moveAxis ? move->moveAxis : 1);
			scene()->play_sound("box_grrr", 0.6f);
		} else if (m == "IsTopProtected") {
			return false;
		} else
			return common_call(m, *art, "swimAnimation", "boomAnimation");
		return true;
	}
};

// ------------------------------------------------------------------ TaranBox
// patrols; seeing the ball it gets angry and charges, helmeted (jumping on it while it charges does nothing)
class TaranBox : public EnemyBox {
public:
	const Json *art = nullptr, *moveData = nullptr, *angryData = nullptr;
	EnemyVision *vision = nullptr;
	BodyMove *bodyMove = nullptr;
	CharacterHealth *health = nullptr;
	float angryTime = 0;
	bool angry = false, rolling = false;
	void Awake() override {
		awake_common();
		art = &scene()->asset(field("taranBoxArt"))["f"];
		moveData = &scene()->asset(field("taranBoxMove"))["f"];
		angryData = &scene()->asset(field("taranBoxAngryMove"))["f"];
		vision = go->get<EnemyVision>();
		bodyMove = go->get<BodyMove>();
		health = go->get<CharacterHealth>();
	}
	void set_angry(bool a) {
		angry = a;
		if (bodyMove) bodyMove->SetData(a ? angryData : moveData);
		play(*art, a ? "taranAngryAnimation" : (rolling ? "rollMoveAnimation" : "taranMoveAnimation"));
	}
	void FixedUpdate() override {
		if (rolling || !aliveFsm || !aliveFsm->enabled) return;
		int facing = move ? move->direction : 0;
		if (!angry) {
			if (vision && vision->Sees(facing)) {
				GameObject *p = game().player;
				if (move && p) move->direction = p->position().x < go->position().x ? -1 : 1;
				scene()->play_sound("box_grrr");
				aliveFsm->SendEvent("TaranAngry");
			}
		} else if ((angryTime -= fdt(this)) <= 0)
			aliveFsm->SendEvent("TaranMove");
	}
	bool Call(const std::string &m) override {
		if (m == "TaranMoveState") {
			set_angry(false);
			if (move) move->Move(move->direction ? move->direction : (move->moveAxis ? move->moveAxis : 1));
		} else if (m == "TaranMoveUpdate") {
		} else if (m == "TaranAngryState") {
			angryTime = 2.5f;
			set_angry(true);
		} else if (m == "RollMoveState") {
			rolling = true;
			set_angry(false);
			play(*art, "rollMoveAnimation");
		} else if (m == "OnCharacterDamaged") {
			// its helmet comes off: from then on it's a box that rolls
			if (health && health->health > 0 && aliveFsm && !rolling) {
				scene()->play_sound("box_helmet");
				aliveFsm->SendEvent("RollMove");
			}
		} else if (m == "IsTopProtected") {
			return angry;
		} else
			return common_call(m, *art, rolling ? "rollSwimAnimation" : "taranSwimAnimation",
				rolling ? "rollBoomAnimation" : "taranBoomAnimation");
		return true;
	}
};

// ------------------------------------------------------------------ the boss (Volume 1)
// It rolls from side to side, tires at each end (then it can be jumped on), angrier with each life lost, and
// hops when it has few left. Its six lives gone, the level is won.
class BossBox1 : public EnemyBox {
public:
	const Json *art = nullptr;
	CharacterHealth *health = nullptr;
	BodyJump *jump = nullptr;
	BodyCollision *bc = nullptr;
	enum Phase { STAY, ROLL, TIRED, HURT, DEAD } phase = STAY;
	float t = 0;
	bool started = false;
	void Awake() override {
		awake_common();
		art = &scene()->asset(field("bossBoxArt"))["f"];
		health = go->get<CharacterHealth>();
		jump = go->get<BodyJump>();
		bc = go->get<BodyCollision>();
		game().boss = go;
	}
	void OnDestroy() override {
		if (game().boss == go) game().boss = nullptr;
	}
	void Start() override { set(STAY, 2.0f); }
	void set(Phase p, float time) {
		phase = p;
		t = time;
		switch (p) {
		case STAY: play(*art, "stayAnimation"); break;
		case ROLL:
			play(*art, "angryMoveAnimation");
			scene()->play_sound("boss_grrr");
			if (move) {
				GameObject *pl = game().player;
				move->changeCooldown.Stop();
				move->Move(pl && pl->position().x < go->position().x ? -1 : 1);
			}
			break;
		case TIRED:
			if (move) move->StopMove();
			play(*art, "tiredAnimation");
			scene()->play_sound("boss_tired");
			break;
		case HURT: play(*art, "hurtAnimation"); break;
		case DEAD: break;
		}
	}
	void FixedUpdate() override {
		if (phase == DEAD) return;
		float dt = fdt(this);
		t -= dt;
		switch (phase) {
		case STAY:
			if (t <= 0) set(ROLL, 0);
			break;
		case ROLL: {
			// hops along the way when it's down to its last lives
			if (health && health->health <= 2 && jump && bc && bc->landed && t <= 0) {
				if (jump->Jump()) scene()->play_sound("boss_jump");
				t = 1.2f;
			}
			if (move && move->LimitReached()) set(TIRED, 2.2f - 0.25f * (6 - (health ? health->health : 6)));
			break;
		}
		case TIRED:
			if (t <= 0) set(ROLL, 0.6f);
			break;
		case HURT:
			if (t <= 0) set(ROLL, 0.6f);
			break;
		default: break;
		}
	}
	bool Call(const std::string &m) override {
		if (m == "IsTopProtected") return phase == ROLL || phase == HURT || phase == STAY;
		if (m == "IsKickAllowed") return phase != DEAD;
		if (m == "OnCharacterDamaged") {
			if (health && health->health > 0) {
				scene()->play_sound("boss_damage");
				set(HURT, 1.0f);
			}
			return true;
		}
		if (m == "OnCharacterKilled") {
			phase = DEAD;
			if (move) move->StopMove();
			play(*art, "boomAnimation");
			scene()->play_sound("box_boom");
			game().bossDefeated = true;
			die(1.0f);
			return true;
		}
		return common_call(m, *art, "hurtAnimation", "boomAnimation");
	}
};

// the boss's level: won when the boss is
class BossLevel1 : public Behaviour {
public:
	float delay = -1;
	void Update() override {
		Game &g = game();
		if (g.bossDefeated && delay < 0) delay = 2.0f;
		if (delay > 0 && (delay -= scene()->dt) <= 0) {
			scene()->play_sound("new_level");
			g.passed = true;
			g.passDelay = 1.0f;
		}
	}
};

Behaviour *make_enemy_behaviour(const std::string &c) {
	if (c == "CharacterKick") return new CharacterKick;
	if (c == "CharacterCrush") return new CharacterCrush;
	if (c == "EnemyMove") return new EnemyMove;
	if (c == "EnemyVision") return new EnemyVision;
	if (c == "RollBox") return new RollBox;
	if (c == "TaranBox") return new TaranBox;
	if (c == "BossBox1") return new BossBox1;
	if (c == "BossLevel1") return new BossLevel1;
	return nullptr;
}

} // namespace rb4
