// Red Ball 4's levels as Unity has them: GameObjects in a hierarchy, their components (sprite renderers,
// Rigidbody2Ds, Collider2Ds, joints, effectors, audio sources) and the game's own scripts (Behaviour), on Box2D 2.4
// (Unity's 2D physics is Box2D; namespace b24). Read from data/rb4/levelN/level.json (tools/rb4/convert.py).
// Units are Unity's: metres, y up, angles in degrees on transforms.
#pragma once
#include "json.h"
#include "../engine/library.h"
#include "../../third_party/box2d24/include/box2d/box2d.h"
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace rb4 {

using b24::b2Vec2;
class Scene;
class GameObject;
class Behaviour;
struct Rigidbody2D;
struct Collider2D;

struct Vec2 {
	float x = 0, y = 0;
	Vec2() {}
	Vec2(float x_, float y_) : x(x_), y(y_) {}
	Vec2(const b2Vec2 &v) : x(v.x), y(v.y) {}
	operator b2Vec2() const { return b2Vec2(x, y); }
	Vec2 operator+(const Vec2 &o) const { return Vec2(x + o.x, y + o.y); }
	Vec2 operator-(const Vec2 &o) const { return Vec2(x - o.x, y - o.y); }
	Vec2 operator*(float k) const { return Vec2(x * k, y * k); }
	Vec2 operator-() const { return Vec2(-x, -y); }
	float len() const;
	Vec2 norm() const;
	static float dot(const Vec2 &a, const Vec2 &b) { return a.x * b.x + a.y * b.y; }
	static float dist(const Vec2 &a, const Vec2 &b) { return (a - b).len(); }
	static float angle(const Vec2 &a, const Vec2 &b); // degrees between, 0..180 (Vector2.Angle)
	static float signed_angle(const Vec2 &a, const Vec2 &b);
};

// 2x3 affine: x' = a*x + c*y + tx, y' = b*x + d*y + ty (Unity's y up)
struct Affine {
	float a = 1, b = 0, c = 0, d = 1, tx = 0, ty = 0;
	Affine operator*(const Affine &o) const;
	Vec2 apply(const Vec2 &p) const { return Vec2(a * p.x + c * p.y + tx, b * p.x + d * p.y + ty); }
	Vec2 dir(const Vec2 &p) const { return Vec2(a * p.x + c * p.y, b * p.x + d * p.y); }
	Affine inverse() const;
	static Affine trs(float x, float y, float deg, float sx, float sy);
};

// An AnimationClip of sprite frames (SpriteAnim plays them)
struct Clip {
	std::string name;
	std::vector<int> frames;          // symbols
	std::vector<std::pair<float, int>> keys; // when each frame starts (seconds, symbol)
	float length = 0;
	bool loop = false;
	int sym_at(float t) const;        // the frame shown t seconds in (looped or held at the end)
};

struct Component {
	GameObject *go = nullptr;
	std::string type;      // "SR", "RB", "Circle", "Hinge", "MB:<class>", ...
	const Json *j = nullptr;
	bool enabled = true;
	virtual ~Component() {}
	bool active_and_enabled() const;
	Scene *scene() const;
	template <class T> T *get() const;
};

struct SpriteRenderer : Component {
	Library *lib = nullptr;
	int sym = 0;
	float color[4] = {1, 1, 1, 1};
	bool flipX = false, flipY = false;
	int layer = 0, order = 0;
};

struct Rigidbody2D : Component {
	b24::b2Body *body = nullptr;
	int bodyType = 0;          // 0 dynamic, 1 kinematic, 2 static
	bool simulated = true, autoMass = true;
	float mass = 1, gravityScale = 1, linearDrag = 0, angularDrag = 0;
	int constraints = 0;       // 1 freeze x, 2 freeze y, 4 freeze rotation
	float friction = -1, bounciness = -1; // its material (-1: none)
	Vec2 velocity() const;
	void set_velocity(const Vec2 &v);
	float angular_velocity() const;  // degrees/s, as Unity's
	void set_angular_velocity(float deg);
	Vec2 position() const;
	float rotation() const;          // degrees
	void move_position(const Vec2 &p);
	void move_rotation(float deg);
	void add_force(const Vec2 &f);
	void add_force_at(const Vec2 &f, const Vec2 &p);
	void add_impulse(const Vec2 &i);
	void add_torque(float t);
	float get_mass() const;
	bool is_kinematic() const { return bodyType == 1; }
	void set_body_type(int t);
	void set_simulated(bool s);
	bool sleeping() const;
	void wake();
	void set_gravity_scale(float g);
	// a force/torque Unity applies in the next step: Box2D's are cleared each step as Unity's are
};

struct Collider2D : Component {
	std::vector<b24::b2Fixture *> fixtures;
	Rigidbody2D *attached = nullptr;   // the body it's on (its own or an ancestor's)
	b24::b2Body *staticBody = nullptr; // its own static body when no rigidbody carries it
	bool trigger = false, usedByEffector = false;
	float density = 1;
	float friction = 0.4f, bounciness = 0;
	bool hasMaterial = false;
	Vec2 offset;
	// shapes, in the GameObject's space
	enum Kind { BOX, CIRCLE, POLYGON, EDGE, CAPSULE } kind = BOX;
	Vec2 size;
	float radius = 0, edgeRadius = 0;
	std::vector<std::vector<Vec2>> polys;
	std::vector<Vec2> points;
	bool created = false;
	Vec2 world_center() const;
	bool overlap_point(const Vec2 &p) const;
	float bounds_min_y() const, bounds_max_y() const;
	void bounds(Vec2 &lo, Vec2 &hi) const;
	Rigidbody2D *rigidbody() const { return attached; }
};

struct Joint2D : Component {
	b24::b2Joint *joint = nullptr;
	Rigidbody2D *connected = nullptr;
	bool useMotor = false, useLimits = false;
	float motorSpeed = 0, maxMotorTorque = 0;
};

struct Effector2D : Component {};

struct AudioSource : Component {
	std::string sound;
	float volume = 1, pitch = 1;
	bool loop = false, playOnAwake = false;
	int channel = 0;
	void play();
	void stop();
	bool playing() const;
};

// A contact the scene reports (Collision2D / ContactPoint2D)
struct ContactPoint2D {
	Vec2 point, normal;      // normal: from the other collider to this one, as Unity's
	Collider2D *collider = nullptr, *otherCollider = nullptr;
	Rigidbody2D *rigidbody = nullptr, *otherRigidbody = nullptr;
	float normalImpulse = 0, tangentImpulse = 0;
	Vec2 relativeVelocity;
	bool enabled = true;
};

struct Collision2D {
	Collider2D *collider = nullptr;      // the other one
	Collider2D *otherCollider = nullptr; // this one
	Rigidbody2D *rigidbody = nullptr;
	GameObject *gameObject = nullptr;    // the other's
	Vec2 relativeVelocity;
	std::vector<ContactPoint2D> contacts;
};

// The game's scripts: what Unity calls on a MonoBehaviour. Call() is what PlayMaker's CallMethod and Unity's
// SendMessage/Invoke reach (by method name).
class Behaviour : public Component {
public:
	std::string cls;
	bool awoken = false, started = false;
	virtual void Awake() {}
	virtual void OnEnable() {}
	virtual void OnDisable() {}
	virtual void Start() {}
	virtual void Update() {}
	virtual void FixedUpdate() {}
	virtual void LateUpdate() {}
	virtual void OnDestroy() {}
	virtual void OnTriggerEnter2D(Collider2D *) {}
	virtual void OnTriggerStay2D(Collider2D *) {}
	virtual void OnTriggerExit2D(Collider2D *) {}
	virtual void OnCollisionEnter2D(Collision2D &) {}
	virtual void OnCollisionStay2D(Collision2D &) {}
	virtual void OnCollisionExit2D(Collision2D &) {}
	virtual void OnBecameVisible() {}
	// the port's own: right after a physics step, before its contacts' callbacks (where BodyCollision starts over)
	virtual void AfterStep() {}
	virtual bool Call(const std::string &method) { (void)method; return false; }
	void set_enabled(bool e);
	const Json &field(const char *k) const { return (*j)["f"][k]; }
	GameObject *field_go(const char *k) const;
	Component *field_comp(const char *k) const;
	template <class T> T *field_c(const char *k) const { return dynamic_cast<T *>(field_comp(k)); }
};

// a PlayMakerFSM: states whose actions call the behaviours' methods (CallMethod) or wait (Wait)
class Fsm : public Behaviour {
public:
	std::string name, state, next;
	std::string pendingEvent;
	float waitTimer = -1;
	std::string waitEvent;
	bool entered = false;
	void Start() override;
	void Update() override;
	void FixedUpdate() override;
	void SendEvent(const std::string &ev);
	void SetState(const std::string &s);
	const std::string &ActiveStateName() const { return state; }
	bool Call(const std::string &method) override;
private:
	const Json *stateJ() const;
	void enter();
	void run_every(int updateType);
};

class GameObject {
public:
	int idx = 0;
	int base = 0;              // the index of the first object of the scene or prefab it came from: its refs count from it
	const Json *root = nullptr; // that scene or prefab's json (its assets)
	std::string name, tag;
	int layer = 0;
	bool activeSelf = true, destroyed = false;
	GameObject *parent = nullptr;
	std::vector<GameObject *> children;
	Vec2 lpos;
	float lz = 0, lrot = 0;
	Vec2 lscale{1, 1};
	std::vector<std::unique_ptr<Component>> comps;
	Scene *scene = nullptr;
	Rigidbody2D *rb = nullptr; // its own

	bool activeInHierarchy() const;
	void SetActive(bool on);
	Affine local() const { return Affine::trs(lpos.x, lpos.y, lrot, lscale.x, lscale.y); }
	Affine world() const;
	Vec2 position() const;           // world
	float rotation() const;          // world, degrees
	float z() const;
	Vec2 lossy_scale() const;
	void set_position(const Vec2 &p); // world (moves its body if it has one)
	void set_rotation(float deg);
	void set_local_position(const Vec2 &p);
	void set_local_rotation(float deg);
	void set_local_scale(const Vec2 &s);
	void set_parent(GameObject *p, bool keepWorld = true);
	GameObject *child(const std::string &name) const;
	GameObject *find(const std::string &path) const; // "a/b/c" below it
	template <class T> T *get() const {
		for (auto &c : comps)
			if (auto *t = dynamic_cast<T *>(c.get())) return t;
		return nullptr;
	}
	template <class T> T *get_in_children(bool inactive = false) const {
		if (auto *t = get<T>()) return t;
		for (auto *c : children)
			if (inactive || c->activeSelf)
				if (auto *t = c->get_in_children<T>(inactive)) return t;
		return nullptr;
	}
	template <class T> T *get_in_parent() const {
		for (const GameObject *g = this; g; g = g->parent)
			if (auto *t = g->get<T>()) return t;
		return nullptr;
	}
	template <class T> void get_all(std::vector<T *> &out) const {
		for (auto &c : comps)
			if (auto *t = dynamic_cast<T *>(c.get())) out.push_back(t);
	}
	template <class T> void get_all_in_children(std::vector<T *> &out, bool inactive = false) const {
		get_all(out);
		for (auto *c : children)
			if (inactive || c->activeSelf) c->get_all_in_children(out, inactive);
	}
	Behaviour *behaviour(const std::string &cls) const;
	void SendMessage(const std::string &method);
	void transform_changed(); // bodies follow the transform
};

template <class T> T *Component::get() const { return go->get<T>(); }

// Factory of the game's scripts by class name (behaviours.cpp); null for those the port leaves out
Behaviour *make_behaviour(const std::string &cls);

class Scene : public b24::b2ContactListener, public b24::b2ContactFilter {
public:
	Scene();
	~Scene() override;
	// a level's file, or a prefab inside it; lib: the level's sprites
	bool load(const std::string &dir);
	GameObject *instantiate(const Json &prefab, Library *lib, const Vec2 &pos, float rot, GameObject *parent = nullptr);
	GameObject *instantiate_named(const std::string &prefabName, const Vec2 &pos, float rot = 0);
	void destroy(GameObject *g, float delay = 0);

	void start();                // Awake/OnEnable/Start, as the scene loads
	void fixed_update();         // a physics step (1/60 s), with FixedUpdate and the contacts' callbacks
	void update(float dt);       // Update and LateUpdate, timers
	void render(float camX, float camY, float size) const;

	GameObject *find(const std::string &name) const;
	GameObject *find_with_tag(const std::string &tag) const;
	void find_all_with_tag(const std::string &tag, std::vector<GameObject *> &out) const;
	template <class T> T *find_object() const {
		for (auto &g : objs)
			if (!g->destroyed && g->activeInHierarchy())
				if (auto *t = g->get<T>()) return t;
		return nullptr;
	}
	template <class T> void find_objects(std::vector<T *> &out) const {
		for (auto &g : objs)
			if (!g->destroyed && g->activeInHierarchy()) g->get_all(out);
	}

	// physics queries
	Collider2D *overlap_point(const Vec2 &p, int layerMask = -1, bool triggers = true) const;
	void overlap_circle(const Vec2 &c, float r, std::vector<Collider2D *> &out, int layerMask = -1, bool triggers = true) const;
	struct RayHit {
		Collider2D *collider = nullptr;
		Vec2 point, normal;
		float distance = 0, fraction = 0;
	};
	bool raycast(const Vec2 &from, const Vec2 &dir, float dist, RayHit &hit, int layerMask = -1, bool triggers = false) const;
	void contacts_of(const Collider2D *c, std::vector<ContactPoint2D> &out) const;
	void contacts_of(const Rigidbody2D *r, std::vector<ContactPoint2D> &out) const;
	bool touching(const Collider2D *a, const Collider2D *b) const;
	bool layers_collide(int a, int b) const { return (physics.layers[a & 31] >> (b & 31)) & 1; }

	// sounds by Master Audio group name (the level's sound groups and the game's)
	void play_sound(const std::string &group, float volume = 1);
	// a body's colliders' friction (PhysicsMaterial2D swapped), its touching contacts too
	void set_friction(Rigidbody2D *rb, float f);

	b24::b2World *world = nullptr;
	std::vector<std::unique_ptr<GameObject>> objs;
	std::map<std::string, Clip> clips;     // asset key -> clip
	Json data;
	Library lib;
	static Json &common();         // data/rb4/common: the player and the game's shared data, loaded once
	static Library &common_lib();
	static bool load_common();
	static void release_common();
	std::string dir;
	float time = 0, fixedTime = 0, dt = 1.0f / 60, timeScale = 1;
	int frame = 0;
	struct Physics {
		Vec2 gravity{0, -15};
		int velIt = 8, posIt = 3;
		unsigned layers[32];
	} physics;
	std::map<std::string, std::vector<std::string>> soundGroups; // group -> sounds
	// assets the level points at, by key
	const Json &asset(const Json &ref) const;
	const Json &asset(const std::string &key) const;
	const Clip *clip(const Json &ref);
	Library *lib_of(const Json &root) { return &root == &common() ? &common_lib() : &lib; }
	// a GameObject / component a field points at
	GameObject *ref_go(const Json &ref, int base) const;
	Component *ref_comp(const Json &ref, int base) const;
	std::vector<std::function<void()>> later; // run after the step (destroying, activating)
	struct Timer { float t; std::function<void()> fn; };
	std::vector<Timer> timers;
	void invoke(float delay, std::function<void()> fn) { timers.push_back({time + delay, fn}); }

	// b2ContactListener / b2ContactFilter
	void BeginContact(b24::b2Contact *c) override;
	void EndContact(b24::b2Contact *c) override;
	void PreSolve(b24::b2Contact *c, const b24::b2Manifold *old) override;
	void PostSolve(b24::b2Contact *c, const b24::b2ContactImpulse *imp) override;
	bool ShouldCollide(b24::b2Fixture *a, b24::b2Fixture *b) override;

	void create_physics(GameObject *g);    // its rigidbody, colliders, then joints
	void destroy_physics(GameObject *g);
	void refresh_active(GameObject *g, bool wasActive);
	void sync_transforms();                 // bodies -> transforms after a step
	std::vector<Behaviour *> behaviours() const;

	// (the scene's insides, open to its objects and scripts)
	void build(const Json &gos, Library *lib, std::vector<GameObject *> &made, int &base, GameObject *parent, const Json &root);
	Component *make_component(GameObject *g, const Json &c, Library *lib, const Json &root);
	void create_body(Rigidbody2D *rb);
	void create_collider(Collider2D *c);
	void create_joint(Joint2D *jn);
	void effectors();
	void awake(GameObject *g);
	struct Pair {
		Collider2D *a, *b;
		bool trigger;
		int count;
		bool entered;
	};
	std::map<std::pair<Collider2D *, Collider2D *>, Pair> pairs_;
	std::vector<std::pair<Collider2D *, Collider2D *>> ended_;
	std::vector<Behaviour *> to_start_;
	std::vector<std::pair<GameObject *, float>> destroy_at_;
	std::map<const Json *, int> roots_; // prefab/scene json -> base index of its objects in objs
	int nextBase_ = 0;
	std::vector<GameObject *> made_;
};

// the scene a component belongs to
inline Scene *Component::scene() const { return go->scene; }

// Sorting: what Unity draws first (sorting layer, order in layer, then farther z)
void draw_sprite(Library *lib, int sym, int frame, const Affine &m, const float *rgba, float camX, float camY, float ppu);

} // namespace rb4
