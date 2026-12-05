#include "level.h"
#include "../engine/audio.h"
#include "../engine/platform.h"
#include "../engine/settings.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace rb2 {

static const float kPi = 3.14159265358979f;
static const float kStageW = 550, kStageH = 400;

const double materialParams[11][3] = {{2, 1, 0}, {0, 0.8, 0.1}, {2, 0.7, 0.1}, {0.5, 0.4, 0.2}, {4, 0.5, 0.2},
	{1.5, 0.1, 0.2}, {0, 0.1, 0.1}, {1.5, 0, 0.2}, {3.5, 5, 2}, {3.2, 1.3, 1}, {3.5, 5, 2}};

std::vector<int> Level::starsCollectedNumbers;
bool Level::instructions[5] = {false, false, false, false, false};
int Level::starsCollected = 0, Level::lastCheckNum = 0, Level::diesOnThisLevel = 0;
bool Level::beginFlag = false, Level::fullRunFlag = false, Level::bonusPlaying = false;
ClockDisp clockDisp;
int score = 0;
SoundManager sound;

// ------------------------------------------------------------------------------------------------ SoundManager
static const char *kSoundNames[SND_COUNT] = {"TurnPageFX", "MenuMoveFX", "MenuSelectFX", "NotAvailableFX", "PauseFX", "JumpFX",
	"StarCollectFX", "CheckPointFX", "FlagFX", "WaterInFX", "CreekFX", "DieFX", "WaterStreamFX", "PulleyFX", "CannonFX",
	"FireFX", "ButtonFX", "RemoveFX", "CrownFX", "ChangeFX", "AppearFX"};

void SoundManager::load() {
	for (int i = 0; i < SND_COUNT; i++)
		if (!ids_[i]) ids_[i] = audio::load(std::string("rb2/sounds/") + kSoundNames[i] + ".wav");
}

void SoundManager::unload() {
	StopAll();
	for (int i = 0; i < SND_COUNT; i++) {
		if (ids_[i]) audio::unload(ids_[i]);
		ids_[i] = channels_[i] = 0;
	}
}

static bool looping_fx(int id) { return id == SND_CREEK || id == SND_WATER_STREAM || id == SND_PULLEY || id == SND_FIRE; }

void SoundManager::Play(int id) {
	if (!isSoundFX || id < 0 || id >= SND_COUNT) return;
	if (looping_fx(id)) {
		// one at a time: playing again while it plays does nothing
		if (audio::playing(channels_[id])) return;
		channels_[id] = audio::play(ids_[id], 1, 1);
		return;
	}
	audio::play(ids_[id], 1, 1);
}

void SoundManager::Stop(int id) {
	if (id >= 0 && id < SND_COUNT && channels_[id]) {
		audio::stop(channels_[id]);
		channels_[id] = 0;
	}
}

void SoundManager::StopFX() {
	Stop(SND_CREEK);
	Stop(SND_WATER_STREAM);
	Stop(SND_PULLEY);
	Stop(SND_FIRE);
}

void SoundManager::StopAll() {
	StopLoop();
	StopFX();
}

void SoundManager::PlayLoop(int n) {
	char path[64];
	snprintf(path, sizeof path, "rb2/sounds/Loop%d.wav", n);
	audio::stream_play(path, 0.8f, false);
	loop_on_ = true;
}

void SoundManager::PlayRandomLoop() {
	if (!isMusic) return;
	PlayLoop((int)(4 * frandom() + 1));
}

void SoundManager::StopLoop() {
	audio::stream_stop();
	loop_on_ = false;
}

void SoundManager::Update() {
	// LoopCompliteHandler: the next one, chosen at random
	if (loop_on_ && audio::stream_done()) PlayRandomLoop();
}

// ------------------------------------------------------------------------------------------------ ClockDisp
void ClockDisp::Update() {
	if (!m_pause) ++frames;
	if (m_freeze == 0) text = "Time: " + cvt(frames);
	else --m_freeze;
}

void ClockDisp::reset() {
	frames = 0;
	m_freeze = 0;
	m_pause = true;
	text = "Time: " + cvt(frames);
}

std::string ClockDisp::cvt(int f) {
	if (f <= 0) return "00:00.000";
	const int rate = 30;
	char buf[32];
	int m = f / (60 * rate);
	f %= 60 * rate;
	int s = f / rate;
	f %= rate;
	snprintf(buf, sizeof buf, "%02d:%02d.%03d", m, s, (int)((double)f / rate * 1000 + 0.5) % 1000);
	return buf;
}

// ------------------------------------------------------------------------------------------------ contacts
void BodyContactListener::Add(const b2ContactPoint *p) {
	CustomContactPoint c;
	c.key = p->id.key;
	c.shape1 = p->shape1;
	c.shape2 = p->shape2;
	c.position = p->position;
	c.normal = p->normal;
	contactPoints.push_back(c);
}

void BodyContactListener::Persist(const b2ContactPoint *p) {
	for (auto &c : contactPoints)
		if (c.Equal(p->id.key, p->shape1, p->shape2)) {
			c.position = p->position;
			c.normal = p->normal;
		}
}

void BodyContactListener::Remove(const b2ContactPoint *p) {
	contactPoints.erase(std::remove_if(contactPoints.begin(), contactPoints.end(),
							[&](const CustomContactPoint &c) { return c.Equal(p->id.key, p->shape1, p->shape2); }),
		contactPoints.end());
}

void BodyContactListener::Result(const b2ContactResult *p) {
	for (auto &c : contactPoints)
		if (c.Equal(p->id.key, p->shape1, p->shape2)) c.normalImpulse = p->normalImpulse;
}

void BodyContactListener::RemoveBodiesCommonPoints(b2Body *a, b2Body *b) {
	contactPoints.erase(std::remove_if(contactPoints.begin(), contactPoints.end(),
							[&](const CustomContactPoint &c) {
								b2Body *b1 = c.shape1->GetBody(), *b2 = c.shape2->GetBody();
								return (b1 == a && b2 == b) || (b1 == b && b2 == a);
							}),
		contactPoints.end());
}

void BodyContactListener::RemoveBodyPoints(b2Body *b) {
	contactPoints.erase(std::remove_if(contactPoints.begin(), contactPoints.end(),
							[&](const CustomContactPoint &c) { return c.shape1->GetBody() == b || c.shape2->GetBody() == b; }),
		contactPoints.end());
}

std::vector<CustomContactPoint> BodyContactListener::IsTouching(b2Body *b) const {
	std::vector<CustomContactPoint> r;
	if (!b) return r;
	for (auto &c : contactPoints)
		if (c.shape1->GetBody() == b || c.shape2->GetBody() == b) r.push_back(c);
	return r;
}

bool BodyContactListener::Touch(b2Body *a, b2Body *b) const {
	if (!a || !b) return false;
	for (auto &c : contactPoints) {
		b2Body *b1 = c.shape1->GetBody(), *b2 = c.shape2->GetBody();
		if ((b1 == a && b2 == b) || (b1 == b && b2 == a)) return true;
	}
	return false;
}

bool BodyContactFilter::ShouldCollide(b2Shape *s1, b2Shape *s2) {
	BodyInfo *i1 = (BodyInfo *)s1->GetBody()->GetUserData(), *i2 = (BodyInfo *)s2->GetBody()->GetUserData();
	// a LOST platform while it's gone (bodyParams[6] == false; undefined until its first frame is not false)
	if (i1 && i1->bodyType == BodyType::LOST && i1->bodyParams[6].k == V::BOOL && !i1->bodyParams[6].truthy()) return false;
	if (i2 && i2->bodyType == BodyType::LOST && i2->bodyParams[6].k == V::BOOL && !i2->bodyParams[6].truthy()) return false;
	const b2FilterData &f1 = s1->GetFilterData(), &f2 = s2->GetFilterData();
	if (f1.groupIndex == f2.groupIndex && f1.groupIndex != 0) return f1.groupIndex > 0;
	return (f1.maskBits & f2.categoryBits) != 0 && (f1.categoryBits & f2.maskBits) != 0;
}

void Level::BoundaryListener::Violation(b2Body *b) {
	if (BodyInfo *i = (BodyInfo *)b->GetUserData()) i->outBoundary = true;
}

// ------------------------------------------------------------------------------------------------ Controller
bool Controller::has(b2Body *b) const { return std::find(bodies.begin(), bodies.end(), b) != bodies.end(); }

void Controller::RemoveBody(b2Body *b) {
	bodies.erase(std::remove(bodies.begin(), bodies.end(), b), bodies.end());
}

// b2BuoyancyController.Step (useWorldGravity, no useDensity)
void Controller::Step(b2World *world) {
	if (bodies.empty()) return;
	b2Vec2 gravity = world->m_gravity;
	for (b2Body *b : bodies) {
		if (b->IsSleeping()) continue;
		b2Vec2 areac(0, 0), massc(0, 0);
		float area = 0, mass = 0;
		for (b2Shape *s = b->GetShapeList(); s; s = s->GetNext()) {
			b2Vec2 sc(0, 0);
			float sarea = s->ComputeSubmergedArea(normal, offset, b->GetXForm(), &sc);
			area += sarea;
			areac.x += sarea * sc.x;
			areac.y += sarea * sc.y;
			mass += sarea;
			massc.x += sarea * sc.x;
			massc.y += sarea * sc.y;
		}
		if (area <= 0) continue; // the original divides by it, then tests area >= Number.MIN_VALUE
		areac.x /= area;
		areac.y /= area;
		massc.x /= mass;
		massc.y /= mass;
		b2Vec2 buoyancy = -gravity;
		buoyancy *= density * area;
		b->ApplyForce(buoyancy, massc);
		b2Vec2 dragForce = b->GetLinearVelocityFromWorldPoint(areac) - velocity;
		dragForce *= -linearDrag * area;
		b->ApplyForce(dragForce, areac);
		b->ApplyTorque(-b->GetInertia() / b->GetMass() * area * b->GetAngularVelocity() * angularDrag);
	}
}

// ------------------------------------------------------------------------------------------------ Player
Player::Player(float px, float py, Level *level) : levelIn(level) {
	clip = DisplayObject::create_class(level->lib, "Player");
	clip->set_x(px);
	clip->set_y(py);
	clip->name = "player";
	smile = clip->child("smile");
	float width = clip->width();
	body = levelIn->CreateBody(clip, BodyType::PLAYER, GeomType::CIRCLE, A(A(Damage::NO, 0, 0, true), Materials::PLAYER), A(A(width)));
	DisplayObject *cp0 = levelIn->C("checkPoint0");
	levelIn->m_sprite->add_child_at(clip, levelIn->m_sprite->child_index(cp0) + 1);
	levelIn->m_sprite->set_x(-px + kStageW / 2);
	levelIn->m_sprite->set_y(-py + kStageH / 2);
	light = DisplayObject::create_class(level->lib, "PlayerLight");
	if (light) {
		light->set_x(px);
		light->set_y(py);
		levelIn->m_sprite->add_child_at(light, levelIn->m_sprite->child_index(clip) + 1);
	}
	if (Level::bonusPlaying) {
		crown = DisplayObject::create_class(level->lib, "PlayerCrown");
		if (crown) {
			crown->set_x(px);
			crown->set_y(py);
			levelIn->m_sprite->add_child_at(crown, levelIn->m_sprite->child_index(light ? light : clip) + 1);
		}
	}
	float r = width / 2;
	for (int i = 0; i < 16; i++) {
		testPoints[i][0] = r * cosf(2 * kPi / 16 * i);
		testPoints[i][1] = r * sinf(2 * kPi / 16 * i);
	}
}

bool Player::Tell(const std::string &text) {
	if (hasHelp) return false;
	hasHelp = true;
	helpText = text;
	helpAlpha = 0;
	Tweener::add(&levelIn->dummy_, {{Tweener::ALPHA, 0.7f}}, 15, Tweener::LINEAR); // driven below
	levelIn->dummy_.alpha = 0;
	helpTextFramesExist = 0;
	return true;
}

bool Player::HitTestObjectControlPoints(DisplayObject *o, bool shape) const {
	if (!o || !o->parent) return false;
	Matrix m = clip->concatenated();
	for (auto &p : testPoints) {
		float gx, gy;
		m.apply(p[0], p[1], gx, gy);
		if (o->hit_test_point(gx, gy, shape)) return true;
	}
	return false;
}

void Player::Destroy() {
	if (!Live() || levelIn->status == LevelStatus::WIN) return;
	DisplayObject *sp = levelIn->m_sprite;
	if (y() < levelIn->killHeight) {
		if (DisplayObject *die = DisplayObject::create_class(levelIn->lib, "DieAnimation")) {
			die->set_x(x());
			die->set_y(y());
			die->alpha = 0.8f;
			int at;
			if (levelIn->BodyInBuoyancy(body, Materials::WATER) || levelIn->BodyInBuoyancy(body, Materials::TOXIC))
				at = sp->child_index(clip) + 1;
			else
				at = sp->child_index(levelIn->m_joint) - 1;
			sp->add_child_at(die, at);
		}
	}
	levelIn->DestroyBody(body);
	if (light) levelIn->Remove(light);
	if (crown) {
		levelIn->Remove(crown);
		crown = nullptr;
	}
	hasHelp = false;
	live = false;
	levelIn->SetStatus(LevelStatus::LOSE);
}

void Player::Update() {
	if (light) {
		light->set_x(x());
		light->set_y(y());
	}
	if (crown) {
		crown->set_x(x());
		crown->set_y(y());
		crown->set_rotation(rotation());
	}
	if (hasHelp) {
		helpAlpha = levelIn->dummy_.alpha;
		helpTextFramesExist++;
		if (helpTextFramesExist > 160 - 45) Tweener::add(&levelIn->dummy_, {{Tweener::ALPHA, 0}}, 9, Tweener::LINEAR);
		if (helpTextFramesExist > 160) {
			hasHelp = false;
			helpTextFramesExist = 0;
		}
	}
	if (health <= 0) Kill();
}

void Player::Kill() {
	if (Live()) sound.Play(SND_DIE);
	Destroy();
}

// ------------------------------------------------------------------------------------------------ GameObject
GameObject::GameObject(Level *level, DisplayObject *c, int t, V params) : clip(c), type(t), levelIn(level), objParams(params) {
	switch (type) {
	case ObjectType::CHECKPOINT:
		clip->stop();
		if (Level::lastCheckNum >= objParams[0].num()) clip->goto_and_stop(10);
		break;
	case ObjectType::FLAG:
		clip->stop();
		// The boats' flag stays with its cloth at the top of the mast (its last frame), as asked for this edition;
		// the original showed it half way up until the level was won. Still the level's end: touched, it wins.
		if (clip->symbol() && clip->symbol()->cls == "FlagShip") {
			shipFlag = true;
			clip->goto_and_stop(clip->total_frames());
		}
		break;
	case ObjectType::STAR: {
		int n = (int)objParams[0].num();
		auto &got = Level::starsCollectedNumbers;
		bool again = n > (Level::lastCheckNum == 0 ? -1 : levelIn->starCheckPoint[Level::lastCheckNum - 1]) ||
					 std::find(got.begin(), got.end(), n) == got.end();
		if (again) {
			auto it = std::find(got.begin(), got.end(), n);
			if (it != got.end()) {
				got.erase(it);
				score -= 100;
			}
			objParams.at(1) = V(true);
			Level::starsCollected = (int)got.size();
			break;
		}
		// collected before the checkpoint: gone (DestroyObject before the level keeps it)
		levelIn->Remove(clip);
		type = -1;
		break;
	}
	default: break;
	}
}

void GameObject::Update() {
	Player *player = levelIn->player;
	switch (type) {
	case ObjectType::PIN:
		if (player->HitTestObjectControlPoints(clip, levelIn->id == 12)) player->Kill();
		break;
	case ObjectType::FLAG:
		if (player->HitTestObjectControlPoints(clip) && (shipFlag ? !reached : clip->current_frame() == 1)) {
			if (Level::starsCollected >= levelIn->starsNeed && levelIn->levelWinTerm) {
				if (shipFlag) reached = true;
				else clip->play();
				levelIn->SetStatus(LevelStatus::WIN);
				sound.Play(SND_FLAG);
			} else {
				if (levelIn->id != 20 && levelIn->id != 10 && levelIn->id != 23) {
					char buf[96];
					snprintf(buf, sizeof buf, "You need to collect %d more stars.", levelIn->starsNeed - Level::starsCollected);
					if (player->Tell(buf)) sound.Play(SND_NOT_AVAILABLE);
				}
				if (levelIn->id == 23 && !levelIn->levelWinTerm) {
					if (player->Tell("Kick the golf ball into the hole.")) sound.Play(SND_NOT_AVAILABLE);
				}
			}
		}
		if (clip->current_frame() == 20) clip->stop();
		break;
	case ObjectType::CHECKPOINT:
		if (player->HitTestObjectControlPoints(clip) && clip->current_frame() == 1) {
			if (objParams[0].num() > Level::lastCheckNum) {
				Level::lastCheckNum = (int)objParams[0].num();
				sound.Play(SND_CHECKPOINT);
			}
			clip->play();
		}
		if (clip->current_frame() == 10) clip->stop();
		break;
	case ObjectType::STAR:
		if (player->hitTestObject(clip) && objParams[1].truthy()) {
			++Level::starsCollected;
			score += 100;
			sound.Play(SND_STAR_COLLECT);
			int n = (int)objParams[0].num();
			for (int i = 0; i < levelIn->checkPointsNum; i++) {
				if (i < (int)levelIn->starCheckPoint.size() && n <= levelIn->starCheckPoint[i]) {
					Level::starsCollectedNumbers.push_back(n);
					break;
				}
			}
			objParams.at(1) = V(false);
			Tweener::add(clip, {{Tweener::SCALE_X, 0}, {Tweener::SCALE_Y, 0}}, 15, Tweener::EASE_OUT_QUART);
		}
		if (clip->scale_x() == 0) {
			levelIn->Remove(clip);
			type = -1;
		}
		break;
	default: break;
	}
}

// ------------------------------------------------------------------------------------------------ Level
Level::Level(Library *l, int level_id) : lib(l), id(level_id) {
	char cls[32];
	snprintf(cls, sizeof cls, "Levels.Level_%d", id);
	m_sprite = DisplayObject::create_class(lib, cls);
	if (!m_sprite) m_sprite = new DisplayObject(lib, nullptr);
	attach_emitters(lib, m_sprite);
	for (int i = 0; i < m_sprite->num_children(); i++) {
		DisplayObject *c = m_sprite->child_at(i);
		if (!c->name.empty() && !names_.count(c->name)) names_[c->name] = c;
	}
	m_joint = new Graphics();
	m_sprite->add_child(m_joint);
	b2AABB box;
	box.lowerBound.Set(-1000, -1000);
	box.upperBound.Set(1000, 1000);
	m_world = new b2World(box, b2Vec2(0, 10), true);
	m_ground = m_world->GetGroundBody();
	m_world->SetContactListener(&contactListener);
	m_world->SetContactFilter(&filterListener);
	m_world->SetBoundaryListener(&m_boundaryListener);
	CreateFinishedObjects();
	DisplayObject *cp = C("checkPoint" + std::to_string(lastCheckNum));
	if (!cp) cp = C("checkPoint0");
	playerStartPosition.Set(cp ? cp->x() - 20 : 0, cp ? cp->y() : 0);
	player = new Player(playerStartPosition.x, playerStartPosition.y, this);
	SetControl();
	Rect b = m_sprite->symbol() ? m_sprite->symbol()->bounds : Rect();
	killHeight = b.y1 + 250;
	background = DisplayObject::create_class(lib, "Background");
	if (background) {
		background->set_x(playerStartPosition.x);
		background->set_y(playerStartPosition.y);
		m_sprite->add_child_at(background, 0);
	}
	SetStatus(LevelStatus::PLAY);
}

Level::~Level() {
	Tweener::remove_all();
	for (GameObject *o : m_objects) delete o;
	delete m_world; // its bodies' user data are ours (infos_)
	delete player;
	for (DisplayObject *o : removed_) delete o;
	delete m_sprite;
}

void Level::CreateFinishedObjects() {
	for (int i = 0; i < m_sprite->num_children(); i++) {
		DisplayObject *c = m_sprite->child_at(i);
		const std::string cls = c->symbol() ? c->symbol()->cls : "";
		if (cls == "Pin" || cls == "Pin10") m_objects.push_back(new GameObject(this, c, ObjectType::PIN, V::arr()));
		// "is Flag": its subclasses too (the boat's flag of levels 10 and 20, level 12's)
		if (cls == "Flag" || cls == "FlagShip" || cls == "FlagDis") m_objects.push_back(new GameObject(this, c, ObjectType::FLAG, V::arr()));
	}
	for (int i = 0; i < 10; i++) {
		DisplayObject *c = m_sprite->child("checkPoint" + std::to_string(i));
		if (!c) {
			checkPointsNum = i;
			break;
		}
		m_objects.push_back(new GameObject(this, c, ObjectType::CHECKPOINT, A(i)));
	}
	for (int i = 0; i < 30; i++)
		if (!m_sprite->child("star" + std::to_string(i))) {
			starsNeed = i;
			break;
		}
	switch (id) {
	case 2: starCheckPoint = {4, 5}; break;
	case 3: starCheckPoint = {2, 4, 6}; break;
	case 4: starCheckPoint = {3, 8}; break;
	case 6: starCheckPoint = {7, 11}; break;
	case 13: starCheckPoint = {7, 10}; break;
	case 16: starCheckPoint = {1, 4}; break;
	default: starCheckPoint = {starsNeed - 1};
	}
	for (int i = 0; i < 30; i++) {
		DisplayObject *c = m_sprite->child("star" + std::to_string(i));
		if (!c) break;
		GameObject *o = new GameObject(this, c, ObjectType::STAR, A(i));
		m_objects.push_back(o);
	}
}

DisplayObject *Level::C(const std::string &name) {
	if (DisplayObject *c = m_sprite->child(name)) return c;
	auto it = names_.find(name);
	return it != names_.end() ? it->second : nullptr;
}

void Level::Remove(DisplayObject *o) {
	if (!o || !o->parent) return;
	o->parent->detach_child(o);
	removed_.push_back(o);
}

Rect Level::BoundsInLevel(DisplayObject *o) const {
	Rect b = o->local_bounds();
	Matrix m = o->matrix();
	for (DisplayObject *p = o->parent; p && p != m_sprite; p = p->parent) m = p->matrix() * m;
	float xs[4], ys[4];
	m.apply(b.x0, b.y0, xs[0], ys[0]);
	m.apply(b.x1, b.y0, xs[1], ys[1]);
	m.apply(b.x1, b.y1, xs[2], ys[2]);
	m.apply(b.x0, b.y1, xs[3], ys[3]);
	Rect r = {xs[0], ys[0], xs[0], ys[0]};
	for (int i = 1; i < 4; i++) {
		r.x0 = std::min(r.x0, xs[i]);
		r.y0 = std::min(r.y0, ys[i]);
		r.x1 = std::max(r.x1, xs[i]);
		r.y1 = std::max(r.y1, ys[i]);
	}
	return r;
}

bool Level::BodyInBuoyancy(b2Body *b, int material, const Controller *except) const {
	for (auto &c : m_controllers) {
		if (c->controllerType != ControllerType::BUOYANCY || c.get() == except) continue;
		if (material != -1 && (int)c->controllerParams[0].num() != material) continue;
		if (c->has(b)) return true;
	}
	return false;
}

void Level::KeyDown(int key) {
	switch (key) {
	case KEY_LEFT:
		if (!Left) aVariable = true;
		LeftCheck = true;
		break;
	case KEY_RIGHT:
		if (!Right) dVariable = true;
		RightCheck = true;
		break;
	case KEY_UP:
		if (!Up) wVariable = true;
		UpCheck = true;
		break;
	case KEY_DOWN:
		if (!Down) sVariable = true;
		DownCheck = true;
		break;
	}
	if (key != KEY_DOWN && beginFlag) {
		clockDisp.unpause();
		beginFlag = false;
	}
}

void Level::KeyUp(int key) {
	switch (key) {
	case KEY_LEFT: LeftCheck = false; break;
	case KEY_RIGHT: RightCheck = false; break;
	case KEY_UP: UpCheck = false; break;
	case KEY_DOWN: DownCheck = false; break;
	}
}

std::vector<b2Body *> Level::GetBodyAtPoint(float x, float y, bool includeStatic) {
	std::vector<b2Body *> r;
	b2Vec2 p(x, y);
	b2AABB box;
	box.lowerBound.Set(x - 0.001f, y - 0.001f);
	box.upperBound.Set(x + 0.001f, y + 0.001f);
	b2Shape *shapes[10];
	int n = m_world->Query(box, shapes, 10);
	for (int i = 0; i < n; i++) {
		b2Body *b = shapes[i]->GetBody();
		if (!b->IsStatic() || includeStatic)
			if (shapes[i]->TestPoint(b->GetXForm(), p)) r.push_back(b);
	}
	return r;
}

static b2Body *nth(const std::vector<b2Body *> &v, size_t i) { return i < v.size() ? v[i] : nullptr; }

void Level::DrawRope(float x0, float y0, float x1, float y1, float offset) {
	float dx = x1 - x0, dy = y1 - y0;
	float len = sqrtf(dx * dx + dy * dy);
	if (len <= 0) return;
	float a = acosf(dx / len);
	float c = 1.5f * cosf(a), s = 1.5f * sinf(a);
	m_joint->quad(x0 + s, y0 - c, x0 - s, y0 + c, x1 - s, y1 + c, x1 + s, y1 - c, 0xFFC89C4D, 0.5f, 0xFF333333);
	float q = kPi / 10, h = 3 / (2 * sinf(q));
	float hx = h * cosf(kPi - a - q), hy = h * sinf(kPi - a - q);
	for (float t = 6 + fmodf(offset, 12); t < len; t += 12) {
		float px = x0 + t * cosf(a), py = y0 + t * sinf(a);
		m_joint->line(px - hx, py + hy, px + hx, py - hy, 0.25f, 0x80333333);
	}
}

void Level::DrawNail(float x, float y, float r) {
	m_joint->circle(x, y, r, 0xFFBBBBBB, 1, 0xFF444444);
	m_joint->circle(x, y, 1, 0xFF000000, 0, 0);
}

void Level::DrawJoint(b2Joint *j) {
	b2Vec2 a1 = j->GetAnchor1(), a2 = j->GetAnchor2();
	const float S = m_physScale;
	switch (j->GetType()) {
	case e_distanceJoint: DrawRope(a1.x * S, a1.y * S, a2.x * S, a2.y * S); break;
	case e_revoluteJoint: DrawNail(a2.x * S, a2.y * S, 2); break;
	case e_pulleyJoint: {
		b2PulleyJoint *p = (b2PulleyJoint *)j;
		b2Vec2 g1 = p->GetGroundAnchor1(), g2 = p->GetGroundAnchor2();
		BodyInfo *i1 = info(j->GetBody1()), *i2 = info(j->GetBody2());
		if (!i1 || !i2) break;
		Rect r1 = BoundsInLevel(i1->clip), r2 = BoundsInLevel(i2->clip);
		const float up = 20, dx = 3, dy = 3;
		float w1 = r1.x1 - r1.x0, w2 = r2.x1 - r2.x0;
		DrawRope(g1.x * S, g1.y * S, a1.x * S, r1.y0 - up, p->GetLength1() * S);
		DrawRope(a1.x * S, r1.y0 - up, r1.x0 + dx, r1.y0 + dy);
		DrawRope(a1.x * S, r1.y0 - up, r1.x0 + w1 - dx, r1.y0 + dy);
		DrawNail(a1.x * S, r1.y0 - up);
		DrawNail(r1.x0 + dx, r1.y0 + dy);
		DrawNail(r1.x0 + w1 - dx, r1.y0 + dy);
		DrawRope(g2.x * S, g2.y * S, a2.x * S, r2.y0 - up, p->GetLength2() * S);
		DrawRope(a2.x * S, r2.y0 - up, r2.x0 + dx, r2.y0 + dy);
		DrawRope(a2.x * S, r2.y0 - up, r2.x0 + w2 - dx, r2.y0 + dy);
		DrawNail(a2.x * S, r2.y0 - up);
		DrawNail(r2.x0 + dx, r2.y0 + dy);
		DrawNail(r2.x0 + w2 - dx, r2.y0 + dy);
		DrawRope(g1.x * S, g1.y * S, g2.x * S, g2.y * S, p->GetLength2() * S);
		DrawNail(g1.x * S + 2, g1.y * S + 2, 5);
		DrawNail(g2.x * S - 2, g2.y * S + 2, 5);
		break;
	}
	default: break;
	}
}

void Level::DestroyBody(b2Body *b, bool animate) {
	if (!b) return;
	{
		// destroyed twice: Flash shrugged, a freed body here would not
		b2Body *it = m_world->GetBodyList();
		while (it && it != b) it = it->GetNext();
		if (!it) return;
	}
	contactListener.RemoveBodyPoints(b);
	m_bodies.erase(std::remove(m_bodies.begin(), m_bodies.end(), b), m_bodies.end());
	// controllers would step a freed body (in Flash it lived on, detached)
	for (auto &c : m_controllers) {
		c->RemoveBody(b);
		c->centerInBodies.erase(std::remove(c->centerInBodies.begin(), c->centerInBodies.end(), b), c->centerInBodies.end());
	}
	BodyInfo *i = info(b);
	if (animate) {
		if (i && i->clip) Tweener::add(i->clip, {{Tweener::SCALE_X, 0}, {Tweener::SCALE_Y, 0}}, 30, Tweener::EASE_OUT_QUART);
		sound.Play(SND_REMOVE);
	} else if (i && i->clip) {
		Remove(i->clip);
	}
	if (player && b == player->body) {
		// the player's body: the level's code keeps reading it after the ball dies (Flash kept the dead object). It
		// stays in the world, asleep, colliding with nothing, its clip gone.
		b->SetUserData(nullptr);
		b2FilterData none;
		none.maskBits = 0;
		none.categoryBits = 0;
		for (b2Shape *s = b->GetShapeList(); s; s = s->GetNext()) {
			s->SetFilterData(none);
			m_world->Refilter(s);
		}
		contactListener.RemoveBodyPoints(b);
		return;
	}
	m_world->DestroyBody(b);
}

void Level::DestroyJoint(b2Joint *j) { m_world->DestroyJoint(j); }

void Level::DestroyObject(GameObject *o) {
	auto it = std::find(m_objects.begin(), m_objects.end(), o);
	if (it != m_objects.end()) m_objects.erase(it);
	if (b2Body *b = GetBodyByClip(o->clip)) DestroyBody(b);
	else Remove(o->clip);
	delete o;
}

void Level::SetBodiesFilter(V list, int group) {
	b2FilterData f;
	f.groupIndex = (int16)group;
	for (int i = 0; i < list.size(); i++) {
		b2Body *b = list[i].body() ? list[i].body() : GetBodyByClip(list[i].clip());
		if (!b) continue;
		for (b2Shape *s = b->GetShapeList(); s; s = s->GetNext()) {
			s->SetFilterData(f);
			m_world->Refilter(s);
		}
	}
}

b2Joint *Level::CreateSimpleJoint(b2Body *body, b2Vec2 axis, V params) {
	b2PrismaticJointDef d;
	b2Body *b1 = body ? body : m_ground, *b2 = m_ground;
	float l = axis.Length();
	axis.Set(axis.x / l, axis.y / l);
	d.enableMotor = params[0].truthy();
	d.enableLimit = params[1].truthy();
	if (d.enableMotor) {
		d.motorSpeed = (float)params[2].num();
		d.maxMotorForce = (float)params[3].num();
	}
	if (d.enableLimit) {
		d.lowerTranslation = (float)params[4].num();
		d.upperTranslation = (float)params[5].num();
	}
	d.Initialize(b1, b2, b1->GetPosition(), axis);
	b2Joint *j = m_world->CreateJoint(&d);
	jointInfos_.push_back(std::make_unique<JointInfo>());
	JointInfo *ji = jointInfos_.back().get();
	ji->jointType = JointType::PRISMATIC;
	ji->jointParams = params;
	j->SetUserData(ji);
	return j;
}

b2Body *Level::CreateBody(DisplayObject *clip, int bodyType, int geomType, V bodyParams, V geomParams) {
	if (!clip) {
		plat::log("rb2: level %d: CreateBody of a missing clip", id);
		return nullptr;
	}
	infos_.push_back(std::make_unique<BodyInfo>());
	BodyInfo *bi = infos_.back().get();
	bi->clip = clip;
	bi->bodyType = bodyType;
	bi->geomType = geomType;
	bi->bodyParams = bodyParams;
	bi->geomParams = geomParams;
	b2BodyDef bd;
	bd.position.Set(clip->x() / m_physScale, clip->y() / m_physScale);
	bd.angle = clip->rotation() * (kPi / 180);
	bd.userData = bi;
	const V &p0 = bi->bodyParams[0];
	if (p0.size() >= 2) bd.linearDamping = (float)p0[1].num();
	if (p0.size() >= 3) bd.angularDamping = (float)p0[2].num();
	if (p0.size() >= 4) bd.isBullet = p0[3].truthy();
	b2Body *b = m_world->CreateBody(&bd);
	const V &mat = bi->bodyParams[1];
	auto density = [&]() -> float {
		if (bodyType == BodyType::STATIC || bodyType == BodyType::DROP || bodyType == BodyType::DISAP) return 0;
		return mat.is_arr() ? (float)mat[0].num() : (float)materialParams[(int)mat.num()][0];
	};
	float friction = mat.is_arr() ? (float)mat[1].num() : (float)materialParams[(int)mat.num()][1];
	float restitution = mat.is_arr() ? (float)mat[2].num() : (float)materialParams[(int)mat.num()][2];
	float sx = clip->scale_x(), sy = clip->scale_y();
	if (geomType == GeomType::POLYGON) {
		const V &polys = geomParams[0];
		for (int i = 0; i < polys.size(); i++) {
			b2PolygonDef pd;
			pd.vertexCount = std::min(polys[i].size(), (int)b2_maxPolygonVertices);
			for (int k = 0; k < pd.vertexCount; k++)
				pd.vertices[k].Set(sx * (float)polys[i][k][0].num() / m_physScale, sy * (float)polys[i][k][1].num() / m_physScale);
			// A polygon of no area (points in a line) gives Box2D a centroid of 0/0 and NaNs everywhere: left out (in
			// Flash its NaNs only made it collide with nothing)
			float area = 0;
			for (int k = 0; k < pd.vertexCount; k++) {
				const b2Vec2 &a = pd.vertices[k], &b = pd.vertices[(k + 1) % pd.vertexCount];
				area += a.x * b.y - b.x * a.y;
			}
			if (fabsf(area) < 1e-7f) continue;
			pd.density = density();
			pd.friction = friction;
			pd.restitution = restitution;
			b->CreateShape(&pd);
		}
	} else {
		b2CircleDef cd;
		cd.radius = sx * (float)geomParams[0][0].num() / m_physScale / 2;
		cd.localPosition.Set(0, 0);
		cd.density = density();
		cd.friction = friction;
		cd.restitution = restitution;
		b->CreateShape(&cd);
	}
	b->SetMassFromShapes();
	V none = A(false, false);
	switch (bodyType) {
	case BodyType::MOVE_X: CreateSimpleJoint(b, b2Vec2(1, 0), none); break;
	case BodyType::MOVE_Y:
	case BodyType::UP_AND_DROP: CreateSimpleJoint(b, b2Vec2(0, 1), none); break;
	case BodyType::MOVE_XY:
		CreateSimpleJoint(b, b2Vec2((float)(bi->bodyParams[2].num() - bi->bodyParams[4].num()), (float)(bi->bodyParams[3].num() - bi->bodyParams[5].num())), none);
		break;
	case BodyType::JUMP: {
		float a = (clip->rotation() + 90) * kPi / 180;
		CreateSimpleJoint(b, b2Vec2(cosf(a), sinf(a)), A(true, true, bi->bodyParams[3], 0, 0, bi->bodyParams[4]));
		break;
	}
	case BodyType::DISAP: bi->bodyParams.at(2) = V(0); break;
	}
	if (!b->IsStatic()) m_bodies.push_back(b);
	m_sprite->set_child_index(m_joint, m_sprite->num_children() - 1);
	return b;
}

b2Joint *Level::CreateJoint(V clips, int jointType, V params) {
	std::vector<DisplayObject *> cl;
	for (int i = 0; i < clips.size(); i++) cl.push_back(clips[i].clip());
	for (DisplayObject *c : cl)
		if (!c) {
			plat::log("rb2: level %d: CreateJoint of a missing clip", id);
			return nullptr;
		}
	const float S = m_physScale;
	b2Joint *j = nullptr;
	switch (jointType) {
	case JointType::REVOLUTE: {
		b2RevoluteJointDef d;
		b2Vec2 p(cl[0]->x() / S, cl[0]->y() / S);
		auto at = GetBodyAtPoint(p.x, p.y);
		b2Body *b1 = nth(at, 1), *b2 = nth(at, 0);
		if (!b1) b1 = m_ground;
		if (!b2) b2 = m_ground;
		d.enableMotor = params[0].truthy();
		d.enableLimit = params[1].truthy();
		if (d.enableMotor) {
			d.motorSpeed = (float)params[2].num();
			d.maxMotorTorque = (float)params[3].num();
		}
		if (d.enableLimit) {
			d.lowerAngle = (float)params[4].num() * kPi / 180;
			d.upperAngle = (float)params[5].num() * kPi / 180;
		}
		d.Initialize(b1, b2, p);
		j = m_world->CreateJoint(&d);
		break;
	}
	case JointType::PRISMATIC: {
		b2PrismaticJointDef d;
		float r = cl[0]->rotation() * kPi / 180;
		b2Vec2 p0(cl[0]->x() / S, cl[0]->y() / S);
		b2Vec2 p1((cl[0]->x() + 100 * cosf(r)) / S, (cl[0]->y() + 100 * sinf(r)) / S);
		b2Body *b1 = nth(GetBodyAtPoint(p1.x, p1.y), 0), *b2 = nth(GetBodyAtPoint(p0.x, p0.y), 0);
		if (!b1) b1 = m_ground;
		if (!b2) b2 = m_ground;
		b2Vec2 axis = p1 - p0;
		axis *= 1.0f / axis.Length();
		d.enableMotor = params[0].truthy();
		d.enableLimit = params[1].truthy();
		if (d.enableMotor) {
			d.motorSpeed = (float)params[2].num();
			d.maxMotorForce = (float)params[3].num();
		}
		if (d.enableLimit) {
			d.lowerTranslation = (float)params[4].num() / S;
			d.upperTranslation = (float)params[5].num() / S;
			// limits asked for but not given (level 5's bucket: [false, true]): in Flash they are undefined / 30, NaN,
			// and with NaN every test of the limit is false, so it never acts: the bucket slides freely
			if (params[4].k != V::NUM || params[5].k != V::NUM) d.enableLimit = false;
		}
		d.Initialize(b1, b2, p0, axis);
		j = m_world->CreateJoint(&d);
		break;
	}
	case JointType::PULLEY: {
		b2PulleyJointDef d;
		Rect r0 = BoundsInLevel(cl[0]), r1 = BoundsInLevel(cl[1]);
		float h0 = r0.y1 - r0.y0, h1 = r1.y1 - r1.y0;
		b2Vec2 g1(cl[0]->x() / S, cl[0]->y() / S), g2(cl[1]->x() / S, cl[1]->y() / S);
		b2Vec2 a1(cl[0]->x() / S, (cl[0]->y() + h0) / S), a2(cl[1]->x() / S, (cl[1]->y() + h1) / S);
		b2Body *b1 = nth(GetBodyAtPoint(a1.x, a1.y), 0), *b2 = nth(GetBodyAtPoint(a2.x, a2.y), 0);
		if (!b1) b1 = m_ground;
		if (!b2) b2 = m_ground;
		d.Initialize(b1, b2, g1, g2, a1, a2, (float)params[0].num());
		d.maxLength1 = d.maxLength2 = h0 / S + h1 / S;
		j = m_world->CreateJoint(&d);
		break;
	}
	case JointType::GEAR: {
		b2GearJointDef d;
		d.joint1 = GetJointByClip(cl[0]);
		d.joint2 = GetJointByClip(cl[1]);
		if (!d.joint1 || !d.joint2) return nullptr;
		d.body1 = d.joint1->GetBody2();
		d.body2 = d.joint2->GetBody2();
		d.ratio = (float)params[0].num();
		j = m_world->CreateJoint(&d);
		break;
	}
	default:
		plat::log("rb2: level %d: joint type %d not ported", id, jointType);
		return nullptr;
	}
	jointInfos_.push_back(std::make_unique<JointInfo>());
	JointInfo *ji = jointInfos_.back().get();
	ji->clip = cl;
	ji->jointType = jointType;
	ji->jointParams = params;
	j->SetUserData(ji);
	for (DisplayObject *c : cl)
		if (c->parent == m_sprite) Remove(c);
	return j;
}

Controller *Level::CreateController(V clips, int type, V params) {
	if (type != ControllerType::BUOYANCY) {
		plat::log("rb2: level %d: controller type %d not ported", id, type);
		return nullptr;
	}
	auto c = std::make_unique<Controller>();
	for (int i = 0; i < clips.size(); i++) c->clip.push_back(clips[i].clip());
	if (c->clip.empty() || !c->clip[0]) {
		plat::log("rb2: level %d: CreateController of a missing clip", id);
		return nullptr;
	}
	c->controllerType = type;
	c->controllerParams = params;
	c->normal.Set(0, -1);
	c->offset = -c->clip[0]->y() / m_physScale;
	int m = (int)params[0].num();
	if (m == Materials::WATER || m == Materials::STAR || m == Materials::TOXIC) {
		c->density = (float)materialParams[m][0];
		c->linearDrag = (float)materialParams[m][1];
		c->angularDrag = (float)materialParams[m][2];
	} else {
		c->density = (float)params[1].num();
		c->linearDrag = (float)params[2].num();
		c->angularDrag = (float)params[3].num();
	}
	m_controllers.push_back(std::move(c));
	return m_controllers.back().get();
}

Controller *Level::GetControllerByClip(DisplayObject *clip) {
	for (auto &c : m_controllers)
		if (!c->clip.empty() && c->clip[0] == clip) return c.get();
	return nullptr;
}

b2Joint *Level::GetJointByClip(DisplayObject *clip) {
	if (!clip) return nullptr;
	for (b2Joint *j = m_world->GetJointList(); j; j = j->GetNext()) {
		JointInfo *ji = (JointInfo *)j->GetUserData();
		if (ji && !ji->clip.empty() && ji->clip[0] == clip) return j;
	}
	return nullptr;
}

b2Body *Level::GetBodyByClip(DisplayObject *clip) {
	if (!clip) return nullptr;
	for (b2Body *b = m_world->GetBodyList(); b; b = b->GetNext())
		if (BodyInfo *i = info(b))
			if (i->clip == clip) return b;
	return nullptr;
}

void Level::SetControl() {
	controlled_ = true;
	Left = Right = Up = false;
}

void Level::OutControl() {
	controlled_ = false;
	Left = Right = Up = false;
	LeftCheck = RightCheck = UpCheck = false;
	if (id != 25 && player && player->Live()) player->body->m_linearDamping = 5;
}

void Level::SetStatus(int s) {
	switch (s) {
	case LevelStatus::PLAY: status = LevelStatus::PLAY; break;
	case LevelStatus::WIN:
		OutControl();
		clockDisp.lastLevelCompleted = id;
		if (id == 20) {
			fullRunFlag = true;
			clockDisp.Freeze(46);
		} else if (id == 25) {
			clockDisp.Freeze();
		} else {
			clockDisp.Freeze(46);
		}
		if (player->smile) player->smile->goto_and_play("winSmile");
		winTimerFrames = 46;
		isEnd = true;
		break;
	case LevelStatus::LOSE:
		OutControl();
		loseTimerFrames = 31;
		break;
	}
}

void Level::incrementTimers() {
	if (jumpTimerFrames > 0) jumpTimerFrames--;
	if (winTimerFrames > 0 && --winTimerFrames == 0) status = LevelStatus::WIN;
	if (loseTimerFrames > 0 && --loseTimerFrames == 0) status = LevelStatus::LOSE;
}

bool Level::Update() {
	m_world->Step(m_timeStep, m_iterations, m_iterations);
	m_joint->clear();
	b2Body *pb = player->body;
	for (b2Body *b = m_world->GetBodyList(), *next; b; b = next) {
		next = b->GetNext();
		BodyInfo *bi = info(b);
		if (!bi) continue;
		DisplayObject *clip = bi->clip;
		clip->set_x(b->GetPosition().x * m_physScale);
		clip->set_y(b->GetPosition().y * m_physScale);
		clip->set_rotation(fmodf(b->GetAngle() * (180 / kPi), 360));
		if (bi->outBoundary) {
			DestroyBody(b);
			continue;
		}
		V &bp = bi->bodyParams;
		switch (bi->bodyType) {
		case BodyType::DROP:
			if (contactListener.Touch(b, pb)) {
				CreateBody(clip, BodyType::STANDART, bi->geomType, bp, bi->geomParams);
				contactListener.RemoveBodyPoints(b);
				m_world->DestroyBody(b);
				continue;
			}
			break;
		case BodyType::MOVE_X:
			if (clip->x() < bp[2].num()) bp.at(4) = V(1);
			if (clip->x() > bp[3].num()) bp.at(4) = V(-1);
			b->SetLinearVelocity(b2Vec2((float)(bp[4].num() * bp[5].num()), 0));
			break;
		case BodyType::MOVE_Y:
			if (clip->y() < bp[2].num()) bp.at(4) = V(1);
			if (clip->y() > bp[3].num()) bp.at(4) = V(-1);
			b->SetLinearVelocity(b2Vec2(0, (float)(bp[4].num() * bp[5].num())));
			break;
		case BodyType::MOVE_XY: {
			float a = atanf((float)((bp[5].num() - bp[3].num()) / (bp[4].num() - bp[2].num())));
			if (bp[2].num() < bp[4].num()) {
				if (clip->x() < bp[2].num()) bp.at(6) = V(1);
				if (clip->x() > bp[4].num()) bp.at(6) = V(-1);
			} else {
				if (clip->x() < bp[4].num()) bp.at(6) = V(1);
				if (clip->x() > bp[2].num()) bp.at(6) = V(-1);
			}
			float v = (float)(bp[6].num() * bp[7].num());
			b->SetLinearVelocity(b2Vec2(v * cosf(a), v * sinf(a)));
			break;
		}
		case BodyType::UP_AND_DROP:
			if (clip->y() < bp[2].num()) bp.at(4) = V(1);
			if (clip->y() > bp[3].num()) bp.at(4) = V(-1);
			if (bp[4].num() == -1) b->SetLinearVelocity(b2Vec2(0, (float)(bp[4].num() * bp[5].num())));
			break;
		case BodyType::LOST: {
			const double frameTime = 1000.0 / 30, total = bp[3].num();
			double q1 = 0.25 * total, q3 = 0.75 * total;
			if (bp[2].num() >= 0) {
				bp.at(2) = V(bp[2].num() - frameTime);
				bp.at(5) = V(q1);
				bp.at(6) = V(true);
				break;
			}
			double t = bp[5].num();
			if (t > 0) t += frameTime;
			else t -= frameTime; // (the original tests t <= 0 after t may have grown: same result)
			bp.at(5) = V(t);
			if (t > 0) {
				if (t <= q1) {
					clip->alpha = (float)(t / q1);
					if (t > q1 / 20) bp.at(6) = V(true);
				}
				if (t >= q3) {
					clip->alpha = (float)((total - t) / (total - q3));
					if (t > total - q1 / 20) {
						bp.at(6) = V(false);
						for (b2Shape *s = b->GetShapeList(); s; s = s->GetNext()) {
							m_world->Refilter(s);
							contactListener.RemoveBodiesCommonPoints(b, pb);
						}
					}
				}
			} else {
				clip->alpha = 0;
			}
			if (bp[5].num() > total) bp.at(5) = V(-1);
			if (bp[5].num() < -bp[4].num()) bp.at(5) = V(1);
			break;
		}
		case BodyType::DISAP: {
			b2Vec2 pp = pb->GetPosition();
			b2Body *under = nth(GetBodyAtPoint(pp.x, pp.y + 0.4f), 0);
			b2Body *underL = nth(GetBodyAtPoint(pp.x - 0.2f, pp.y + 0.38f), 0);
			b2Body *underR = nth(GetBodyAtPoint(pp.x + 0.2f, pp.y + 0.38f), 0);
			bool on = under == b || underL == b || underR == b;
			bool touch = contactListener.Touch(b, pb);
			if (touch && on) bp.at(2) = V(bp[2].num() + 1);
			if (!touch && !on && bp[2].num() >= 1) {
				DestroyBody(b, true);
				continue;
			}
			break;
		}
		}
		// (bodyParams[0] is an array: the original's switch on it against Materials.GLASS never matched)
		if (bp[0].size() >= 1 && (int)bp[0][0].num() == Damage::KILL && contactListener.Touch(b, pb)) player->Kill();
	}
	for (b2Joint *j = m_world->GetJointList(); j; j = j->GetNext()) DrawJoint(j);
	for (auto &c : m_controllers) c->Step(m_world);
	// which bodies are in which water: by the controller clip, checked against every clip with a dynamic body
	for (auto &cp : m_controllers) {
		Controller *c = cp.get();
		if (c->controllerType != ControllerType::BUOYANCY) continue;
		int mat = (int)c->controllerParams[0].num();
		bool star = mat == Materials::STAR, water = mat == Materials::WATER || mat == Materials::TOXIC;
		DisplayObject *zone = c->clip[0];
		for (int i = 0; i < m_sprite->num_children(); i++) {
			DisplayObject *clip = m_sprite->child_at(i);
			b2Body *b = GetBodyByClip(clip);
			if (!b || b->IsStatic()) continue;
			float gx, gy;
			m_sprite->local_to_global(clip->x(), clip->y(), gx, gy);
			bool centerIn = zone->hit_test_point(gx, gy, false);
			bool overlap = zone->hit_test_object(clip);
			if ((star && centerIn) || (water && overlap)) {
				if (!BodyInBuoyancy(b)) c->AddBody(b);
				if (clip == player->clip && mat != Materials::WATER && mat != Materials::STAR) {
					switch ((int)c->controllerParams[4].num()) {
					case Damage::KILL: player->Kill(); break;
					case Damage::INJURE: player->Injure((float)(c->controllerParams[5].num() / 30)); break;
					}
				}
			} else {
				c->RemoveBody(b);
			}
			if (water) {
				bool wasIn = std::find(c->centerInBodies.begin(), c->centerInBodies.end(), b) != c->centerInBodies.end();
				float speed = b->GetLinearVelocity().Length();
				if ((centerIn && !wasIn && !BodyInBuoyancy(b, -1, c) && speed > 3) || (!centerIn && wasIn && clip->y() < zone->y() && speed > 3)) {
					if (DisplayObject *spray = DisplayObject::create_class(lib, mat == Materials::WATER ? "WaterSpray" : "ToxicSpray")) {
						spray->set_x(clip->x());
						spray->set_y(clip->y());
						spray->alpha = 0.5f;
						attach_emitters(lib, spray);
						m_sprite->add_child_at(spray, m_sprite->child_index(m_joint) - 1);
						sound.Play(SND_WATER_IN);
					}
				}
				if (centerIn) {
					if (!wasIn) c->centerInBodies.push_back(b);
					if (clip == player->clip && player->smile) player->smile->goto_and_play("underWater");
				} else if (wasIn) {
					c->centerInBodies.erase(std::find(c->centerInBodies.begin(), c->centerInBodies.end(), b));
				}
			}
			if (b != GetBodyByClip(clip)) break; // the player died in it
		}
	}
	player->Update();
	std::vector<CustomContactPoint> touching = contactListener.IsTouching(pb);
	bool onGround = false, canJump = false;
	float jumpForce = 0, impulse = 0;
	for (auto &c : touching) {
		if (c.position.y > pb->GetPosition().y) {
			onGround = true;
			float f = (c.shape1->GetBody() == pb ? -1 : 1) * c.normal.y * Player::JUMP_FORCE;
			if (f < jumpForce) {
				canJump = true;
				jumpForce = f;
			}
		}
		impulse += c.normalImpulse;
	}
	if (impulse > 10 || BodyInBuoyancy(pb, Materials::TOXIC)) {
		player->Injure(impulse);
		if (player->smile) player->smile->goto_and_play("injure");
	}
	Left = LeftCheck || aVariable;
	Right = RightCheck || dVariable;
	Up = UpCheck || wVariable;
	Down = DownCheck || sVariable;
	aVariable = dVariable = wVariable = sVariable = false;
	if (!controlled_) Left = Right = Up = Down = false;
	b2Vec2 &v = pb->m_linearVelocity;
	if (onGround && !Left && !Right && !Up && !Down) v.x *= 0.975f;
	if (Left) {
		pb->WakeUp();
		if (onGround) {
			if (v.x > -Player::MAX_VX) v.x -= Player::DV_FRAME;
		} else if (v.x > -Player::MAX_VX * Player::FLY_VK) {
			v.x -= Player::DV_FRAME * Player::FLY_VK;
		}
	}
	if (Right) {
		pb->WakeUp();
		if (onGround) {
			if (v.x < Player::MAX_VX) v.x += Player::DV_FRAME;
		} else if (v.x < Player::MAX_VX * Player::FLY_VK) {
			v.x += Player::DV_FRAME * Player::FLY_VK;
		}
	}
	if (Up) {
		pb->WakeUp();
		if (canJump && jumpTimerFrames == 0 && !BodyInBuoyancy(pb)) {
			if (v.y > 0) v.y = 0;
			pb->ApplyForce(b2Vec2(0, jumpForce), pb->GetWorldCenter());
			if (player->smile) player->smile->goto_and_play("jump");
			jumpTimerFrames = 16;
			sound.Play(SND_JUMP);
		} else if (v.y < 0 && !BodyInBuoyancy(pb)) {
			pb->ApplyForce(b2Vec2(0, -Player::JUMP_FRAME), pb->GetWorldCenter());
		}
		if (BodyInBuoyancy(pb, Materials::STAR)) pb->ApplyForce(b2Vec2(0, -0.2f * Player::JUMP_FRAME), pb->GetWorldCenter());
		if (BodyInBuoyancy(pb, Materials::WATER)) pb->ApplyForce(b2Vec2(0, -2 * Player::JUMP_FRAME), pb->GetWorldCenter());
		if (BodyInBuoyancy(pb, Materials::TOXIC)) pb->ApplyForce(b2Vec2(0, -2 * Player::JUMP_FRAME), pb->GetWorldCenter());
	}
	if (Down) {
		if (BodyInBuoyancy(pb, Materials::STAR)) pb->ApplyForce(b2Vec2(0, 3.5f * Player::JUMP_FRAME), pb->GetWorldCenter());
		if (BodyInBuoyancy(pb, Materials::WATER)) pb->ApplyForce(b2Vec2(0, 5 * Player::JUMP_FRAME), pb->GetWorldCenter());
		if (BodyInBuoyancy(pb, Materials::TOXIC)) pb->ApplyForce(b2Vec2(0, 5 * Player::JUMP_FRAME), pb->GetWorldCenter());
		if (!BodyInBuoyancy(pb) && onGround) {
			pb->m_angularVelocity *= 0.85f;
			v.x *= 0.85f;
			v.y *= 0.85f;
		}
	}
	if (!Left && !Right && !Up && !Down && v.Length() < 1 && player->smile && player->smile->current_frame() == 100 && frandom() < 0.5f)
		player->smile->goto_and_play("eyesDance");
	if (killHeight - player->y() > 250) {
		Tweener::add(m_sprite, {{Tweener::X, m_sprite->scale_x() * -player->x() + kStageW / 2},
								   {Tweener::Y, m_sprite->scale_y() * -player->y() + kStageH / 2 - 15}},
			30, Tweener::EASE_OUT_EXPO);
		if (background)
			Tweener::add(background, {{Tweener::X, player->x() - (player->x() - playerStartPosition.x) / 10},
										 {Tweener::Y, player->y() - (player->y() - playerStartPosition.y) / 10}},
				30, Tweener::EASE_OUT_EXPO);
	} else {
		if (player->smile) player->smile->goto_and_stop("creek");
		if (killHeight - player->y() > 200) sound.Play(SND_CREEK);
	}
	if (player->y() > killHeight) player->Destroy();
	for (size_t i = 0; i < m_objects.size(); i++) m_objects[i]->Update();
	return true;
}

// ------------------------------------------------------------------------------------------------ frame scripts
void SetupFrameScripts(Library *lib) {
	DisplayObject::clear_frame_scripts();
	auto set = [&](const char *cls, DisplayObject::FrameScript fn) {
		if (Symbol *s = lib->by_class(cls)) DisplayObject::set_frame_script(s, fn);
		else plat::log("rb2: no class %s for its frame script", cls);
	};
	set("movie_fla.PlayerSmile_40", [](DisplayObject *o, int f) {
		if (f == 100 || f == 200 || f == 218 || f == 222) o->goto_and_play("wink");
		if (f == 214 || f == 223) o->stop();
	});
	set("WaterWave", [](DisplayObject *o, int f) {
		if (f == 15) {
			o->stop();
			o->remove_later();
		}
	});
	set("EmbedClip", [](DisplayObject *o, int f) {
		if (f == 1) o->stop();
	});
	set("DieAnimation", [](DisplayObject *o, int f) {
		if (f == 6) o->stop();
	});
	set("movie_fla.CannonFire_193", [](DisplayObject *o, int f) {
		if (f == 6) o->stop();
	});
	set("movie_fla.Cannon_192", [](DisplayObject *o, int f) {
		if (f == 1)
			if (DisplayObject *fire = o->child("fire")) fire->goto_and_stop(6);
	});
}

// WaterGlare (an empty clip in the water clips): ripples at random over the water, more on a bigger one
void Level::WaterWaves() {
	for (auto &c : m_controllers) {
		int mat = (int)c->controllerParams[0].num();
		if (mat != Materials::WATER && mat != Materials::TOXIC) continue;
		DisplayObject *w = c->clip[0];
		if (!w || w->parent != m_sprite) continue;
		Rect r = BoundsInLevel(w);
		float ww = r.x1 - r.x0, wh = r.y1 - r.y0;
		if (frandom() >= 0.2f * (ww * wh / (200 * 150))) continue;
		DisplayObject *wave = DisplayObject::create_class(lib, "WaterWave");
		if (!wave) return;
		wave->set_x(r.x0 + ww * frandom());
		wave->set_y(r.y0 + wh * frandom());
		wave->set_scale(0.3f + 0.5f * frandom(), 1); // (scaleY: the original sets "ScaleY", which is nothing)
		wave->alpha = 0.3f;
		m_sprite->add_child_at(wave, m_sprite->child_index(w) + 1);
	}
}

// ------------------------------------------------------------------------------------------------ texts
std::string tr(const std::string &en) {
	int lang = settings().lang; // 0 pt, 1 en, 2 es
	if (lang == 1) return en;
	static const struct { const char *en, *pt, *es; } kT[] = {
		{"Use arrow keys to move and jump.", "Use o direcional para mover e pular.", "Usa la cruceta para moverte y saltar."},
		{"Use down key to stop.", "Aperte para baixo para frear.", "Pulsa abajo para frenar."},
		{"Use R to reset the level.", "Aperte X para reiniciar a fase.", "Pulsa X para reiniciar el nivel."},
		{"Use P to pause the game.", "Aperte START para pausar.", "Pulsa START para pausar."},
		{"Kick the golf ball into the hole.", "Chute a bola de golfe no buraco.", "Mete la pelota de golf en el hoyo."},
		{"Let's play King golf now!", "Vamos jogar golfe agora!", "¡Ahora a jugar al golf!"},
		{"Hey! This is my CROWN!!!", "Ei! Essa é a minha COROA!!!", "¡Eh! ¡¡¡Esa es mi CORONA!!!"},
	};
	for (auto &t : kT)
		if (en == t.en) return lang == 0 ? t.pt : t.es;
	// "You need to collect N more stars."
	int n = 0;
	if (sscanf(en.c_str(), "You need to collect %d more stars.", &n) == 1) {
		char buf[96];
		if (lang == 0) snprintf(buf, sizeof buf, n == 1 ? "Falta pegar %d estrela." : "Faltam pegar %d estrelas.", n);
		else snprintf(buf, sizeof buf, n == 1 ? "Te falta %d estrella." : "Te faltan %d estrellas.", n);
		return buf;
	}
	return en;
}

} // namespace rb2
